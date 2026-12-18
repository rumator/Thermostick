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
    b->root[64+11]=0x20; /* CONFIG.TXT */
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
/* Move staged sectors into chain order without allocating a second 8 KiB buffer. */
static bool gather(ts_inbox *b,const uint8_t *entry,size_t length,unsigned first){
    unsigned cluster=get16(entry+26);
    uint8_t scratch[512];
    for(unsigned dst=first;length;dst++){
        if(cluster<2 || cluster>=TS_CLUSTERS+2 || dst>=TS_CACHE)return false;
        int i=slot(b,cluster);
        if(i<0 || (unsigned)i<dst)return false;
        if((unsigned)i!=dst){
            memcpy(scratch,b->buffer[dst],512);
            memcpy(b->buffer[dst],b->buffer[i],512);
            memcpy(b->buffer[i],scratch,512);
            b->cluster[i]=b->cluster[dst];b->cluster[dst]=cluster;
        }
        if(!ts_read(b,1+cluster/256,scratch))return false;
        cluster=get16(scratch+2*(cluster%256));
        length=length>512?length-512:0;
    }
    return cluster>=0xfff8;
}
enum ts_import ts_eject(ts_inbox *b,ts_recorder *r,uint32_t *clock_request,ts_error *err){
#ifdef TS_FLASH
    extern bool emergency;
    if(emergency || *(volatile uint32_t*)0x20004f70u){b->closed=true;return NO_CHANGE;}
#endif
    if(b->closed || b->failed || b->disk->source!=r || !r->ready || r->running)return BAD_MEDIA;
    const uint8_t *cfg=NULL,*time=NULL;
    *clock_request=0;
    for(unsigned j=0;j<sizeof b->root;j+=32){
        const uint8_t *e=b->root+j;
        if(!e[0])break;
        if(e[0]==0xe5 || (e[11]&0x18))continue;
        if(!memcmp(e,"CONFIG  TXT",11)){if(cfg)return BAD_MEDIA;cfg=e;}
        if(!memcmp(e,"TIME    TXT",11)){if(time)return BAD_MEDIA;time=e;}
    }
#ifdef TS_FLASH
    extern unsigned request;
    extern bool save_label(const uint8_t *,unsigned);
    const uint8_t *cmd=NULL;
    for(unsigned j=0;j<sizeof b->root && b->root[j];j+=32){
        const uint8_t *e=b->root+j;
        if(e[11]&0x18)continue;
        if(!memcmp(e,"LABEL   TXT",11)||!memcmp(e,"CLEAR   TXT",11)||!memcmp(e,"UPDATE  TXT",11)){
            if(cmd || time || !cfg || slot(b,get16(cfg+26))>=0)return BAD_MEDIA;
            cmd=e;
        }
    }
    if(cmd){
        unsigned n=ts_read32(cmd+28);
        if(!n || n>32 || !gather(b,cmd,n,0))return BAD_MEDIA;
        uint8_t *s=b->buffer[0];
        while(n && (s[n-1]==10||s[n-1]==13))n--;
        if(*cmd=='L'){if(!save_label(s,n))return BAD_CONFIG;}
        else if(*cmd=='C' && n==17 && !memcmp(s,"ERASE-THERMOSTICK",17))request=1;
        else if(*cmd=='U' && n==11 && !memcmp(s,"USB-UPDATER",11))request=2;
        else return BAD_CONFIG;
        b->closed=true;return ACCEPTED;
    }
#endif
    uint32_t when=0;
    if(time){
        unsigned n=ts_read32(time+28);
        if(n<24 || n>26 || !gather(b,time,n,0) || !ts_clock(b->buffer[0],n,&when))return BAD_TIME;
    }
    bool changed=false;
    if(cfg){
        unsigned n=ts_read32(cfg+28);
        if(!n || n>TS_CONFIG_LIMIT)return BAD_CONFIG;
        if(slot(b,get16(cfg+26))>=0){
            unsigned first=time?1:0;
            if(!gather(b,cfg,n,first))return BAD_MEDIA;
            const uint8_t *data=(const uint8_t *)b->buffer+first*512;
            ts_config tmp;
            if(ts_parse(data,n,&tmp,err)!=TS_OK)return BAD_CONFIG;
            if(!ts_configure(r,data,n,err))return STORE_FAILURE;
            changed=true;
        }else if(get16(cfg+26)!=130 || n!=b->disk->config_size)return BAD_MEDIA;
    }
    *clock_request=when;
    b->closed=true;
    return changed||when?ACCEPTED:NO_CHANGE;
}
