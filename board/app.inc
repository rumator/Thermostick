/* 2.0 application. USB sees a frozen copy of the log. */
#include "display.h"
extern uint8_t __zero_start[],__zero_end[],web_begin[],web_end[];
extern unsigned sense(uint32_t *,int32_t *);
static ts_disk disk;
static ts_inbox box;
static ts_recorder view;
static ts_log logbook;
#include "nv.inc"
static bool storage_ok,mounted,usb_off;
static unsigned off_seconds,dp_high,dp_low,auto_wakes,key_wakes,dm_high;
static unsigned line_seen,previous_lines;
static bool usb_window;
static uint32_t quiet_ms;
static uint32_t mounted_generation,previous,next_sample,wake_until;
#include "rtc.inc"
#include "service.inc"
static bool lcd_ok,paused,low;
static int32_t sum;
static unsigned screen,until,taps,deadline;

static unsigned pressed,stable,attached,show_label,label_until,fast_until;
static void flush_samples(void){
 if(!emergency && !ts_flush(&logbook)){paused=true;DIAG=0xbad00005;}
}
static bool scheduled(unsigned t){
 return (plan_start||plan_end) && (logbook.writing || t<plan_start || (plan_end && t>=plan_end));
}
static bool usb_blocked(void){
 return mounted && !m.ejected && !view.config.value[TS_USB_LOGGING];
}
static bool sampling_now(void){
 return !paused && !emergency && clock_ok && storage_ok && !DIAG && !d.status &&
        !scheduled(previous) && !usb_blocked() && (!mounted || m.ejected || !W(0x20004f74u));
}
static unsigned step_seconds(unsigned utc){
 unsigned base=view.config.value[TS_INTERVAL];
 return (options&2) && utc<fast_until && base>1?base/5+1:base;
}
static void message(unsigned id){
 show_label=id;label_until=previous+(id>=10?3:2);
}

#include "journal.inc"
static void sample_due(uint32_t utc,int32_t t){
 int32_t *v=view.config.value;
 unsigned mode=v[TS_MODE];
 if(emergency || scheduled(utc)){if(!emergency)flush_samples();return;}
 if(paused || utc<next_sample || usb_blocked())return;
 if(view.total && (t-view.current>=10 || view.current-t>=10)){shock_count++;fast_until=utc+120;}
 unsigned step=step_seconds(utc);
 next_sample=utc+step;
 if(!view.total || t<view.run_min)view.run_min=t;
 if(!view.total || t>view.run_max)view.run_max=t;
 if(view.total>=1500000){view.total=0;view.run_min=view.run_max=t;}
 if(!view.total)sum=0;
 sum+=t;view.total++;view.current=t;
 bool tail=view.post!=0;
 unsigned old=view.active;
 if(mode!=TS_MODE_THERMOMETER && v[TS_ALARM]){
  ts_alarm_reading(&view,utc,t);
  if(old && view.active!=old)alarm_notice(RECOVERY,utc,t);
  if(view.active && view.active!=old)alarm_notice(view.active==LOW?BELOW:ABOVE,utc,t);
  if(!tail && view.post){trigger_utc=utc;checkpoint_run();}
 }
 if(mode==TS_MODE_THERMOMETER || mode==TS_MODE_MONITOR || !storage_ok || paused)return;
 bool circular=mode==TS_MODE_BLACKBOX || v[TS_MEMORY_MODE]==TS_MEMORY_MODE_CIRCULAR;
 unsigned before=logbook.samples;
 enum ts_log_result result=ts_append(&logbook,utc,t,step,circular);
 if(result!=LOG_OK){
  paused=true;
  if(result==LOG_ERROR)DIAG=0xbad00005;
  else{message(7);checkpoint_run();}
  return;
 }
 d.valid=logbook.samples;
 if(!ts_update_bounds(&logbook,before,t,&view.minimum,&view.maximum))fault();
 if(tail && !--view.post){finished=true;paused=true;flush_samples();checkpoint_run();}
}
#include "lcd.inc"
static int unbcd(unsigned x){return ((x>>4)&15)*10+(x&15);}
#define RTC_MARK W(RTC+0x50)
#define REL_TAG 0x54530000u
#define ORIGIN 978307200u
static bool auto_usb(void){
 return mounted && view.config.value[TS_POWER_MODE]==TS_POWER_MODE_NORMAL;
}
static bool eco(void){
 return view.config.value[TS_POWER_MODE]!=TS_POWER_MODE_PERFORMANCE && !mounted;
}
static uint32_t now_utc(void){
 if(!clock_ok)return 0;
 unsigned t=W(0x40002800),date=W(0x40002804);
 int fields[]={2000+unbcd(date>>16),unbcd((date>>8)&31),unbcd(date&63),
               unbcd((t>>16)&63),unbcd((t>>8)&127),unbcd(t&127)};
 uint32_t utc;
 if(!ts_calendar(fields,&utc))return 0;
 if(logbook.writing)return utc>=ORIGIN?utc-ORIGIN+1:0;
 return utc;
}
/* Both EU transitions occur at 01:00 UTC on the last Sunday. */
static bool summer_time(unsigned month,unsigned day,unsigned weekday,bool past_cutover){
 if(month!=3 && month!=10)return month>3 && month<10;
 bool after=day>=25+weekday && (weekday || past_cutover);
 return after==(month==3);
}
static __attribute__((noinline)) unsigned local_hhmm(unsigned utc,int offset,unsigned prague){
 if(prague){
  unsigned dr,tr;
  ts_datetime(utc,&dr,&tr);
  offset=summer_time(unbcd((dr>>8)&31),unbcd(dr&63),(dr>>13&7)%7,tr>=0x10000)?120:60;
 }
 unsigned minutes=(utc/60+offset)%1440;
 return minutes/60*100+minutes%60;
}
static __attribute__((noinline)) void storage_percent(ts_frame *f,unsigned pages){
 /* Use the same decimal point and leading-zero suppression as temperature. */
 ts_temperature(f,(pages*1000+383)/767,false,false,TS_NONE);
 f->com[2]&=~(1u<<15); /* no degree symbol or unit */
}
static void recover_clock(void){
 if(!oscillator || !storage_ok)return;
 if(clock_ok && (RTC_MARK&0xffff0000u)!=REL_TAG && now_utc()>=ORIGIN)return;
 if(clock_ok && epoch && RTC_MARK==(REL_TAG|epoch) && !time_base(epoch)){
  logbook.writing=epoch;
  if(now_utc())return;
 }
 clock_ok=false;
 if(epoch>=4095)return;
 epoch++;
 offsets[epoch%EPOCHS]=0;
 if(!commit_service(volume,0))return;
 RTC_MARK=REL_TAG|epoch;
 if(RTC_MARK!=(REL_TAG|epoch))return;
 if(set_calendar(ORIGIN)){logbook.writing=epoch;TSTATE=2;}
}
static uint32_t due_after_last(void){
 return logbook.samples && logbook.session==logbook.writing?logbook.last_time+view.config.value[TS_INTERVAL]:0;
}
static __attribute__((noinline)) bool synchronize(unsigned when){
 bool recover=!clock_ok;
 unsigned id=logbook.writing,elapsed=id?now_utc():0;
 if(when>=4102444800u || when<ORIGIN || when<=logbook.last_utc || (id && (!elapsed || when-elapsed<=logbook.last_utc || when<elapsed+ORIGIN))){
  TSTATE=3;return false;
 }
 if(id){
  offsets[id%EPOCHS]=when-elapsed;
  if(!commit_service(volume,0)){offsets[id%EPOCHS]=0;TSTATE=4;return false;}
  if(logbook.session==id)logbook.last_utc=when-elapsed+logbook.last_time;
 }
 if(!set_calendar(when)){
  if(id)clock_ok=false;
  TSTATE=4;return false;
 }
 RTC_MARK=0;logbook.writing=0;wakeup_ok=false;
 previous=until=wake_until=0;view.pending=NORMAL;
 next_sample=logbook.last_utc?logbook.last_utc+view.config.value[TS_INTERVAL]:0;
 if(recover)paused=!storage_ok || finished || (view.config.value[TS_MODE]!=TS_MODE_THERMOMETER && (await_start || !view.config.value[TS_AUTO_START]));
 return true;
}
/* Only a newly created Windows system directory can seed a lost RTC.
   FAT creation time is local. Never replace a running UTC clock. */
static bool seen_windows;
void windows_clock(const uint8_t *p){
 if(seen_windows || !logbook.writing || !storage_ok || emergency || DIAG)return;
 for(unsigned i=0;i<512;i+=32,p+=32){
  if(memcmp(p,"SYSTEM~1   ",11) || (p[11]&0x1e)!=0x16 || p[13]>199 || !(p[26]|p[27]))continue;
  unsigned date=p[16]+256u*p[17],t=p[14]+256u*p[15];
  int fields[]={1980+(date>>9),(date>>5)&15,date&31,t>>11,(t>>5)&63,2*(t&31)+p[13]/100};
  uint32_t local;
  if(fields[0]<2024 || !ts_calendar(fields,&local))continue;
  int minutes=view.config.value[TS_UTC_OFFSET];
  if(options&4){
   /* Prague wall time. Both transition Sundays have an unusable 02:xx. */
   unsigned month=fields[1],day=fields[2],hour=fields[3];
   unsigned weekday=(local/86400+4)%7;
   if((month==3 || month==10) && day>=25 && !weekday && hour==2)continue;
   minutes=summer_time(month,day,weekday,hour>=3)?120:60;
  }
  seen_windows=true;
  flush_samples();
  if(!DIAG)synchronize(local-minutes*60);
  return;
 }
}
static void tick(void){
 uint32_t utc=now_utc();
 if(!utc){
  if(lcd_ok && !(W(LCD+8)&4)){
   ts_frame f;ts_digits(&f,9906);
   for(unsigned i=0;i<4;i++)W(LCD+20+i*8)=f.com[i];
   W(LCD+8)=4;
  }
  return;
 }
 if(utc==previous)return;
 if(utc<previous)view.pending=NORMAL;
 previous=utc;
 uptime++;W(RTC+0x58)++;
 if(uptime==11)W(0x20004fe4)=0;
 int32_t *v=view.config.value;
 uint32_t raw=0;int32_t t=0;
 static bool blanked;
 bool visible=auto_usb() || v[TS_DISPLAY]==TS_DISPLAY_ALWAYS || (v[TS_DISPLAY]==TS_DISPLAY_BUTTON && utc<wake_until);
 if(visible)blanked=false;
 bool reuse=false;
 if(!emergency && quiet_ms>=5000 && eco() && (paused || utc<next_sample) && !pressed && !request){
  if(blanked)return;
  if(visible && !paused && !view.pending && view.total && !v[TS_DISPLAY_ROTATE] && utc>until+1 && v[TS_DISPLAY]==TS_DISPLAY_ALWAYS && !d.status)reuse=true;
 }
 /* RTC already wakes us each second. Never start the ADC just to blink. */
 if(reuse)t=d.temp;
 else{d.status=sense(&raw,&t);d.adc=raw;t+=v[TS_OFFSET];d.temp=t;}
 if(supply_mv){
  low=supply_mv<(low?2600u:2500u);
  emergency=supply_mv<(emergency?2400u:2200u);
 }
 if(d.status || paused)view.pending=NORMAL;
 bool protect=false;
 if(mounted && !m.ejected && view.log.pages && utc>=next_sample && (v[TS_MODE]==TS_MODE_LOGGER || v[TS_MODE]==TS_MODE_BLACKBOX)){
  unsigned pages=logbook.mem.size/TS_PAGE;
  unsigned target=(logbook.first+logbook.pages)%pages;
  bool new_page=logbook.compact || (options&2) || logbook.session!=logbook.writing || logbook.closed || logbook.interval!=(unsigned)v[TS_INTERVAL] ||
                utc-logbook.last_time!=(unsigned)v[TS_INTERVAL];
  protect=new_page && ((target+pages-view.log.first)%pages<view.log.pages);
 }
 W(0x20004f74u)=protect;
 if(!protect && !d.status && !emergency)sample_due(utc,t);
 W(0x20004f88)=view.active|(view.latched<<8)|(view.pending<<16);
 W(0x20004f8c)=view.alarms;
 W(0x20004f90)=view.post;
 W(0x20004f94)=view.total;
 W(0x20004f98)=events.seq;
 W(0x20004f9c)=finished;
 if(lcd_ok && !(W(LCD+8)&4)){
  ts_frame f={{0}};
  blanked=!visible;
  if(emergency){f.com[0]=1u<<15;}
  else if(utc<label_until)ts_label(&f,show_label);
  else if(visible){
   if(!storage_ok || DIAG)ts_digits(&f,9905);
   else if(logbook.writing && !(utc%15))ts_label(&f,9);
   else if(d.status)ts_digits(&f,9900+d.status);
   else {
    int shown=auto_usb()?t:view.total?view.current:t;
    if(utc<until && view.total){
     shown=screen==2?view.run_min:screen==3?view.run_max:screen==4?sum/(int)view.total:t;
    }else if(v[TS_DISPLAY_ROTATE] && view.total){
     unsigned phase=(utc/v[TS_DISPLAY_INTERVAL])%3;
     if(phase==1)shown=view.run_min;
     if(phase==2)shown=view.run_max;
    }
    if(utc<until && screen==5)ts_digits(&f,supply_mv);
    else if(utc<until && screen==7){
     if(logbook.writing || utc<ORIGIN)ts_label(&f,9);
     else ts_digits(&f,local_hhmm(utc,v[TS_UTC_OFFSET],options&4));
    }else if(utc<until && screen==8)storage_percent(&f,logbook.pages);
    else{
     bool measuring=sampling_now();
     enum ts_indicator icon=TS_NONE;
     if(v[TS_ALARM] && v[TS_MODE]!=TS_MODE_THERMOMETER){
      if(view.latched)icon=TS_CROSS;
      else if(measuring && view.total)icon=view.pending?(utc&1):TS_CHECK;
     }
     ts_temperature(&f,shown,v[TS_UNIT]==TS_UNIT_F,measuring && (v[TS_MODE]==TS_MODE_LOGGER || v[TS_MODE]==TS_MODE_BLACKBOX),icon);
     if(utc&1)f.com[v[TS_UNIT]==TS_UNIT_F?3:2]&=~(1u<<15);
    }
   }
  }
  if(low)f.com[0]|=1u<<15;
  for(unsigned i=0;i<4;i++)W(LCD+20+i*8)=f.com[i];
  W(LCD+8)=4;
 }
}
unsigned sensor_status,device_tag;
static void snapshot(void){
 sensor_status=d.status;
 /* A remount replaces the protected snapshot. The ring keeps one spare page. */
 W(0x20004f74u)=0;
 static uint16_t starts[(LOG_BYTES)/TS_PAGE];
 flush_samples();
 mounted_generation=view.generation;view.log=logbook;
 if(logbook.pending)view.log.samples-=logbook.pending;
 if(!ts_index(&view.log,starts,sizeof starts/sizeof *starts))fault();
 view.log.mem.write=0;view.log.mem.erase=0;
 freeze_events();view.finished=finished;
 view.time=logbook.writing?0:now_utc();view.clock_result=TSTATE;view.running_snapshot=sampling_now();
 if(!ts_mount(&disk,&view,web_begin,(uintptr_t)web_end-(uintptr_t)web_begin))fault();
 seen_windows=false;
 if(!ts_inbox_begin(&box,&disk))fault();
 ts_msc_init(&m,&box,&view);d.bytes=disk.csv_size;
}
static void app_start(void){
 /* STM32L0 UID words at offsets 0, 4 and 0x14 (ST HAL). Correlation only. */
 unsigned uid[]={W(0x1ff80050),W(0x1ff80054),W(0x1ff80064)};
 device_tag=ts_crc32(uid,sizeof uid);
 memset((void*)0x20004f60u,0,12);
 W(0x20004f74u)=0;W(0x20004fa4)=0;
 W(0x40003000)=0xcccc;W(0x40003000)=0x5555;
 W(0x40003004)=6;W(0x40003008)=4095;
 wait_ready(0x4000300c,7,0);
 feed();load_label();
 reset_flags=W(0x20004fe8);
 rtc_start();
 CSR|=1u<<23;
 if(W(RTC+0x60)!=0x54533230){W(RTC+0x54)=W(RTC+0x58)=0;W(RTC+0x60)=0x54533230;}
 boot_count=++W(RTC+0x54);

 if(oscillator)lcd_start();else {W(RCC+0x2c)|=0x83;W(0x50001c00)&=~3u;}
 view.ready=true;ts_defaults(&view.config);
 int32_t *v=view.config.value;
 v[TS_INTERVAL]=1;v[TS_DISPLAY_INTERVAL]=1;
 DIAG=0;
 view.eeprom=region(NV_START,512);
 ts_result result=ts_load_settings(&view.eeprom,&view.config,&view.generation);
 storage_ok=ts_log_open(&logbook,region(NV_LOG,LOG_BYTES));
 if(result!=VALID && result!=EMPTY)storage_ok=false;
 if(!storage_ok || logbook.damaged){storage_ok=false;paused=true;DIAG=0xbad00002;}
 else{
  logbook.compact=(options&1) && v[TS_MODE]==TS_MODE_LOGGER;
  recover_clock();
  next_sample=due_after_last();
  paused=!v[TS_AUTO_START];
 }
 if(logbook.samples && !ts_extrema(&logbook,&view.minimum,&view.maximum))fault();
 restore_run();
 if(await_start)paused=true;
 if(!clock_ok || (logbook.session==logbook.writing && now_utc()<logbook.last_time))paused=true;
 if(storage_ok && v[TS_MODE]==TS_MODE_THERMOMETER && clock_ok)paused=false;
 d.valid=logbook.samples;
 show_label=1;label_until=now_utc()+1;
 tick();
 if(show_label==1)message(10+v[TS_MODE]);
 for(unsigned i=0;i<650000 && previous && !logbook.writing && logbook.samples<4 && !paused && v[TS_INTERVAL]==1 && !d.status && v[TS_MODE]==TS_MODE_LOGGER;i++){
  unsigned sec=W(0x40002800)&127;(void)W(0x40002804);
  if(sec!=(((previous%60)/10)*16+previous%10))tick();
 }
 snapshot();
}
/* Power down before switching D-/D+ to GPIO. Never drive the bus. */
static __attribute__((noinline)) void usb_sleep(void){
 if(usb_off || usb_window || (ISTR&(512|1024|0x8000)))return;
 H(USB+0x40)=1;H(USB+0x58)=0;H(USB+0x40)=3;ISTR=0;
 d.configured=d.address=pending=0;hid_out=false;
 usb_off=true;
}
static __attribute__((noinline)) void usb_probe(bool button){
 if(!usb_off)return;
 if(button)key_wakes++;
 else{
  off_seconds++;
  if(view.config.value[TS_POWER_MODE]!=TS_POWER_MODE_NORMAL)return;
  const unsigned pa=0x50000000u,mask=15u<<22;
  unsigned mode=W(pa),pull=W(pa+12),apb=W(RCC+0x38);
  W(RCC+0x38)=apb&~(1u<<23);(void)W(RCC+0x38);
  W(pa)=mode&~mask;
  W(pa+12)=(pull&~mask)|(5u<<22);
  for(volatile unsigned i=0;i<100;i++)__asm volatile("nop");
  unsigned lines=(W(pa+16)>>11)&3;
  W(pa+12)=pull;W(pa)=mode;
  W(RCC+0x38)=apb;(void)W(RCC+0x38);
  if(lines&2)dp_high++;else dp_low++;
  if(lines&1)dm_high++;
  /* Require two high samples before accepting a falling line. No
   * periodic attach: some boards always read low even without a host. */
  unsigned fell=line_seen&~lines;
  line_seen=previous_lines&lines;
  previous_lines=lines;
  if(!fell)return;
  auto_wakes++;
  usb_window=true;
 }
 H(USB+0x40)=1;
 for(volatile unsigned i=0;i<20000;i++){}
 H(USB+0x40)=0;ISTR=0;H(USB+0x50)=0;
 usb_off=false;
 if(button)quiet_ms=0;
 H(USB+0x58)=0x8000;
}
/* SOF and bus events identify an active host, not VBUS or cell presence. */
static __attribute__((noinline)) unsigned link_activity(unsigned flags,unsigned idle){
 if(usb_off)return 2;
 if(flags&(512|1024|0x8000)){
  usb_window=false;previous_lines=line_seen=0;
  if(d.configured)mounted=true;
  quiet_ms=0;
 }else if(idle>=5000)mounted=false;
 return auto_usb()?1:eco()?2:0;
}
static void poll_app(void){
 static unsigned last_second;
 unsigned sec=W(0x40002800)&127;(void)W(0x40002804);
 if(sec!=last_second){
  last_second=sec;feed();
  bool slow=quiet_ms>=5000 && eco() && !pressed && !(ISTR&(512|1024|0x8000));
  if(slow)W(RCC+12)|=0x90;
  tick();
  if(slow)W(RCC+12)&=~0xf0u;
  if(usb_off)usb_probe(false);
  else if(usb_window)usb_window=false;
 }
 /* 16 MHz HSI, SysTick wraps at 1 ms. Missed ticks only lengthen a hold. */
 static uint32_t ms,down;
 static bool long_press;
 if(W(0xe000e010)&(1u<<16)){
  if(ms==10000)W(0x20004fe4)=0;
  ms++;if(!(ms&255))feed();
  static unsigned pending_ms;
  if(request && ++pending_ms>=120 && ((!await_ack && m.phase==WAIT_CBW) || pending_ms>=2000))reboot(request);
  if(taps && !pressed && (int32_t)(ms-deadline)>=0){
   screen=taps;if(taps>1 && taps<=6)message(taps==6?10u+view.config.value[TS_MODE]:taps);until=previous+7;taps=0;W(0x20004fa4)=screen;
  }
  if(quiet_ms<5000)quiet_ms++;
  unsigned level=W(0x50001c10)&1;
  if(level==pressed)stable=0;
  else if(++stable>=30){
   stable=0;pressed=level;
   if(level){
    usb_probe(true);
    quiet_ms=0;down=ms;long_press=false;
    wake_until=previous+view.config.value[TS_DISPLAY_TIMEOUT];
   }else if(!long_press){
    if(!view.active)view.latched=NORMAL;
    if(m.ejected){
    H(USB+0x58)=0;
    for(volatile unsigned i=0;i<100000;i++){}
    snapshot();H(USB+0x58)=0x8000;
    }else{taps=taps%8+1;deadline=ms+420;}
   }
  }
  if(pressed && !long_press && ms-down>=2000){long_press=true;taps=0;}
  if(pressed && long_press && ms-down>=10000 && !request && !emergency){
   if(storage_ok && !DIAG)flush_samples();
   message(8);request=10;
  }
  if(!pressed && long_press){
   long_press=false;
   if(request)return;
   if(!emergency && storage_ok && clock_ok && view.config.value[TS_MODE]!=TS_MODE_THERMOMETER){
    if(paused && !manual_start())return;
    paused=!paused;flush_samples();if(paused)message(6);else logbook.closed=logbook.new_run=true;
    if(!paused){
     if(finished){view.pending=view.active=view.latched=NORMAL;finished=false;view.post=0;}
     next_sample=0;
    }
    checkpoint_run();
   }
  }
 }
 W(0x20004f78u)=paused;
 W(0x20004fa8)=logbook.writing;
 W(0x20004fac)=link_activity(ISTR,quiet_ms);
 if(m.ejected && !attached){
  flush_samples();attached=1;
 }
}
