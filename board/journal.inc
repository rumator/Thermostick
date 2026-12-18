/* Two independent rings in 20 previously blank pages. Last word seals each record. */
#define EVENT_BASE 0x08017600u
#define RUN_BASE   0x08017c00u
#define RUN_SLOTS 64u
typedef struct { uint32_t base,slots,seq,index; } journal;
static journal events,run_state;
static ts_notice event_copy[TS_NOTICES];
static bool finished;
static bool valid_entry(unsigned a){
 return W(a) && W(a+12)==(ts_crc32((void *)a,12)|1u);
}
static void open_journal(journal *j,unsigned base,unsigned slots){
 *j=(journal){base,slots,0,slots-1};
 for(unsigned i=0;i<slots;i++){
  unsigned a=base+i*16;
  if(valid_entry(a) && (!j->seq || (int32_t)(W(a)-j->seq)>0)){
   j->seq=W(a);j->index=i;
  }
 }
}
static bool commit_entry(journal *j,unsigned x,unsigned y){
 unsigned i=(j->index+1)%j->slots;
 for(unsigned k=0;k<j->slots;k++,i=(i+1)%j->slots){
  unsigned a=j->base+i*16;
  if(!(i%8)){
   if(j->seq && i/8==j->index/8)return false;
   if(!nv_erase((void*)j->base,i*16))return false;
  }
  if(W(a)||W(a+4)||W(a+8)||W(a+12))continue;
  unsigned seq=j->seq+1;if(!seq)seq=1;
  if(!nv_op(a,seq,false) || !nv_op(a+4,x,false) || !nv_op(a+8,y,false) ||
     !nv_op(a+12,ts_crc32((void*)a,12)|1u,false) || !valid_entry(a))return false;
  j->seq=seq;j->index=i;return true;
 }
 return false;
}
static void alarm_notice(unsigned type,unsigned utc,int t){
 if(!view.config.value[TS_EVENT_LOG])return;
 if(!commit_entry(&events,utc,(logbook.writing<<20)|(type<<16)|(uint16_t)t))DIAG=0xbad00003;
}
static void freeze_events(void){
 view.notices=event_copy;view.notice_count=0;
 for(unsigned k=1;k<=events.slots;k++){
  unsigned a=events.base+16*((events.index+k)%events.slots);
  if(valid_entry(a))event_copy[view.notice_count++]=(ts_notice){W(a+4),(int16_t)W(a+8),W(a+8)>>16};
 }
}
static uint32_t trigger_utc;
static void checkpoint_run(void){
 if(!storage_ok || view.config.value[TS_MODE]==TS_MODE_THERMOMETER)return;
 unsigned bits=(paused?1:0)|(finished?2:0)|(view.post?4:0);
 unsigned end=view.post?trigger_utc:0;
 if(!commit_entry(&run_state,(view.generation<<3)|bits,end)){
  DIAG=0xbad00004;paused=true;
 }
}
static void restore_run(void){
 open_journal(&events,EVENT_BASE,TS_NOTICES);
 open_journal(&run_state,RUN_BASE,RUN_SLOTS);
 if(!run_state.seq || !storage_ok)return;
 unsigned a=run_state.base+16*run_state.index,meta=W(a+4);
 if((meta>>3)!=(view.generation&0x1fffffffu))return;
 if(view.config.value[TS_RESUME])paused=meta&1;
 if(view.config.value[TS_MODE]!=TS_MODE_BLACKBOX)return;
 finished=(meta&2)!=0;
 if(meta&4){
  trigger_utc=W(a+8);
  view.post=TS_POST_SAMPLES;
  for(unsigned n=logbook.samples;n && view.post;n--){
   ts_sample sample;
   if(!ts_sample_at(&logbook,n-1,&sample)){paused=true;return;}
   if(sample.session!=logbook.session || sample.time<=trigger_utc)break;
   view.post--;
  }
  if(!view.post)finished=true;
 }
 if(finished)paused=true;
}
