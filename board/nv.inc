/* Dedicated erased pages on this STM32L073CZT6. Never access data EEPROM. */
#ifdef TS_FLASH
unsigned programmed,erased;
#endif
#define NV_START 0x0800fc00u
#define NV_LOG   0x08018000u
#define LOG_BYTES 0x18000u
#define PECR W(0x40022004u)
#define SR W(0x40022018u)
#define ERR 0x32f00u
#define DIAG W(0x20004f70u)
static bool idle_flash(void){
 for(unsigned n=0;n<1000000;n++)if(!(SR&1))return true;
 return false;
}
static bool nv_op(unsigned address,unsigned value,bool erase){
#ifdef TS_BOOT
 if(!owned(address) || (address&(erase?127:3)))return false;
#else
 if(((address<0x0800fb00u || address>=0x0800fe00u) && (address<0x08017600u || address>=0x08030000u)) || (address&(erase?127:3)))return false;
#endif
 if(!idle_flash())return false;
 if(!erase && W(address)!=0)return false;
 SR=ERR|2;
 if(PECR&1){
  W(0x4002200c)=0x89abcdefu;W(0x4002200c)=0x02030405u;
 }
 if(PECR&2){
  W(0x40022010)=0x8c9daebfu;W(0x40022010)=0x13141516u;
 }
 if(PECR&3){DIAG=0xbad00001;PECR|=1;return false;}
 if(erase){PECR|=512;PECR|=8;}
 W(address)=value;
#ifdef TS_FLASH
 if(erase)erased++;else programmed++;
#endif
 bool ok=idle_flash();
 unsigned flags=SR;
 PECR&=~520u;PECR|=3;
 if(!ok || (flags&ERR) || W(address)!=value){DIAG=flags|0x80000000u;return false;}
 return true;
}
#ifndef TS_BOOT
static bool nv_write(void *ctx,uint32_t offset,uint32_t value){
 unsigned base=(uintptr_t)ctx;
 if(base==NV_START){if(offset>=512)return false;}
 else if(base!=NV_LOG || offset>=LOG_BYTES)return false;
 return nv_op(base+offset,value,false);
}
static bool nv_erase(void *ctx,uint32_t offset){
 unsigned base=(uintptr_t)ctx;
 if(base==NV_START){if(offset>=512)return false;}
 else if(base==0x08017600u){if(offset>=1536)return false;}
 else if(base==0x08017c00u){if(offset>=1024)return false;}
 else if(base!=NV_LOG || offset>=LOG_BYTES)return false;
 if(offset&127)return false;
 for(unsigned i=0;i<128;i+=4)if(W(base+offset+i))return nv_op(base+offset,0,true);
 return true;
}
static ts_memory region(unsigned start,unsigned length){
 return (ts_memory){(void*)start,(const uint8_t*)start,length,nv_write,nv_erase};
}

#endif
