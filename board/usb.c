#include "msc.h"
#include <string.h>
#define W(a) (*(volatile uint32_t *)(a))
#define H(a) (*(volatile uint16_t *)(a))
#define RCC 0x40021000u
#define USB 0x40005c00u
#define EP(i) H(USB+4u*(i))
#define PM(i) H(0x40006000u+(i))
#define ISTR H(USB+0x44)
#define ADDR H(USB+0x4c)
static volatile struct {
 uint32_t stage,resets,setup,last,address,configured,commands,opcode,reads,errors,frame,istr,ep0,ep1,rejected[4],adc,temp,status,valid,bytes;
} d __attribute__((section(".report")));
static ts_msc m;
static unsigned pending;
static void put(uint8_t *p,unsigned n){p[0]=n;p[1]=n>>8;}
static void fault(void);
static void wait_ready(unsigned a,unsigned mask,unsigned value){
 for(unsigned n=1000000;n;n--)if((W(a)&mask)==value)return;
 fault();
}
#if defined(TS_FLASH) || defined(TS_BOOT)
static bool hid_out,await_ack;
static const uint8_t hid_descriptor[]={
 0x06,0x31,0xff,0x09,1,0xa1,1,0x15,0,0x26,255,0,0x75,8,0x95,64,
 0x09,2,0x81,2,0x09,3,0x91,2,0xc0};
#endif
#ifdef TS_FLASH
#include "app.inc"
#include "hid.inc"
#elif defined(TS_BOOT)
#include "boot.inc"
#else
static const uint8_t csv[]={
#include "history.inc"
};
static uint8_t fresh[512] __attribute__((section(".history")));
extern unsigned sense(uint32_t *,int32_t *);
static void capture(void){
 const char header[]="elapsed_s;temperature_C\r\n";
 memcpy(fresh,header,sizeof header-1);
 unsigned n=sizeof header-1,previous=255,timeout=0;
 W(RCC+0x2c)|=1;(void)W(RCC+0x2c);
 for(unsigned sample=0;sample<8 && timeout<600000;){
  unsigned now=W(0x40002800)&127;(void)W(0x40002804);
  if(now==previous){timeout++;continue;}
  previous=now;timeout=0;
  uint32_t raw=0;int32_t t=0;
  unsigned status=sense(&raw,&t);
  d.adc=raw;d.temp=t;d.status=status;
  fresh[n++]='0'+sample++;fresh[n++]=';';
  if(!status){
   if(t<0){fresh[n++]='-';t=-t;}
   if(t>=1000)fresh[n++]='1';
   if(t>=100)fresh[n++]='0'+t/100%10;
   fresh[n++]='0'+t/10%10;fresh[n++]=',';fresh[n++]='0'+t%10;
   d.valid++;
  }
  fresh[n++]='\r';fresh[n++]='\n';
 }
 d.bytes=n;
}
static const char note[]="ThermoStick USB test / Test USB\r\nPouze pro cteni. DATA.CSV obsahuje predchozi mereni, cas v sekundach od zacatku.\r\nRead only. DATA.CSV contains a previous bench recording, time in elapsed seconds.\r\nNOW.CSV = mereni pri startu USB testu / readings at USB test startup.\r\n";

static void file(uint8_t *p,const char *name,unsigned cl,unsigned n){
 memcpy(p,name,11);p[11]=33;put(p+24,0x5d91);put(p+26,cl);ts_put32(p+28,n);
}
bool ts_read(ts_inbox *b,unsigned s,uint8_t *p){
 (void)b;d.reads++;
 memset(p,0,512);
 if(!s){
  memcpy(p,"\xeb\x3c\x90TSTICK  ",11);put(p+11,512);p[13]=1;p[14]=1;p[16]=2;
  p[17]=32;put(p+19,TS_SECTORS);p[21]=248;p[22]=17;p[24]=32;p[26]=64;
  p[36]=128;p[38]=41;ts_put32(p+39,0x54530104);
  memcpy(p+43,"THERMOSTICKFAT16   ",19);p[510]=85;p[511]=170;
 }else if(s==1||s==18){memset(p,255,10);p[0]=248;}
 else if(s==35){
  memcpy(p,"THERMOSTICK",11);p[11]=8;
  file(p+32,"README  TXT",2,sizeof note-1);
  file(p+64,"DATA    CSV",3,sizeof csv);
  file(p+96,"NOW     CSV",4,d.bytes);
 }else if(s==37)memcpy(p,note,sizeof note-1);
 else if(s==38)memcpy(p,csv,sizeof csv);
 else if(s==39)memcpy(p,fresh,d.bytes);
 return s<TS_SECTORS;
}
bool ts_write(ts_inbox *b,unsigned s,const uint8_t *p){(void)b;(void)s;(void)p;return false;}
enum ts_import ts_eject(ts_inbox *b,ts_recorder *r,uint32_t *c,ts_error *e){
 (void)b;(void)r;(void)c;(void)e;return NO_CHANGE;
}
#endif
static void fault(void){d.stage=0xef;for(;;){}}
void probe_reset(void);
__attribute__((section(".vectors"),used))
static const uintptr_t vectors[48]={0x20004f00u,(uintptr_t)probe_reset,[2 ... 47]=(uintptr_t)fault};
/* Lab-only identity. No assigned production VID/PID. */
static const uint8_t dev[]={18,1,0,2,0,0,0,64,0xfe,0xca,
#ifdef TS_RESCUE
0x77,
#elif defined(TS_BOOT)
0x76,
#elif defined(TS_FLASH)
0x75,
#else
0x73,
#endif
0x40,0,1,0,0,0,1};
#if defined(TS_FLASH) || defined(TS_BOOT)
static const uint8_t cfg[]={9,2,57,0,2,1,0,0x80,50,
 9,4,0,0,2,8,6,80,0,7,5,0x81,2,64,0,0,7,5,1,2,64,0,0,
 9,4,1,0,1,3,0,0,0,9,0x21,0x11,1,0,1,0x22,sizeof hid_descriptor,0,
 7,5,0x82,3,64,0,8};
#else
static const uint8_t cfg[]={9,2,32,0,1,1,0,0x80,50,9,4,0,0,2,8,6,80,0,7,5,0x81,2,64,0,0,7,5,1,2,64,0,0};
#endif
static void state(unsigned i,unsigned rx,unsigned tx,unsigned ack){
 unsigned v=EP(i);
 EP(i)=(v&0x070f)|(0x8080&~ack)|((v^((rx<<12)|(tx<<4)))&0x3030);
}
static void init_ep(unsigned i){
 unsigned a=i*8;
 PM(a)=64+i*128;PM(a+2)=0;PM(a+4)=128+i*128;PM(a+6)=0x8400;
#if defined(TS_FLASH) || defined(TS_BOOT)
 EP(i)=(i==2?0x602:i?1:0x200)|(EP(i)&0x7070);
 state(i,i==2?0:3,2,0);
#else
 EP(i)=(i?1:0x200)|(EP(i)&0x7070);
 state(i,3,2,0);
#endif
}
static unsigned receive(unsigned i,uint8_t *p){
 unsigned n=PM(i*8+6)&1023;
 if(n>64)return 0;
 for(unsigned j=0;j<n;j+=2)put(p+j,PM(128+i*128+j));
 return n;
}
static void send(unsigned i,const uint8_t *p,unsigned n){
 for(unsigned j=0;j<n;j+=2)PM(64+i*128+j)=p[j]|(j+1<n?p[j+1]<<8:0);
#if defined(TS_FLASH) || defined(TS_BOOT)
 PM(i*8+2)=n;state(i,i==2?0:i?2:3,3,0x8080);
#else
 PM(i*8+2)=n;state(i,i?2:3,3,0x8080);
#endif
}
static void setup(uint8_t *p){
 unsigned r=p[0]*256+p[1],v=p[2]+256*p[3],n=p[6]+256*p[7];
 d.setup++;d.last=r|(v<<16);pending=0;
 uint8_t reply[2]={0,0};
 const uint8_t *out=reply;
 unsigned len=0;
#if defined(TS_FLASH) || defined(TS_BOOT)
 hid_out=false;
 if(p[4]==1 && !p[5]){
  if(r==0x8106 && v==0x2200){send(0,hid_descriptor,n<sizeof hid_descriptor?n:sizeof hid_descriptor);return;}
  if(r==0x8106 && v==0x2100){send(0,cfg+41,n<9?n:9);return;}
  if(r==0x210a || r==0x010b){send(0,reply,0);return;}
  if(r==0x2109 && v==0x200 && n==64 && d.configured){
   hid_out=true;state(0,3,2,0x8000);return;
  }
 }
#endif
 if(r==0x8006 && v==256){out=dev;len=sizeof dev;}
 else if(r==0x8006 && v==512){out=cfg;len=sizeof cfg;}
 else if(r==5 && v<128)pending=128|v;
 else if(r==9 && v<=1){d.configured=v;
#ifdef TS_FLASH
 if(v){attached=0;mounted=true;snapshot();quiet_ms=0;init_ep(2);staged=0;}
#else
#ifdef TS_BOOT
 if(v)init_ep(2);
#endif
 ts_msc_init(&m,0,0);
#endif
 if(v)init_ep(1);}
 else if(r==0x8008){reply[0]=d.configured;len=1;}
 else if(r==0x8000||r==0x8100||r==0x8200)len=2;
 else if(r==0x810a||r==0xa1fe)len=1;
 else if(r==0x21ff||r==0x0201||r==0x010b){ts_msc_reset(&m);init_ep(1);}
 else {d.rejected[d.errors%4]=d.last;d.errors++;state(0,3,1,0x8080);return;}
 send(0,out,len<n?len:n);
}
static void service(unsigned i){
 unsigned ep=EP(i);
 uint8_t buf[64]={0};
#if defined(TS_FLASH) || defined(TS_BOOT)
 if(i==2){await_ack=false;state(2,0,2,0x8080);return;}
#endif
 if(i==0){
  if(ep&0x8000){
   unsigned n=receive(0,buf);
   if((ep&0x800)&&n==8)setup(buf);
#if defined(TS_FLASH) || defined(TS_BOOT)
   else if(hid_out && n==64 && buf[0]=='T' && buf[1]=='S'){
    hid_out=false;await_ack=true;hid_reply(buf);send(2,buf,64);send(0,buf,0);
   }
#endif
   else state(0,3,2,0x8000);
  }else{
   if(pending){ADDR=pending;d.address=pending&127;pending=0;}
   state(0,3,2,128);
  }
  return;
 }
 if(ep&0x8000){
  unsigned n=receive(1,buf);
  if(n==31){d.commands++;d.opcode=buf[15];}
  if(!ts_msc_out(&m,buf,n)){d.errors++;state(1,1,1,0x8080);return;}
 }
 int n=ts_msc_in(&m,buf);
 if(n<0)state(1,3,2,0x8080);
 else send(1,buf,n);
}
void usb_main(void){
#ifdef TS_FLASH
 W(0xe000ed08)=0x08006000;
#elif defined(TS_BOOT)
 W(0xe000ed08)=LOADER_BASE;
#endif
#if defined(TS_BOOT)||defined(TS_FLASH)
 memset(__zero_start,0,(uintptr_t)__zero_end-(uintptr_t)__zero_start);
#else
 W(0xe000ed08)=0x20000000;
#endif
 memset((void*)&d,0,sizeof d);d.stage=1;pending=0;
#ifdef TS_FLASH
 W(RCC)|=1;wait_ready(RCC,4,4);
 W(RCC+12)=(W(RCC+12)&~3u)|1;
 wait_ready(RCC+12,12,4);
 app_start();
#elif defined(TS_BOOT)
 boot_start();
#else
 capture();
#endif
 W(RCC)|=1;wait_ready(RCC,4,4);
 W(RCC+12)=(W(RCC+12)&~3u)|1;
 wait_ready(RCC+12,12,4);
 d.stage=2;
 W(RCC+0x34)|=1; (void)W(RCC+0x34);
 W(0x40010020)|=0x2001;
 W(RCC+8)|=1;
 wait_ready(RCC+8,2,2);
 d.stage=3;
 W(RCC+0x4c)|=1u<<26;
 W(RCC+0x38)|=0x08800000; (void)W(RCC+0x38);
 W(0x40006c00)|=96;
 H(USB+0x58)=0;H(USB+0x40)=1;
 for(volatile unsigned i=0;i<20000;i++){}
 H(USB+0x40)=0;ISTR=0;H(USB+0x50)=0;
#if defined(TS_FLASH) || defined(TS_BOOT)
 W(0x20004f7c)=0;W(0xe000e014)=15999;W(0xe000e018)=0;W(0xe000e010)=5;
#endif
 d.stage=4;H(USB+0x58)=0x8000;
 for(;;){
#ifdef TS_FLASH
  poll_app();
#elif defined(TS_BOOT)
 boot_poll();
#endif
  unsigned v=ISTR;
#ifdef TS_FLASH
  if(usb_off)v=0;
#endif
  d.istr=v;d.frame=H(USB+0x48);d.ep0=EP(0);d.ep1=EP(1);
  if(v&1024){
#ifdef TS_BOOT
   ts_msc_reset(&m);
#endif
   ISTR=0;d.resets++;d.address=d.configured=pending=0;
   init_ep(0);ADDR=128;
  }else if(v&0x8000){
#if defined(TS_FLASH) || defined(TS_BOOT)
   if((v&15)>2)fault();
#else
   if((v&15)>1)fault();
#endif
   service(v&15);
  }else if(v)ISTR=(uint16_t)~v;
#ifdef TS_FLASH
  else if(quiet_ms>=5000 && !probe_guard && eco() &&
          clock_ok && !request && !taps && !pressed && !stable && !(W(0x50001c10)&1)){
   usb_sleep();
   if(usb_off || usb_window)sleep_stop();
  }else if(quiet_ms>=5000){
   /* PRIMASK stays set. A pending SysTick wakes shallow WFI, then is cleared. */
   W(0xe000e010)=7;
   __asm volatile("dsb\nwfi\nisb" ::: "memory");
   W(0xe000e010)=5;W(0xe000ed04)=1u<<25;
   W(0x20004f7c)++;
  }
#endif
 }
}
__attribute__((naked,noreturn)) void probe_reset(void){
 __asm volatile("cpsid i\nldr r0, =0x20004f00\nmsr msp,r0\nmovs r0,#0\nmsr control,r0\nisb\nbl usb_main");
}
