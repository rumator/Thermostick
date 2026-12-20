/* Vendor HID. Host sends one SET_REPORT, reply via interrupt IN. */
static uint8_t staging[512];
static unsigned staged;
static void set_paused(bool stop){
 flush_samples();
 if(paused==stop || DIAG)return;
 paused=stop;
 if(stop)message(6);
 else{
  if(finished){view.pending=view.active=view.latched=NORMAL;finished=false;view.post=0;}
  logbook.closed=logbook.new_run=true;next_sample=0;
 }
 checkpoint_run();
}
static __attribute__((noinline)) unsigned command20(const uint8_t *p){
 unsigned op=p[2],x=ts_read32(p+4),y=ts_read32(p+8);
 if(!op || op==14)return 0;
 if(request)return 2;
 if(op>=9 && op<=12){
  if(x!=device_tag || y!=0x32555354 || emergency)return 3;
  if(op==9 && (DIAG || !storage_ok))return 2;
  if(!DIAG && storage_ok)flush_samples();
  if(op==9 && (DIAG || !mark_clear()))return 4;
  if(op==10 || op==12)message(8);
  request=op;return 0;
 }
 if(emergency || DIAG || !storage_ok || m.ejected)return 2;
 /* Power-only change: keep the current run, alarms and sampling deadline. */
 if(op==13){
  if(ts_read32(p+12)!=device_tag || x!=view.generation || y>TS_POWER_MODE_PERFORMANCE)return 3;
  if(view.config.value[TS_POWER_MODE]==(int)y)return 0;
  ts_config next=view.config;
  next.value[TS_POWER_MODE]=y;
  uint32_t seq;
  if(ts_save_settings(&view.eeprom,&next,&seq)!=VALID)return 6;
  view.config=next;view.generation=mounted_generation=seq;
  staged=0;checkpoint_run();return DIAG?4:0;
 }
 if(op==8)return x!=device_tag || y>11 || !save_label(p+12,y);
 if(op==1 || op==2){
  if(view.config.value[TS_MODE]==TS_MODE_THERMOMETER || !clock_ok)return 3;
  if(op==1 && !manual_start())return 4;
  set_paused(op==2);return DIAG!=0;
 }
 if(op==3){
  flush_samples();return DIAG || !synchronize(x);
 }
 if(op==4){
  unsigned f=p[12];
  if(f>7 || (x && x<ORIGIN) || (y && (y<ORIGIN || y<=x)) || x>=4102444800u || y>=4102444800u)return 3;
  flush_samples();if(DIAG)return 2;
  unsigned a=plan_start,b=plan_end,c=options;
  options=f;plan_start=x;plan_end=y;
  if(!commit_service(volume,0)){plan_start=a;plan_end=b;options=c;return 4;}
  logbook.compact=(options&1) && view.config.value[TS_MODE]==TS_MODE_LOGGER;
  logbook.closed=logbook.new_run=true;
  next_sample=due_after_last();return 0;
 }
 if(op==5){
  if(!x)staged=0;
  if(x!=staged || !y || y>52 || x+y>sizeof staging)return 3;
  memcpy(staging+x,p+12,y);staged+=y;return 0;
 }
 if(op==7){
  extern bool ts_previous(ts_memory *,ts_config *,uint32_t *);
  flush_samples();if(DIAG)return 2;
  if(x!=view.generation || !ts_previous(&view.eeprom,&view.config,&view.generation))return 7;
  staged=0;goto changed;
 }
 if(op==6){
  if(!staged || x!=staged || ts_crc32(staging,x)!=y || view.generation!=ts_read32(p+12))return 5;
  flush_samples();if(DIAG)return 2;
  staged=0;
  unsigned generation=view.generation;
  if(!ts_configure(&view,staging,x,&m.detail))return 6;
  if(view.generation==generation)return 0;
changed:
  message(10+view.config.value[TS_MODE]);
  mounted_generation=view.generation;
  logbook.closed=logbook.new_run=true;
  view.pending=view.active=view.latched=NORMAL;view.post=0;view.total=0;finished=false;
  paused=view.config.value[TS_MODE]!=TS_MODE_THERMOMETER && (await_start || !view.config.value[TS_AUTO_START]);
  logbook.compact=(options&1) && view.config.value[TS_MODE]==TS_MODE_LOGGER;
  next_sample=due_after_last();checkpoint_run();
  return 0;
 }
 return 1;
}
static void hid_reply(uint8_t *p){
 /* Only tagged telemetry requests replace the final sequence field. */
 unsigned last=(!p[2] && ts_read32(p+4)==1)?device_tag:logbook.sequence;
 unsigned op=p[2],err=command20(p);
 p[0]='T';p[1]='S';p[2]=err;
 unsigned mode=view.config.value[TS_MODE];
 unsigned state=!sampling_now()?32:mode==TS_MODE_MONITOR?64:mode==TS_MODE_THERMOMETER?128:0;
 unsigned data[]={previous,d.temp,supply_mv,logbook.samples,
  paused|state|((DIAG!=0)<<4)|((!!logbook.writing)<<1)|(emergency<<2)|(scheduled(previous)<<3)|(d.status<<8)|(view.active<<16),
  view.generation,plan_start,plan_end,options,uptime,programmed,erased,shock_count,logbook.pages,last};
 /* Opt-in extension, zero means an older device. */
 if((!op && ts_read32(p+8)==1) || op==13)
  data[8]|=(view.config.value[TS_POWER_MODE]+1u)<<8;
 if(op==14){
  data[0]=off_seconds;data[1]=probe_timeouts;data[2]=host_wakes;
  data[3]=auto_wakes;data[4]=key_wakes;data[5]=STOPS;data[6]=probe_age;data[7]=usb_window;data[14]=device_tag;
 }
 memcpy(p+4,data,sizeof data);
}
