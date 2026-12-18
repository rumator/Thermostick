#include "disk.h"
#include <string.h>
static ts_recorder r;
static ts_disk disk;
static uint8_t ee[6144],flash[1024];
static bool write_word(void *p,uint32_t a,uint32_t n){
    ts_put32((uint8_t*)p+a,n);return true;
}
static bool erase(void *p,uint32_t a){memset((uint8_t*)p+a,0,128);return true;}
/* Emulator-only ABI. Caller supplies HTML bytes at 0x08010000. */
int disk_main(unsigned sector,unsigned size){
    if(!size)return ts_sector(&disk,sector,(uint8_t*)0x20003800);
    ts_memory e={ee,ee,sizeof ee,write_word,NULL},f={flash,flash,sizeof flash,write_word,erase};
    uint32_t t=1709210096u;
    if(!ts_boot(&r,e,f))return 0;
    r.config.value[TS_MODE]=TS_MODE_LOGGER;
    if(!ts_start(&r,t))return 0;
    for(int i=0;i<96;i++)
        if(ts_tick(&r,t+i*60,(int16_t)(i<48?i-10:86-i),true,false)!=RECORDED)return 0;
    if(!ts_stop(&r,t+96*60))return 0;
    return ts_mount(&disk,&r,(uint8_t*)0x08010000,size);
}
