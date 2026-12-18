#include "recorder.h"
#include <string.h>

static enum ts_step consume(ts_recorder *,uint32_t,int16_t);
static bool saved(ts_result r){return r==VALID || r==UNCHANGED;}
static bool event(ts_recorder *r,unsigned type,uint32_t now){
    if(!r->config.value[TS_EVENT_LOG]) return true;
    uint8_t b[16];uint32_t seq;
    ts_put32(b,type);ts_put32(b+4,now);
    ts_put32(b+8,(uint32_t)r->current);ts_put32(b+12,r->generation);
    uint8_t prev[16];
    if(ts_fetch(&r->eeprom,EVENTS,0,prev,sizeof prev,&seq)==VALID && !memcmp(prev,b,sizeof b))return true;
    return saved(ts_commit(&r->eeprom,EVENTS,b,sizeof b,&seq));
}
static bool checkpoint(ts_recorder *r){
    uint8_t b[56];uint32_t seq;
    const uint32_t data[]={r->generation,r->running,r->start,r->time,r->total,r->alarms,
        r->post,r->active,r->pending,r->since,r->latched,(uint32_t)r->minimum,
        (uint32_t)r->maximum,(uint32_t)r->current};
    _Static_assert(sizeof b==sizeof data,"checkpoint width");
    for(unsigned i=0;i<sizeof b;i+=4) ts_put32(b+i,data[i/4]);
    if(saved(ts_commit(&r->eeprom,SESSION,b,sizeof b,&seq))) return true;
    r->ready=false;r->running=false;return false;
}
bool ts_boot(ts_recorder *r,ts_memory e,ts_memory f){
    *r=(ts_recorder){.eeprom=e};
    if(!ts_log_open(&r->log,f)) return false;
    ts_result status=ts_load_settings(&e,&r->config,&r->generation);
    if(status==EMPTY) ts_defaults(&r->config);
    else if(status!=VALID)return false;
    uint8_t b[56];uint32_t seq;
    status=ts_fetch(&e,TRIM,0,b,4,&seq);
    if(status==VALID){
        int32_t trim=(int32_t)ts_read32(b);
        if(trim < -100 || trim>100)return false;
        r->trim=trim;
    }else if(status!=EMPTY)return false;
    status=ts_fetch(&e,SESSION,0,b,sizeof b,&seq);
    if(status!=EMPTY && status!=VALID)return false;
    if(status==VALID && ts_read32(b)==r->generation){
        r->running=ts_read32(b+4) && r->config.value[TS_RESUME];
        r->start=ts_read32(b+8);r->time=ts_read32(b+12);r->total=ts_read32(b+16);
        r->alarms=ts_read32(b+20);r->post=ts_read32(b+24);r->active=ts_read32(b+28);
        r->pending=ts_read32(b+32);r->since=ts_read32(b+36);r->latched=ts_read32(b+40);
        r->minimum=(int16_t)ts_read32(b+44);r->maximum=(int16_t)ts_read32(b+48);
        r->current=(int16_t)ts_read32(b+52);
        r->next=r->total?r->time+r->config.value[TS_INTERVAL]:r->start;
        if(r->running && r->log.samples && r->log.last_time>r->time && r->log.last_time>=r->start){
            ts_sample sample;
            if(!ts_sample_at(&r->log,r->log.samples-1,&sample) ||
               sample.time<r->next || UINT32_MAX-sample.time<(uint32_t)r->config.value[TS_INTERVAL]) return false;
            if(consume(r,sample.time,sample.tenths)==FAULT)return false;
        }
    }else if(r->config.value[TS_AUTO_START]) {
        r->running=true;
    }
    r->ready=true;
    return true;
}
bool ts_configure(ts_recorder *r,const uint8_t *p,size_t n,ts_error *err){
    if(!r->ready || r->running)return false;
    ts_config next;
    if(ts_parse(p,n,&next,err)!=TS_OK)return false;
#ifdef TS_FLASH
    uint32_t seq=0;
    ts_result result=ts_save_settings(&r->eeprom,&next,&seq);
    if(result!=VALID && result!=UNCHANGED)return false;
    r->config=next;r->generation=seq;return true;
#else
    uint32_t gen;
    ts_result result=ts_save_settings(&r->eeprom,&next,&gen);
    if(!saved(result))return false;
    if(result==UNCHANGED)return true;
    ts_memory e=r->eeprom,f=r->log.mem;
    return ts_boot(r,e,f);
#endif
}
bool ts_calibrate(ts_recorder *r,int16_t value){
    if(!r->ready || r->running || value < -100 || value>100)return false;
    uint8_t b[4];uint32_t seq;
    ts_put32(b,(uint32_t)value);
    if(!saved(ts_commit(&r->eeprom,TRIM,b,4,&seq)))return false;
    r->trim=value;return true;
}
bool ts_start(ts_recorder *r,uint32_t now){
    if(!r->ready || r->running || (r->log.samples && now<=r->log.last_time))return false;
    r->start=r->next=now;
    r->time=r->total=r->alarms=r->post=r->since=0;
    r->pending=r->active=r->latched=0;
    r->minimum=r->maximum=r->current=0;
    r->running=true;
    if(!checkpoint(r))return false;
    if(event(r,START,now))return true;
    r->ready=r->running=false;
    return false;
}
static bool finish(ts_recorder *r,uint32_t now,unsigned type){
    r->running=false;
    return checkpoint(r)&&event(r,type,now);
}
bool ts_stop(ts_recorder *r,uint32_t now){
    return r->ready && r->running && finish(r,now,STOP);
}
bool ts_ack(ts_recorder *r){
    if(!r->ready || r->active)return false;
    r->latched=0;return checkpoint(r);
}
static bool alarm_step(ts_recorder *r,uint32_t now){
    const int32_t *v=r->config.value;
    int32_t lo=v[TS_ALARM_LOW],hi=v[TS_ALARM_HIGH],h=v[TS_HYSTERESIS],x=r->current;
    if(!v[TS_ALARM])return true;
    if(r->active){
        if((r->active==LOW && x<lo+h)||(r->active==HIGH && x>hi-h))return true;
        r->active=NORMAL;
        if(!v[TS_ALARM_LATCH])r->latched=NORMAL;
        if(!event(r,RECOVERY,now))return false;
    }
    unsigned side=x<lo?LOW:x>hi?HIGH:NORMAL;
    if(side!=r->pending){r->pending=side;r->since=now;}
    if(!side || now-r->since<(uint32_t)v[TS_ALARM_DELAY])return true;
    r->active=r->latched=side;r->pending=NORMAL;r->alarms++;
    if(v[TS_MODE]==TS_MODE_BLACKBOX && !r->post)r->post=TS_POST_SAMPLES;
    return event(r,side==LOW?BELOW:ABOVE,now);
}
enum ts_step ts_tick(ts_recorder *r,uint32_t now,int16_t raw,bool sensor_ok,bool usb){
    if(!r->ready)return FAULT;
    const int32_t *v=r->config.value;
    if(!r->running || now<r->next || (usb&&!v[TS_USB_LOGGING]))return IDLE;
    if(!r->start){
        r->start=now;
        if(!checkpoint(r))return FAULT;
    }
    int32_t x=raw+r->trim+v[TS_OFFSET];
    if(!sensor_ok || x<INT16_MIN || x>INT16_MAX || UINT32_MAX-now<(uint32_t)v[TS_INTERVAL]){
        finish(r,now,SENSOR_ERROR);return FAULT;
    }
    bool logged=v[TS_MODE]==TS_MODE_LOGGER || v[TS_MODE]==TS_MODE_BLACKBOX;
    if(logged){
        enum ts_log_result state=ts_append(&r->log,now,x,v[TS_INTERVAL],v[TS_MEMORY_MODE]==TS_MEMORY_MODE_CIRCULAR);
        if(state==LOG_FULL)return finish(r,now,FULL)?FINISHED:FAULT;
        if(state!=LOG_OK){r->ready=false;r->running=false;return FAULT;}
    }
    return consume(r,now,x);
}
static enum ts_step consume(ts_recorder *r,uint32_t now,int16_t x){
    const int32_t *v=r->config.value;
    if(!r->total || x<r->minimum)r->minimum=x;
    if(!r->total || x>r->maximum)r->maximum=x;
    r->current=x;r->time=now;r->next=now+v[TS_INTERVAL];r->total++;
    unsigned post=r->post;
    if(!alarm_step(r,now)){r->ready=r->running=false;return FAULT;}
    if(post && !--r->post)return finish(r,now,TRIGGER_END)?FINISHED:FAULT;
    if(v[TS_MODE]!=TS_MODE_THERMOMETER && !checkpoint(r))return FAULT;
    return RECORDED;
}

#ifdef TS_FLASH
void ts_alarm_reading(ts_recorder *r,uint32_t now,int16_t x){
    r->current=x;
    /* This target reports alarms on LCD and STATUS, without the EEPROM event log. */
    int previous=r->config.value[TS_EVENT_LOG];
    r->config.value[TS_EVENT_LOG]=0;
    alarm_step(r,now);
    r->config.value[TS_EVENT_LOG]=previous;
}
#endif
// Only 2000 through 2099 are accepted below.
bool ts_clock(const uint8_t *p,size_t n,uint32_t *out){
    if(n && p[n-1]=='\n')--n;
    if(n && p[n-1]=='\r')--n;
    const char pattern[]="UTC=0000-00-00T00:00:00Z";
    if(n!=sizeof pattern-1)return false;
    int fields[6]={0};unsigned field=0;
    for(unsigned j=0;j<n;j++){
        if(pattern[j]!='0'){
            if(p[j]!=pattern[j])return false;
            if(j && pattern[j-1]=='0')field++;
        }else{
            if(p[j]<'0' || p[j]>'9')return false;
            fields[field]=fields[field]*10+p[j]-'0';
        }
    }
    return ts_calendar(fields,out);
}
bool ts_calendar(const int *fields,uint32_t *out){
    int year=fields[0],month=fields[1],day=fields[2];
    if(year<2000 || year>2099 || month<1 || month>12 || day<1 ||
       fields[3]>23 || fields[4]>59 || fields[5]>59)return false;
    const int days[]={31,28+(year%4==0),31,30,31,30,31,31,30,31,30,31};
    if(day>days[month-1])return false;
    uint32_t d=10957+(year-2000)*365+(year-1997)/4+day-1;
    for(int m=1;m<month;m++)d+=days[m-1];
    *out=((d*24+fields[3])*60+fields[4])*60+fields[5];
    return true;
}
