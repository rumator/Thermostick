#include "store.h"
#include <string.h>

typedef struct { uint16_t start, size, count; } region;
static const region areas[REGION_COUNT]={
    [SETTINGS]={0,256,2}, [TRIM]={512,64,2},
    [SESSION]={640,96,16}, [EVENTS]={2176,64,62}
};
_Static_assert(2176+62*64==6144,"EEPROM map");
enum { HEADER=16, TRAILER=8 };
#define SEAL 0x31534d54u

uint32_t ts_read32(const uint8_t *p) {
    return p[0] | ((uint32_t)p[1]<<8) | ((uint32_t)p[2]<<16) | ((uint32_t)p[3]<<24);
}
void ts_put32(uint8_t *p,uint32_t v) {
    for(unsigned i=0;i<4;i++) p[i]=(uint8_t)(v>>(8*i));
}
uint32_t ts_continue(uint32_t seed,const void *src,size_t n) {
    const uint8_t *p=src;
    uint32_t crc=~seed;
    while(n--){
        crc^=*p++;
        for(unsigned j=0;j<8;j++) crc=(crc>>1)^((0u-(crc&1u))&0xedb88320u);
    }
    return ~crc;
}
uint32_t ts_crc32(const void *src,size_t n){return ts_continue(0,src,n);}
bool ts_word(ts_memory *m,uint32_t a,uint32_t value) {
    if((a&3) || a>=m->size || m->size-a<4) return false;
    if(ts_read32(ts_at(m,a))==value) return true;
    return m->write && m->write(m->context,a,value) && ts_read32(ts_at(m,a))==value;
}
static bool good(const uint8_t *p,ts_region r,size_t n) {
    return ts_read32(p)==SEAL && ts_read32(p+4)==(0x10000u|r) &&
           ts_read32(p+12)==n && ts_read32(p+HEADER+n)==ts_crc32(p+4,HEADER+n-4)
           && ts_read32(p+HEADER+n+4)==~ts_read32(p+8);
}
static ts_result newest(const ts_memory *m,ts_region r,size_t n,unsigned *slot,uint32_t *seq) {
    if((unsigned)r>=REGION_COUNT || m->size<(r==SETTINGS?512u:6144u) || !n || (n&3) ||
       n>(size_t)areas[r].size-HEADER-TRAILER) return IO_FAILED;
    const region a=areas[r];
    ts_result result=EMPTY;
    for(unsigned i=0;i<a.count;i++){
        const uint8_t *p=m->bytes+a.start+i*a.size;
        if(!good(p,r,n)){
            if(result==EMPTY && ts_read32(p)!=0 && ts_read32(p)!=UINT32_MAX) result=DAMAGED;
            continue;
        }
        uint32_t gen=ts_read32(p+8);
        if(result!=VALID || (gen!=*seq && (gen-*seq)<0x80000000u)){
            result=VALID;*seq=gen;*slot=i;
        }
    }
    return result;
}
ts_result ts_fetch(const ts_memory *m,ts_region r,unsigned age,uint8_t *data,size_t n,uint32_t *seq){
    unsigned i=0;
    ts_result result=newest(m,r,n,&i,seq);
    if(result!=VALID) return result;
    const region a=areas[r];
    for(unsigned j=0;j<a.count;j++){
        const uint8_t *p=m->bytes+a.start+((i+a.count-j)%a.count)*a.size;
        if(!good(p,r,n)) continue;
        if(age){--age;continue;}
        memcpy(data,p+HEADER,n);*seq=ts_read32(p+8);return VALID;
    }
    return EMPTY;
}
ts_result ts_commit(ts_memory *m,ts_region r,const uint8_t *data,size_t n,uint32_t *seq){
    unsigned i=0;
    uint32_t gen=0;
    ts_result result=newest(m,r,n,&i,&gen);
    if(result==IO_FAILED || result==DAMAGED) return result;
    const region a=areas[r];
    if(result==VALID){
        if(r!=EVENTS && !memcmp(m->bytes+a.start+i*a.size+HEADER,data,n)){
            *seq=gen;return UNCHANGED;
        }
        i=(i+1)%a.count;
    }
    uint32_t address=a.start+i*a.size;
    uint8_t buf[256];
    ts_put32(buf+4,0x10000u|r);ts_put32(buf+8,++gen);ts_put32(buf+12,n);
    memcpy(buf+HEADER,data,n);
    ts_put32(buf+HEADER+n,ts_crc32(buf+4,HEADER+n-4));
    ts_put32(buf+HEADER+n+4,~gen);
    /* Invalidate the destination first. The previous record is never modified. */
#ifdef TS_FLASH
    if(r!=SETTINGS || !m->erase || !m->erase(m->context,address) ||
       !m->erase(m->context,address+128))return IO_FAILED;
#else
    if(!ts_word(m,address,0)) return IO_FAILED;
#endif
    for(unsigned j=4;j<HEADER+n+TRAILER;j+=4)
        if(!ts_word(m,address+j,ts_read32(buf+j))) return IO_FAILED;
    if(!ts_word(m,address,SEAL) || !good(m->bytes+address,r,n)) return IO_FAILED;
    *seq=gen;return VALID;
}
enum { CONFIG_BYTES=24+4*(TS_KEY_COUNT-1) };
static ts_result load_from(const ts_memory *m,ts_config *out,uint32_t *seq,unsigned age){
    uint8_t buf[CONFIG_BYTES];
    ts_config temp={0};
    for(unsigned i=age;i<2;i++){
        ts_result result=ts_fetch(m,SETTINGS,i,buf,sizeof buf,seq);
        if(result!=VALID) return i?DAMAGED:result;
        memcpy(temp.name,buf,24);
        for(unsigned j=1;j<TS_KEY_COUNT;j++) temp.value[j]=(int32_t)ts_read32(buf+24+4*(j-1));
        if(ts_config_valid(&temp)){*out=temp;return VALID;}
    }
    return DAMAGED;
}
ts_result ts_load_settings(const ts_memory *m,ts_config *out,uint32_t *seq){
    return load_from(m,out,seq,0);
}
#ifdef TS_FLASH
bool ts_previous(ts_memory *m,ts_config *out,uint32_t *seq){
    ts_config prev;
    uint32_t old;
    if(load_from(m,&prev,&old,1)!=VALID || old==*seq)return false;
    uint32_t next;
    if(ts_save_settings(m,&prev,&next)!=VALID)return false;
    *seq=next;*out=prev;return true;
}
#endif
ts_result ts_save_settings(ts_memory *m,const ts_config *c,uint32_t *seq){
    if(!ts_config_valid(c)) return IO_FAILED;
    uint8_t buf[CONFIG_BYTES]={0};
    memcpy(buf,c->name,strlen(c->name));
    for(unsigned j=1;j<TS_KEY_COUNT;j++) ts_put32(buf+24+4*(j-1),(uint32_t)c->value[j]);
    return ts_commit(m,SETTINGS,buf,sizeof buf,seq);
}
