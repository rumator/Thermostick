#include "inbox.h"
#include <string.h>

static uint16_t get16(const uint8_t *p){return p[0]|((unsigned)p[1]<<8);}
static bool reject(ts_inbox *b){b->failed=true;return false;}
static int slot(const ts_inbox *b,unsigned cluster){
    for(int i=0;i<TS_CACHE;i++)if(b->cluster[i]==cluster)return i;
    return -1;
}
bool ts_inbox_begin(ts_inbox *b,const ts_disk *d){
    memset(b,0,sizeof *b);
    b->disk=d;
    if(!ts_sector(d,ROOT_LBA,b->root))return false;
    return true;
}
bool ts_read(ts_inbox *b,unsigned sector,uint8_t *p){
    if(b->closed || sector>=TS_SECTORS)return false;
    if(sector==ROOT_LBA || sector==ROOT_LBA+1){
        memcpy(p,b->root+512*(sector-ROOT_LBA),512);return true;
    }
    if(sector>=ROOT_LBA+2){
        int i=slot(b,sector-ROOT_LBA);
        if(i>=0){memcpy(p,b->buffer[i],512);return true;}
    }
    if(!ts_sector(b->disk,sector,p))return false;
    if(!sector)p[37]=b->flags;
    if(sector>=1 && sector<ROOT_LBA){
        unsigned base=((sector-1)%FAT_N)*256;
        for(unsigned j=0;j<b->changes;j++){
            unsigned index=b->delta[j].index&0x7fff;
            if(index>=base && index<base+256){
                unsigned offset=2*(index-base);
                if(b->delta[j].index&0x8000)memset(p+offset,0,2*b->delta[j].value);
                else {p[offset]=b->delta[j].value;p[offset+1]=b->delta[j].value>>8;}
            }
        }
    }
    return true;
}
bool ts_write(ts_inbox *b,unsigned sector,const uint8_t *p){
    if(b->closed || b->failed || sector>=TS_SECTORS)return reject(b);
    if(sector==ROOT_LBA || sector==ROOT_LBA+1){
        memcpy(b->root+512*(sector-ROOT_LBA),p,512);
#if defined(TS_FLASH) && !defined(TS_BOOT)
        extern void windows_clock(const uint8_t *);
        windows_clock(p);
#endif
        return true;
    }
    if(sector>=ROOT_LBA+2){
        unsigned cluster=sector-ROOT_LBA;
        int i=slot(b,cluster);
        if(i<0)i=slot(b,0);
        if(i<0)return reject(b);
        b->cluster[i]=cluster;
        memcpy(b->buffer[i],p,512);return true;
    }
    uint8_t prior[512];
    if(!ts_sector(b->disk,sector,prior))return reject(b);
    if(!sector){
        /* FAT16 dirty and surface-scan flags in the Windows extended BPB. */
        if(p[37]&~3u)return reject(b);
        prior[37]=p[37];
        if(memcmp(prior,p,512))return reject(b);
        b->flags=p[37];return true;
    }
    unsigned base=((sector-1)%FAT_N)*256;
    /* Replace this sector's overlay against the immutable FAT. High bit
       denotes a run of cleared entries, always within the same sector. */
    for(unsigned j=0;j<b->changes;){
        if((b->delta[j].index&0x7f00)==base)b->delta[j]=b->delta[--b->changes];
        else j++;
    }
    for(unsigned j=0;j<256;j++){
        unsigned v=get16(p+2*j),index=base+j;
        if(v==get16(prior+2*j))continue;
        if(b->changes>=128)return reject(b);
        if(!v){
            index|=0x8000;
            v=1;
            while(j<255 && !get16(p+2*(j+1))){j++;v++;}
        }
        unsigned i=b->changes++;
        b->delta[i].index=index;b->delta[i].value=v;
    }
    return true;
}
/* Only Windows volume metadata may seed the RTC. Never interpret file contents. */
enum ts_import ts_eject(ts_inbox *b,ts_recorder *r,uint32_t *c,ts_error *e){
 (void)b;(void)r;(void)c;(void)e;return NO_CHANGE;
}
