/* TS10 updater. No writes outside application and manifest. */
#include "nv.inc"
extern uint8_t __zero_start[],__zero_end[];
#define APP 0x08002800u
#define META 0x0800fa80u
#define MAGIC 0x31555354u
#define BOARD 0x073c0001u
#define COUNT ((META-APP)/384)
static uint8_t meta[19][512],cache[8][512];
static uint16_t where[COUNT],other[8];
static unsigned blocks,checksum,received;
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
 if(size>sizeof code || (a&63) || a<APP || a>=META || !idle_flash())return false;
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
 return n && n<=COUNT && W(APP)==0x20004f00 && (W(APP+4)&1) && W(APP+4)>APP && W(APP+4)<APP+n*384;
}
static bool valid(void){
 return W(META)==MAGIC && vectors_ok(W(META+4)) && ts_crc32((void*)APP,W(META+4)*384)==W(META+8);
}
static void header(uint8_t *p,unsigned i){
 unsigned words[]={MAGIC,BOARD,blocks,checksum,i,ts_crc32(p+32,384),384};
 memcpy(p,words,28);ts_put32(p+28,ts_crc32(p,28));
}
__attribute__((noinline)) static bool receive_block(unsigned s,const uint8_t *p){
 unsigned n=ts_read32(p+8),crc=ts_read32(p+12),i=ts_read32(p+16);
 if(ts_read32(p)!=MAGIC || ts_read32(p+4)!=BOARD || n>COUNT || i>=n ||
    ts_read32(p+24)!=384 || ts_crc32(p,28)!=ts_read32(p+28) ||
    ts_crc32(p+32,384)!=ts_read32(p+20))return false;
 if(!blocks){blocks=n;checksum=crc;}
 if(n!=blocks || checksum!=crc)return false;
 unsigned a=APP+i*384;
 if(where[i] && !memcmp((void*)a,p+32,384)){where[i]=s;return true;}
 for(unsigned j=0;j<384;j+=128){
  if(!memcmp((void*)(a+j),p+32+j,128))continue;
  if(W(META) && !nv_op(META,0,true))return false;
  if(!nv_op(a+j,0,true))return false;
  if(!half_page(a+j,p+32+j) || !half_page(a+j+64,p+96+j))return false;
  if(memcmp((void*)(a+j),p+32+j,128))return false;
 }
 if(!where[i])received++;
 where[i]=s;d.valid=received;
 if(received==blocks){
  if(!vectors_ok(n) || ts_crc32((void*)APP,n*384)!=crc)return false;
  if(W(META)==MAGIC && W(META+4)==n && W(META+8)==crc)return true;
  return nv_op(META,0,true) && nv_op(META+4,n,false) && nv_op(META+8,crc,false) && nv_op(META,MAGIC,false);
 }
 return true;
}
static const char note[]="ThermoStick 1.0 USB updater\r\nCopy trusted FIRMWARE.BIN and safely eject. If interrupted reconnect and retry.\r\nNahrajte duveryhodny FIRMWARE.BIN a vysunte. Pri preruseni znovu pripojte a opakujte.\r\n";
static unsigned index_of(unsigned s){return s<35?(s-1)%17:s-18;}
bool ts_read(ts_inbox *b,unsigned s,uint8_t *p){
 (void)b;memset(p,0,512);
 if(!s){
  memcpy(p,"\xeb\x3c\x90TSTICK  ",11);put(p+11,512);p[13]=1;p[14]=1;p[16]=2;
  p[17]=32;put(p+19,TS_SECTORS);p[21]=248;p[22]=17;p[24]=32;p[26]=64;
  p[36]=128;p[38]=41;ts_put32(p+39,0x54530110);
  memcpy(p+43,"TSUPDATE   FAT16   ",19);p[510]=85;p[511]=170;
 }else if(s<37)memcpy(p,meta[index_of(s)],512);
 else if(s==37)memcpy(p,note,sizeof note-1);
 else{
  for(unsigned i=0;i<blocks;i++)if(where[i]==s){
   memcpy(p+32,(void*)(APP+i*384),384);header(p,i);return true;
  }
  for(unsigned i=0;i<8;i++)if(other[i]==s)memcpy(p,cache[i],512);
 }
 return s<TS_SECTORS;
}
bool ts_write(ts_inbox *b,unsigned s,const uint8_t *p){
 (void)b;
 if(s>=TS_SECTORS)return false;
 if(!s)return true;
 if(s<37){memcpy(meta[index_of(s)],p,512);return true;}
 if(ts_read32(p)==MAGIC)return receive_block(s,p);
 for(unsigned i=0;i<8;i++)if(!other[i]||other[i]==s){
  other[i]=s;memcpy(cache[i],p,512);return true;
 }
 return false;
}
enum ts_import ts_eject(ts_inbox *b,ts_recorder *r,uint32_t *c,ts_error *e){
 (void)b;(void)r;(void)c;(void)e;
 return (!blocks || received==blocks) && valid()?ACCEPTED:BAD_MEDIA;
}
static void boot_start(void){
 unsigned flag=W(0x20004ffc);W(0x20004ffc)=0;
 W(RCC+0x2c)|=128;(void)W(RCC+0x2c);
 W(0x50001c00)&=~3u;
 bool force=flag==0x55445054;
 if(!force && valid()){
  force=true;
  for(volatile unsigned j=0;j<180000;j++)if(!(W(0x50001c10)&1)){force=false;break;}
  if(!force)((void(*)(void))W(APP+4))();
 }
 memset(meta,255,6);meta[0][0]=248;
 uint8_t *p=meta[17];memcpy(p,"TSUPDATE   ",11);p[11]=8;
 memcpy(p+32,"README  TXT",11);p[43]=33;put(p+56,0x5d91);put(p+58,2);ts_put32(p+60,sizeof note-1);
 ts_msc_init(&m,0,0);
}
static void boot_poll(void){
 static unsigned delay;
 if(m.ejected && m.phase==WAIT_CBW && ++delay>=150000){
  H(USB+0x58)=0;W(0xe000ed0c)=0x05fa0004;
 }
}
