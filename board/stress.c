/* Real TS_FLASH backend logic with a bounded flash simulator. No target I/O. */
#include "log.h"
#include <string.h>
#define CHECK(v) do{if(!(v))return __LINE__;}while(0)
unsigned time_base(unsigned id){(void)id;return 0;}
extern bool ts_previous(ts_memory *,ts_config *,uint32_t *);
static uint8_t cfg[512],data[512],saved[512];
static unsigned budget,seed=0x2532; /* seeded by test harness below */
static unsigned random_word(void){seed=seed*1664525u+1013904223u;return seed;}
static bool wr(void *p,uint32_t a,uint32_t v){
 if(!budget)return false;
 budget--;
 if(ts_read32((uint8_t*)p+a))return false;
 ts_put32((uint8_t*)p+a,v);
 return true;
}
static bool erase(void *p,uint32_t a){
 if(!budget)return false;
 budget--;memset((uint8_t*)p+a,0,128);return true;
}
int stress(unsigned initial){
 seed=initial;
 ts_memory m={cfg,cfg,512,wr,erase},f={data,data,512,wr,erase};
 ts_config a,b,c;uint32_t seq;
 memset(cfg,0,512);memset(data,0,512);
 ts_defaults(&a);b=a;
 b.value[TS_OFFSET]=12;budget=100;
 CHECK(ts_save_settings(&m,&a,&seq)==VALID);
 CHECK(ts_save_settings(&m,&b,&seq)==VALID);
 memcpy(saved,cfg,512);
 for(unsigned i=0;i<96;i++){
  memcpy(cfg,saved,512);
  budget=i%48;
  bool done=ts_previous(&m,&c,&seq);
  CHECK(ts_load_settings(&m,&c,&seq)==VALID);
  CHECK(c.value[TS_OFFSET]==(done?0:12));
  seq=2;
 }
 for(unsigned i=0;i<140;i++){
  memcpy(cfg,saved,512);cfg[256+i]^=1u<<(random_word()%8);
  CHECK(ts_load_settings(&m,&c,&seq)==VALID && c.value[TS_OFFSET]==0);
 }
 ts_log l;
 CHECK(ts_log_open(&l,f));
 unsigned t=1700000000;
 for(unsigned i=0;i<256;i++){
  budget=100;
  for(unsigned j=0;j<26;j++)CHECK(ts_append(&l,t++,240+j,1,true)==LOG_OK);
  memcpy(saved,data,512);
  for(unsigned cut=0;cut<=8;cut++){
   memcpy(data,saved,512);
   ts_log attempt=l;
   budget=cut;
   bool done=ts_append(&attempt,t,340,1,true)==LOG_OK;
   ts_log reboot;
   CHECK(ts_log_open(&reboot,f) && !reboot.damaged);
   CHECK(reboot.last_time==t-1+done && reboot.samples<=78);
   ts_sample s;
   CHECK(ts_sample_at(&reboot,reboot.samples-1,&s));
   CHECK(s.tenths==(done?340:265));
  }
  memcpy(data,saved,512);
 }
 memset(data,0,512);
 CHECK(ts_log_open(&l,f));l.compact=true;
 budget=100000;
 for(unsigned i=0;i<2048;i++){
  int x=230+(int)(random_word()%10);
  CHECK(ts_append(&l,t++,x,1,true)==LOG_OK);
  ts_log reboot;
  CHECK(ts_log_open(&reboot,f) && !reboot.damaged);
  CHECK(l.pending<=4 && reboot.samples+l.pending==l.samples);
  if(!l.pending){
   ts_sample last;
   CHECK(ts_sample_at(&reboot,reboot.samples-1,&last) && last.tenths==x);
  }
 }
 CHECK(ts_flush(&l));
 memset(data,0,512);CHECK(ts_log_open(&l,f));
 for(unsigned i=0;i<78;i++)CHECK(ts_append(&l,1000+i,300+i,1,true)==LOG_OK);
 data[128+24+12]^=1;
 CHECK(ts_log_open(&l,f) && l.damaged && l.samples==77);
 ts_sample s;
 CHECK(ts_sample_at(&l,29,&s) && s.time==1030 && s.tenths==330);
 CHECK(ts_append(&l,1090,200,1,true)==LOG_ERROR);
 data[128+16]^=1;
 CHECK(ts_log_open(&l,f) && l.damaged && l.samples==52);
 CHECK(ts_sample_at(&l,26,&s) && s.time==1052);
 memset(data+128,0,128);
 data[256+24+12]^=1;
 CHECK(ts_log_open(&l,f) && l.damaged && l.samples==51);
 CHECK(l.last_time==1077 && l.last_utc==1077);
 CHECK(ts_sample_at(&l,50,&s) && s.time==1077);
 /* Cross-check every incremental result against the complete scan at
    page boundaries, with repeated extrema, eviction and sequence wrap. */
 for(unsigned compact=0;compact<2;compact++){
  memset(data,0,512);
  CHECK(ts_log_open(&l,f));
  l.sequence=UINT32_MAX-3;
  l.compact=compact;
  budget=100000;
  int16_t lo=0,hi=0;
  for(unsigned i=0;i<1400;i++){
   unsigned before=l.samples;
   int t=(int)(i/145)*10+(int)(random_word()%6)-100;
   CHECK(ts_append(&l,1000+i,t,1,true)==LOG_OK);
   CHECK(ts_update_bounds(&l,before,t,&lo,&hi));
   if(!l.pending && (i%37==0 || l.samples<=before)){
    ts_log check=l;
    int16_t a=0,b=0;
    CHECK(ts_extrema(&check,&a,&b) && lo==a && hi==b);
   }
  }
 }
 return 0;
}
