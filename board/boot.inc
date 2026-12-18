/* Stage A owns only B. Stage B owns application code, its manifest and web assets. */
#ifdef TS_RESCUE
#define LOADER_BASE 0x08000000u
#define APP 0x08003000u
#define META 0x08005f80u
#define MAGIC 0x33425354u
#define COUNT 31u
#define MIN_COUNT 1u
#define TRIES W(0x20004fe0)
#define FORCE 0x52455343u
#else
#define LOADER_BASE 0x08003000u
#define APP 0x08006000u
#define META 0x0800fa80u
#define MAGIC 0x33555354u
#define COUNT 176u
#define MIN_COUNT 104u
#define TRIES W(0x20004fe4)
#define FORCE 0x55445054u
#endif
#define INTENT W(0x20004ffc)
#define BOARD 0x073c0001u
#define PROTOCOL 0x00030001u
#define VERSION 0x0302u
#define COOKIE 0x54530100u
static bool owned(unsigned a){
#ifndef TS_RESCUE
 if(a>=0x0800fe00u && a<0x08016b80u)return true;
#endif
 return a>=APP && a<META+128;
}
#include "nv.inc"
extern uint8_t __zero_start[],__zero_end[];
extern unsigned ts_continue(unsigned,const void*,size_t);
static unsigned payload(unsigned i){
#ifndef TS_RESCUE
 if(i>=103)return 0x0800fe00u+(i-103)*384;
#endif
 return APP+i*384;
}
static unsigned image_crc(unsigned n){
#ifdef TS_RESCUE
 return ts_crc32((void*)APP,n*384);
#else
 return ts_continue(ts_crc32((void*)APP,103*384),(void*)0x0800fe00u,(n-103)*384);
#endif
}
static unsigned voltage,error,last_crc;
static bool locked;
static bool reject_packet(unsigned why){error=why;return false;}
/* Measure VREFINT after calibration. No ADC success, no programming. */
#define ADC 0x40012400u
static bool adc_wait(unsigned a,unsigned bit,unsigned wanted){
 for(unsigned i=0;i<100000;i++)if((W(a)&bit)==wanted)return true;
 return false;
}
static void settle(void){for(volatile unsigned i=0;i<400;i++)__asm volatile("nop");}
static bool powered(void){
 unsigned old=W(0x40010020);
 voltage=0;
 W(RCC+0x34)|=512;
 W(RCC+0x24)|=512;W(RCC+0x24)&=~512u;
 W(0x40010020)=old|257;
 W(ADC+0x10)=0xc000000du;W(ADC+0x14)=6;
 W(ADC+0x308)|=1u<<22;W(ADC+0x28)=1u<<17;
 W(ADC+8)=1u<<28;settle();
 W(ADC+8)|=1u<<31;
 if(!adc_wait(ADC+8,1u<<31,0))goto out;
 settle();W(ADC+8)|=1;
 if(!adc_wait(ADC,1,1))goto out;
 settle();W(ADC)=8;W(ADC+8)|=4;
 if(adc_wait(ADC,8,8)){
  unsigned val=W(ADC+0x40)&65535u;
  if(val)voltage=48000u*H(0x1ff80078)/val;
 }
out:
 W(RCC+0x24)|=512;W(RCC+0x24)&=~512u;
 W(RCC+0x34)&=~512u;W(0x40010020)=old;
 return voltage>=2700 && voltage<=3600;
}
static unsigned tag,blocks,checksum,received,part,elapsed;
static uint8_t block[384];
static bool done,lcd_ok;
#include "display.h"
#include "lcd.inc"
#ifdef TS_RESCUE
#define STAGE 0
#else
#define STAGE 1
#endif
enum { STARTING=2, SUCCESS, FAILED, PROGRESS };
static unsigned screen,started;
static void recovery_lcd(void){
 if(!lcd_ok || (W(LCD+8)&4))return;
 ts_frame f;
 unsigned state=screen;
 if(state==STARTING && started>=350)state=PROGRESS;
 ts_update_frame(&f,state,state==PROGRESS && blocks?received*100/blocks:0);
 for(unsigned i=0;i<4;i++)W(LCD+20+i*8)=f.com[i];
 W(LCD+8)=4;
}
/* Copy a self-contained Thumb loop to SRAM. During the 16 word burst
   there must be no flash fetches. Interrupts stay masked by probe_reset. */
extern const uint8_t burst_begin[],burst_end[];
__asm__(".pushsection .rodata.burst,\"a\"\n.balign 4\n"
        "burst_begin:\n.syntax unified\n.thumb\nmovs r2,#16\n"
        "1: ldmia r1!,{r3}\nstr r3,[r0]\nsubs r2,#1\nbne 1b\n"
        "dsb\nbx lr\n.syntax divided\nburst_end:\n.popsection\n");
static bool half_page(unsigned a,const uint8_t *src){
 uint32_t buf[16],code[8];
 unsigned size=(uintptr_t)burst_end-(uintptr_t)burst_begin;
 if(size>sizeof code || (a&63) || !owned(a) || (a>=META && a<META+128) || !idle_flash())return false;
 memcpy(buf,src,64);memcpy(code,burst_begin,size);
 SR=ERR|2;
 if(PECR&1){W(0x4002200c)=0x89abcdefu;W(0x4002200c)=0x02030405u;}
 if(PECR&2){W(0x40022010)=0x8c9daebfu;W(0x40022010)=0x13141516u;}
 if(PECR&3){PECR|=1;return false;}
 PECR|=1024;PECR|=8;
 __asm volatile("dsb\nisb":::"memory");
 ((void(*)(unsigned,uint32_t*))((uintptr_t)code|1))(a,buf);
 bool ok=idle_flash() && !(SR&ERR);
 PECR&=~8u;PECR&=~1024u;PECR|=3;
 return ok;
}
static bool vectors_ok(unsigned n){
 return n>=MIN_COUNT && n<=COUNT && W(APP)==0x20004f00 && (W(APP+4)&1) && W(APP+4)>APP && W(APP+4)<META && W(APP+4)<APP+n*384;
}
__attribute__((noinline)) static bool valid(void){
 return W(META)==MAGIC && vectors_ok(W(META+4)) && image_crc(W(META+4))==W(META+8);
}
static bool program_block(void){
 unsigned i=received;
 const uint8_t *p=block;
 unsigned a=payload(i);
 for(unsigned j=0;j<384;j+=128){
  if(!memcmp((void*)(a+j),p+j,128))continue;
  if(W(META) && !nv_op(META,0,true))return false;
  if(!nv_op(a+j,0,true))return false;
  if(!half_page(a+j,p+j) || !half_page(a+j+64,p+64+j))return false;
  if(memcmp((void*)(a+j),p+j,128))return false;
 }
 received++;
 if(received<blocks)return true;
 if(!vectors_ok(blocks) || image_crc(blocks)!=checksum)return reject_packet(8);
 if(!powered())return reject_packet(5);
 return (W(META+4)==blocks && W(META+8)==checksum && valid()) || (nv_op(META,0,true) && nv_op(META+4,blocks,false) &&
        nv_op(META+8,checksum,false) && nv_op(META,MAGIC,false) && valid());
}
/* Commands use independent CRCs. A new BEGIN always starts at byte zero. */
static bool handle(const uint8_t *p){
 unsigned op=p[2],x=ts_read32(p+4);
 error=0;
 if(ts_crc32(p,60)!=ts_read32(p+60))return reject_packet(1);
 if(op==16)return true;
 if(done)return op==19 && x==tag;
 if(op==17){
  blocks=0;
  unsigned n=ts_read32(p+8);
  if(x!=tag)return reject_packet(2);
  if(n<MIN_COUNT || n>COUNT || ts_read32(p+16)!=BOARD || ts_read32(p+20)!=MAGIC ||
     ts_read32(p+24)!=PROTOCOL)return reject_packet(3);
  if(!powered())return reject_packet(5);
  blocks=n;checksum=ts_read32(p+12);received=part=0;return true;
 }
 if(op==19 && x==tag && blocks && received==blocks && valid())return done=true;
 if(op!=18 || !blocks)return reject_packet(4);
 if(ts_read32(p+56)!=tag)return reject_packet(2);
 unsigned next=received*8+part;
 /* Lost IN acknowledgement: acknowledge an identical retransmission once more. */
 if(next && x==next-1 && last_crc==ts_crc32(p+8,48))return true;
 if(x!=next || received>=blocks)return reject_packet(4);
 last_crc=ts_crc32(p+8,48);
 memcpy(block+48*part,p+8,48);
 if(++part<8)return true;
 part=0;
 unsigned entry=ts_read32(block+4);
 if(!received && (ts_read32(block)!=0x20004f00 || !(entry&1) ||
    entry<=APP || entry>=META || entry>=APP+blocks*384)){blocks=0;return reject_packet(6);}
 if(!powered()){blocks=0;return reject_packet(5);}
 if(!program_block()){blocks=0;return reject_packet(error?error:7);}
 return true;
}
__attribute__((noinline)) static void hid_reply(uint8_t *p){
 unsigned op=p[2];
 bool ok=handle(p);
 if(!ok)screen=FAILED;
 else if(op==17){screen=STARTING;started=0;}
 else if(op==18)screen=STARTING;
 else if(op==19)screen=SUCCESS;
 if(ok)elapsed=0;
 p[2]=ok?0:error?error:4;
 ts_put32(p+4,tag);ts_put32(p+8,received*8+part);
 ts_put32(p+12,PROTOCOL);ts_put32(p+32,VERSION);ts_put32(p+16,MAGIC);ts_put32(p+20,voltage);
 ts_put32(p+24,locked);ts_put32(p+28,DIAG);
 ts_put32(p+60,ts_crc32(p,60));
}
static const uint8_t page[]={
#ifdef TS_RESCUE
#include "rescue.inc"
#else
#include "recovery.inc"
#endif
};
bool ts_read(ts_inbox *b,unsigned s,uint8_t *p){
 (void)b;memset(p,0,512);
 if(!s){
  memcpy(p,"\xeb\x3c\x90TSTICK  ",11);put(p+11,512);p[13]=1;p[14]=1;p[16]=2;
  p[17]=32;put(p+19,TS_SECTORS);p[21]=248;p[22]=17;p[24]=32;p[26]=64;
  p[36]=128;p[38]=41;ts_put32(p+39,tag);
  memcpy(p+43,"TSUPDATE   FAT16   ",19);p[510]=85;p[511]=170;
 }else if(s==1 || s==18){
  memset(p,255,4);p[0]=248;
  for(unsigned i=0;i<sizeof page;i+=512)put(p+4+i/256,i+512>=sizeof page?65535:3+i/512);
 }else if(s==35){
  memcpy(p,"TSUPDATE   ",11);p[11]=8;
  memcpy(p+32,"START   HTM",11);p[43]=33;put(p+56,0x5d91);put(p+58,2);ts_put32(p+60,sizeof page);
 }else if(s>=37 && (s-37)*512<sizeof page){
  unsigned off=(s-37)*512,n=sizeof page-off;memcpy(p,page+off,n<512?n:512);
  if(!off)for(unsigned j=0;j<8;j++)p[TAG_OFFSET+7-j]="0123456789ABCDEF"[(tag>>(4*j))&15];
 }
 return s<TS_SECTORS;
}
bool ts_write(ts_inbox *b,unsigned s,const uint8_t *p){
 (void)b;(void)s;(void)p;return false;
}
enum ts_import ts_eject(ts_inbox *b,ts_recorder *r,uint32_t *c,ts_error *e){
 (void)b;(void)r;(void)c;(void)e;return NO_CHANGE;
}
/* Separate warm-reset cookies survive system resets, outside startup BSS. */
static inline void watchdog(void){
 W(0x40003000)=0xcccc;W(0x40003000)=0x5555;
 W(0x40003004)=6;W(0x40003008)=4095;
 for(unsigned i=0;i<100000 && (W(0x4000300c)&7);i++){}
 W(0x40003000)=0xaaaa;
}
static void restart_into(unsigned intent){
 H(USB+0x58)=0;
#ifndef TS_RESCUE
 for(volatile unsigned i=0;i<400000;i++){}
#endif
 INTENT=intent;TRIES=0;
 __asm volatile("dsb":::"memory");W(0xe000ed0c)=0x05fa0004;
 for(;;){}
}
__attribute__((noinline)) static unsigned route(unsigned force){
 unsigned attempts=TRIES-COOKIE;
 if(attempts>3)attempts=0;
 locked=attempts>=3;
 if(force || locked || !valid())return 0;
 TRIES=COOKIE+attempts+1;
#ifndef TS_RESCUE
 W(0x20004fe0)=0;
#endif
 return W(APP+4);
}
static void boot_start(void){
 unsigned intent=INTENT;
#ifdef TS_RESCUE
 if(W(RCC+0x50)&(1u<<27)){TRIES=0;W(0x20004fe4)=0;INTENT=intent=0;}
 /* Consume POR once even when the child crashes before its RCC init. */
 W(0x20004fe8)=W(RCC+0x50)>>24;
 W(RCC+0x50)|=1u<<23;
 W(0x20004fec)=VERSION;
 watchdog();
#else
 W(0x20004ff0)=VERSION;
 W(0x40003000)=0xaaaa;
#endif
 W(RCC+0x2c)|=128;(void)W(RCC+0x2c);
 W(0x50001c00)&=~3u;
 bool force=intent==FORCE;
#ifndef TS_RESCUE
 if(!force){
  force=true;
  for(volatile unsigned j=0;j<180000;j++)if(!(W(0x50001c10)&1)){force=false;break;}
 }
 INTENT=0;
#else
 if(intent!=0x55445054u)INTENT=0;
#endif
 unsigned entry=route(force);
 if(entry)((void(*)(void))entry)();
 INTENT=0;DIAG=0;
 unsigned uid[]={W(0x1ff80050),W(0x1ff80054),W(0x1ff80064)};
 tag=ts_crc32(uid,sizeof uid);
 screen=STAGE;
 /* Reuse LSE without resetting the calendar. No LCD failure may block USB. */
 W(RCC+0x38)|=1u<<28;(void)W(RCC+0x38);
 W(0x40007000)|=256;(void)W(0x40007000);
 if(!(W(RCC+0x50)&0x30000))W(RCC+0x50)|=0x1900;
 for(unsigned i=0;i<1100000;i++)if(W(RCC+0x50)&512){
  if(!(W(RCC+0x50)&0x30000))W(RCC+0x50)|=0x10000;
  lcd_start();break;
 }
 ts_msc_init(&m,0,0);
}
__attribute__((noinline)) static void boot_poll(void){
 static unsigned held,age;
 static bool released;
 if(!(W(0xe000e010)&65536))return;
 W(0x40003000)=0xaaaa;
#ifndef TS_RESCUE
 if(++age==5000)W(0x20004fe0)=0;
#else
 (void)age;
#endif
 elapsed++;
 if(started<350)started++;
 recovery_lcd();
 if(!done && !(blocks && received<blocks && elapsed<10000)){
  if(!(W(0x50001c10)&1)){
   if(held>=40 && held<1500 && valid()){done=true;elapsed=0;}
   held=0;released=true;
  }else if(released && held<10000 && ++held==10000){
#ifndef TS_RESCUE
   restart_into(0x52455343u);
#endif
  }
 }else{held=0;released=false;}
 if(elapsed>=90000){elapsed=0;if(!locked && valid())done=true;}
 if(done && elapsed>(screen==SUCCESS?900u:120u) && (!await_ack || elapsed>1000) && (m.phase==WAIT_CBW || elapsed>1500))restart_into(0);
}
