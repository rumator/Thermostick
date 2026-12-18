#include "log.h"
#ifdef TS_FLASH
#define STEP(x) ((x)&0x1ffffu)
extern unsigned time_base(unsigned);
#else
#define STEP(x) (x)
#endif
#define MAGIC 0x31474c54u
#ifdef TS_FLASH
#define PACKED 0x32474c54u
static bool packed(const uint8_t *p){return ts_read32(p)==PACKED;}
static unsigned check4(unsigned x){
 x^=x>>16;x^=x>>8;x^=x>>4;return (~x)&15;
}
static unsigned group(unsigned w){
 unsigned n=(w>>25)&7;
 return n<=5 && check4(w&0xfffffff)==(w>>28)?n:0;
}
#else
#define packed(p) false
#endif
static unsigned count(const ts_log *l){return l->mem.size/TS_PAGE;}
static const uint8_t *page(const ts_log *l,unsigned i){
    return ts_at(&l->mem,TS_PAGE*((l->first+i)%count(l)));
}
static bool header(const uint8_t *p){
    return (ts_read32(p)==MAGIC || packed(p)) && STEP(ts_read32(p+12))>0 && STEP(ts_read32(p+12))<=86400 &&
           ts_read32(p+16)==ts_crc32(p,16);
}
/* Each 32-bit sample contains a signed value and its bitwise complement.
   The first sample is written before the page header is committed. */
static bool unpack(uint32_t w){return ((w^(w>>16))&65535u)==65535u;}
static unsigned used(const uint8_t *p){
    unsigned i=0;
#ifdef TS_FLASH
    if(packed(p)){
        if(!header(p) || !unpack(ts_read32(p+24)))return 0;
        unsigned n=1;
        for(i=1;i<26;i++){
            unsigned k=group(ts_read32(p+24+i*4));
            if(!k)break;
            n+=k;
        }
        return n;
    }
#endif
#ifdef TS_FLASH
    if(!header(p))return 0;
    for(unsigned j=0;j<TS_PER_PAGE;j++)i+=unpack(ts_read32(p+24+4*j));
#else
    while(i<TS_PER_PAGE && unpack(ts_read32(p+24+4*i))) i++;
#endif
    return i;
}
#ifdef TS_FLASH
static unsigned last_slot(const uint8_t *p,unsigned n){
 if(!packed(p))for(unsigned k=26;k>n;k--)if(unpack(ts_read32(p+20+4*k)))return k-1;
 return n-1;
}
#endif
bool ts_log_open(ts_log *l,ts_memory m){
    *l=(ts_log){.mem=m};
    if(m.size<2*TS_PAGE || m.size%TS_PAGE || !m.bytes) return false;
    unsigned newest=0;
    bool found=false,dirty=false;
    for(unsigned i=0;i<count(l);i++){
        const uint8_t *p=ts_at(&m,i*TS_PAGE);
        if(!header(p)||!used(p)){
            if(ts_read32(p)!=0 && ts_read32(p)!=UINT32_MAX) dirty=true;
            continue;
        }
        uint32_t seq=ts_read32(p+4);
        if(!found || (seq!=l->sequence && seq-l->sequence<0x80000000u)){
            newest=i;found=true;l->sequence=seq;
        }
    }
    if(!found) return !dirty;
#ifdef TS_FLASH
    l->damaged=dirty;
    unsigned oldest_age=0,valid_pages=0;
    for(unsigned i=0;i<count(l);i++){
        const uint8_t *q=ts_at(&m,i*TS_PAGE);
        if(!header(q))continue;
        unsigned age=(newest+count(l)-i)%count(l);
        if(ts_read32(q+4)!=l->sequence-age)l->damaged=true;
        if(age>oldest_age)oldest_age=age;
        valid_pages++;
        bool gap=false;
        for(unsigned j=0;j<26;j++){
            unsigned w=ts_read32(q+24+4*j);
            if(!w){gap=true;continue;}
            if(gap || !(j && packed(q)?group(w):unpack(w))){
                l->damaged=true;
                if(i==newest)l->closed=true;
            }
        }
    }
    if(valid_pages!=oldest_age+1)l->damaged=true;
#endif
    l->first=newest;
    const uint8_t *p=page(l,0);
    l->used=used(p);
    l->interval=STEP(ts_read32(p+12));
#ifdef TS_FLASH
    l->session=ts_read32(p+12)>>17;
#endif
    l->last_time=ts_read32(p+8)+(l->used-1)*l->interval;
#ifdef TS_FLASH
    if(l->damaged)l->last_time=ts_read32(p+8)+last_slot(p,l->used)*l->interval;
    if(packed(p)){
        l->words=1;
        while(l->words<26 && group(ts_read32(p+24+4*l->words)))l->words++;
        l->closed=l->words==26 || ts_read32(p+24+4*l->words)!=0;
    }else
#endif
    l->closed=l->closed || l->used==TS_PER_PAGE || ts_read32(p+24+4*l->used)!=0;
    l->samples=l->used;l->pages=1;
#ifdef TS_FLASH
    if(l->damaged){
        for(unsigned j=1;j<count(l)-1;j++){
            unsigned prev=(newest+count(l)-j)%count(l);
            p=ts_at(&m,prev*TS_PAGE);
            if(!header(p) || ts_read32(p+4)!=l->sequence-j)continue;
            l->samples+=used(p);l->pages=j+1;l->first=prev;
        }
    }else
#endif
    while(l->pages<count(l)){
        unsigned prev=(l->first+count(l)-1)%count(l);
        p=ts_at(&m,prev*TS_PAGE);
        if(!header(p)||ts_read32(p+4)!=l->sequence-l->pages||!used(p)) break;
        l->samples+=used(p);l->pages++;l->first=prev;
    }
        if(l->pages==count(l)){
        l->samples-=used(page(l,0));
        l->first=(l->first+1)%count(l);
        l->pages--;
    }
#ifdef TS_FLASH
    for(unsigned j=l->pages;j;j--){
        p=page(l,j-1);
        if(!used(p))continue;
        unsigned id=ts_read32(p+12)>>17,base=time_base(id);
        if(id && !base)continue;
        l->last_utc=base+ts_read32(p+8)+last_slot(p,used(p))*STEP(ts_read32(p+12));
        break;
    }
#endif
#ifdef TS_FLASH
    if(l->damaged)return true; /* export salvage read-only */
#endif
    /* Never silently overwrite history across a damaged page. */
    for(unsigned j=l->pages;j<count(l);j++){
        p=page(l,j);
        if(ts_read32(p)!=0 && ts_read32(p)!=UINT32_MAX &&
           !(j==l->pages && header(p) && ts_read32(p+4)==l->sequence-l->pages)) return false;
    }
    return true;
}
#ifdef TS_FLASH
bool ts_flush(ts_log *l){
 if(!l->pending)return true;
 unsigned a=TS_PAGE*((l->first+l->pages-1)%count(l))+24+4*l->words;
 unsigned w=l->buffer|(l->pending<<25);
 if(!ts_word(&l->mem,a,w|(check4(w)<<28)))return false;
 l->pending=l->buffer=0;
 l->closed=++l->words==26;
 return true;
}
static int16_t read_temp(const uint8_t *p,unsigned k){
 if(!packed(p) || !k)return (int16_t)ts_read32(p+24+4*k);
 k--;
 for(unsigned i=1;i<26;i++){
  unsigned w=ts_read32(p+24+4*i),n=(w>>25)&7;
  if(k<n)return (int16_t)ts_read32(p+24)+(int)((w>>(5*k))&31)-16;
  k-=n;
 }
 return 0;
}
bool ts_extrema(ts_log *l,int16_t *lo,int16_t *hi){
    unsigned seen=0;
    for(unsigned j=0;j<l->pages;j++){
        const uint8_t *p=page(l,j);
        if(!used(p))continue;
        bool compact=packed(p);
        for(unsigned k=0;k<26;k++){
            unsigned w=ts_read32(p+24+4*k);
            bool delta=k && compact;
            unsigned n=delta?group(w):unpack(w);
            if(!n){if(!compact)continue;break;}
            while(n--){
                int t=delta?(int16_t)ts_read32(p+24)+(int)(w&31)-16:(int16_t)w;
                /* Prefer the most recent equal extreme to defer a rescan. */
                unsigned seq=ts_read32(p+4);
                if(!seen || t<=*lo){*lo=t;l->low_page=seq;}
                if(!seen || t>=*hi){*hi=t;l->high_page=seq;}
                seen++;w>>=5;
            }
        }
    }
    return seen==l->samples;
}
bool ts_update_bounds(ts_log *l,unsigned before,int16_t t,int16_t *lo,int16_t *hi){
    unsigned s=l->sequence;
    if(!before || t<=*lo){*lo=t;l->low_page=s;}
    if(!before || t>=*hi){*hi=t;l->high_page=s;}
    if(l->samples<=before && (s-l->low_page>=l->pages || s-l->high_page>=l->pages))
        return ts_extrema(l,lo,hi);
    return true;
}
/* Immutable USB view. Page lengths vary across pauses and interval changes. */
bool ts_index(ts_log *l,uint16_t *starts,unsigned capacity){
    if(l->pages>capacity || l->samples>124362)return false;
    l->split=l->pages;
    unsigned n=0;
    for(unsigned j=0;j<l->pages;j++){
        if(n>=65536 && l->split==l->pages)l->split=j;
        starts[j]=n;
        n+=used(page(l,j));
    }
    if(n!=l->samples)return false;
    l->starts=starts;
    return true;
}
#endif
#ifdef TS_FLASH
bool ts_sample_at(const ts_log *l,uint32_t index,ts_sample *out){
    ts_read_cache cache={0};
    return ts_cached_sample(l,index,out,&cache);
}
bool ts_cached_sample(const ts_log *l,uint32_t index,ts_sample *out,ts_read_cache *cache){
#else
bool ts_sample_at(const ts_log *l,uint32_t index,ts_sample *out){
#endif
    if(index>=l->samples) return false;
    unsigned first=0;
#ifdef TS_FLASH
    if(l->starts){
        unsigned end=l->pages;
        while(first+1<end){
            unsigned mid=(first+end)/2;
            if(l->starts[mid]+(mid>=l->split?65536u:0u)>index)end=mid;
            else first=mid;
        }
        index-=l->starts[first]+(first>=l->split?65536u:0u);
    }
#endif
    for(unsigned j=first;j<l->pages;j++){
        const uint8_t *p=page(l,j);
#ifdef TS_FLASH
        /* A sector is rendered synchronously. Validate once per touched page. */
        if(cache->page!=p){cache->page=p;cache->count=used(p);}
        unsigned n=cache->count;
#else
        unsigned n=used(p);
        if(index<n && !header(p))return false;
#endif
        if(index>=n){index-=n;continue;}
#ifdef TS_FLASH
        if(l->damaged && !packed(p)){
            for(unsigned k=0;k<=index;k++){
                if(index>=26)return false;
                if(!unpack(ts_read32(p+24+4*k)))index++;
            }
        }
#endif
        out->time=ts_read32(p+8)+index*STEP(ts_read32(p+12));
#ifdef TS_FLASH
        out->session=ts_read32(p+12)>>17;
#endif
#ifdef TS_FLASH
        out->tenths=read_temp(p,index);
#else
        out->tenths=(int16_t)ts_read32(p+24+4*index);
#endif
        return true;
    }
    return false;
}
enum ts_log_result ts_append(ts_log *l,uint32_t utc,int16_t t,uint32_t interval,bool circular){
#ifdef TS_FLASH
    if(l->damaged)return LOG_ERROR;
#endif
    unsigned encoded=interval;
    bool same=true;
#ifdef TS_FLASH
    encoded|=l->writing<<17;
    same=l->session==l->writing;
#endif
    if(!interval || interval>86400 || (same && l->samples && utc<=l->last_time)) return LOG_ERROR;
    uint32_t raw=(uint16_t)t;
    raw|=(~raw)<<16;
    bool cont=same && l->pages && !l->closed && interval==l->interval && utc-l->last_time==interval;
    unsigned magic=MAGIC;
#ifdef TS_FLASH
    if(l->compact)magic=PACKED;
    if(cont && packed(page(l,l->pages-1))!=l->compact)cont=false;
    if(cont && l->compact){
        int delta=t-(int16_t)ts_read32(page(l,l->pages-1)+24)+16;
        if((unsigned)delta<32){
            l->buffer|=(unsigned)delta<<(5*l->pending++);
            if(l->pending==5 && !ts_flush(l))return LOG_ERROR;
            l->used++;
            goto completed;
        }
        cont=false;
    }
    if(!cont && !ts_flush(l))return LOG_ERROR;
#endif
    if(cont){
        unsigned a=TS_PAGE*((l->first+l->pages-1)%count(l))+24+4*l->used;
        if(!ts_word(&l->mem,a,raw)) return LOG_ERROR;
        l->used++;l->closed=l->closed || l->used==TS_PER_PAGE;
    }else{
        /* One spare page makes a rollover recoverable until the new seal is written. */
        bool wrap=l->pages>=count(l)-1;
        if(wrap && !circular) return LOG_FULL;
        unsigned a=TS_PAGE*((l->first+l->pages)%count(l));
        uint8_t h[16];
        ts_put32(h,magic);ts_put32(h+4,l->sequence+1);
        ts_put32(h+8,utc);ts_put32(h+12,encoded);
        if(!l->mem.erase || !l->mem.erase(l->mem.context,a)) return LOG_ERROR;
        for(unsigned j=0;j<TS_PAGE;j+=4) if(ts_read32(ts_at(&l->mem,a+j)))return LOG_ERROR;
        for(unsigned j=4;j<16;j+=4) if(!ts_word(&l->mem,a+j,ts_read32(h+j))) return LOG_ERROR;
        #ifdef TS_FLASH
        if(l->new_run && !ts_word(&l->mem,a+20,0x32554e52))return LOG_ERROR;
#endif
        if(!ts_word(&l->mem,a+16,ts_crc32(h,16)) || !ts_word(&l->mem,a+24,raw) ||
           !ts_word(&l->mem,a,magic)) return LOG_ERROR;
        if(wrap){
            l->samples-=used(page(l,0));l->first=(l->first+1)%count(l);
        }else l->pages++;
        l->used=1;l->closed=false;l->interval=interval;l->sequence++;
    }
#ifdef TS_FLASH
    l->new_run=false;l->words=1;
completed:
    l->session=l->writing;
    if(!l->session)l->last_utc=utc;
#endif
    l->last_time=utc;l->samples++;
    return LOG_OK;
}
