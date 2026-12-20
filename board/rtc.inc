/* LSE and RTC calendar. Preserve a running calendar, never reset the backup domain. */
#define CSR W(RCC+0x50)
#define RTC 0x40002800u
#define RCR W(RTC+8)
#define RIS W(RTC+12)
#define WPR W(RTC+0x24)
#define EXT 0x40010400u
#define TSTATE W(0x20004f80u)
#define STOPS W(0x20004f84u)
static bool oscillator,clock_ok,wakeup_ok;
static void unlock_rtc(void){WPR=0xca;WPR=0x53;}
static bool wait_bits(unsigned address,unsigned mask,unsigned n){
 while(n--)if((W(address)&mask)==mask)return true;
 return false;
}
static void rtc_start(void){
 TSTATE=1;STOPS=0;
 W(RCC+0x38)|=1u<<28;(void)W(RCC+0x38);
 W(0x40007000)|=256;(void)W(0x40007000);
 if(!(CSR&0x30000)){
  if(!(CSR&256))CSR|=0x1900;
  if(!wait_bits(RCC+0x50,512,1100000))return;
  CSR|=0x10000;
 }
 if((CSR&0x30000)!=0x10000)return;
 CSR|=0x40100;
 if(!wait_bits(RCC+0x50,512,1100000))return;
 oscillator=true;
 TSTATE=2;
 if(!(RIS&16) || (RCR&64))return;
 if(!(RCR&32) && !wait_bits(RTC+12,32,200000))return;
 clock_ok=true;TSTATE=0;
}
static __attribute__((noinline)) bool set_calendar(uint32_t utc){
 if(!oscillator || utc<978307200u || utc>=4102444800u)return false;
 unsigned dr,tr;
 ts_datetime(utc,&dr,&tr);
 unlock_rtc();
 RIS|=128;
 if(!wait_bits(RTC+12,64,200000)){RIS&=~128u;WPR=255;return false;}
 RCR&=~(64u|32u);
 W(RTC+16)=0x007f00ff;
 W(RTC)=tr;W(RTC+4)=dr;
 RIS&=~128u;RIS&=~32u;
 WPR=255;
 clock_ok=wait_bits(RTC+12,32,200000);
 TSTATE=clock_ok?0:2;
 return clock_ok;
}
static bool short_wake;
static __attribute__((noinline)) void wake_start(void){
 wakeup_ok=false;
 if(!clock_ok || W(RTC+16)!=0x007f00ff)return;
 unlock_rtc();
 RCR&=~(0x4400u);
 if(!wait_bits(RTC+12,4,100000)){WPR=255;return;}
 /* 512 ticks of LSE/16 = 250 ms. Outside a probe, return to the
  * calendar second clock. Leave the RTC calendar and prescalers intact. */
 short_wake=usb_window;
 W(RTC+20)=short_wake?511:0;
 RIS&=~1024u;
 RCR=(RCR&~7u)|(short_wake?0x4400u:0x4404u);
 WPR=255;
 W(0x40010008)=(W(0x40010008)&~15u)|5;
 W(EXT+4)|=0x140001;W(EXT+8)|=0x140001;
 W(RCC+12)|=1u<<15;
 wakeup_ok=true;
}
static void sleep_stop(void){
 /* RTC and PH0 wake STOP. Only the brief attach window needs USB wake. */
 if(!wakeup_ok || short_wake!=usb_window)wake_start();
 if(!wakeup_ok){usb_window=false;quiet_ms=0;return;}
 W(0xe000e010)=0;
 W(EXT+20)=0x140001;
 RIS&=~1024u;
 if(usb_window){
  H(USB+0x40)=0x1400;H(USB+0x40)=0x1408;H(USB+0x40)=0x140c;
 }
 unsigned power=W(0x40007000)&~2u;
 W(0x40007000)=power|1u;
 W(0xe000ed10)|=4;
 __asm volatile("sev\nwfe" ::: "memory");
 if(!(W(0x50001c10)&1) && !(RIS&1024) && (!usb_window || !(ISTR&0x9400))){
  __asm volatile("dsb\nwfe\nisb" ::: "memory");STOPS++;
 }
 W(0xe000ed10)&=~4u;
 W(RCC+8)|=1;
 if(!wait_bits(RCC+8,2,200000))fault();
 W(0x40007000)=power;
 W(0xe000e018)=0;W(0xe000e010)=5;
 if(usb_window){H(USB+0x40)=0x1408;H(USB+0x40)=0;}
 if(W(0x50001c10)&1){usb_window=false;quiet_ms=0;}
 else if(usb_window){
  if(ISTR&0x9400)probe_guard=80;
  else if(RIS&1024){usb_window=false;probe_timeouts++;probe_guard=0;}
 }
}
