#include "recorder.h"
#include <string.h>
#define CHECK(x) do {if(!(x)) return __LINE__;} while(0)
static uint8_t ee[6144],flash[4*TS_PAGE];
static int budget,writes;
static bool program(void *context,uint32_t a,uint32_t v){
    uint8_t *p=context;
    if(!budget) return false;
    if(context==flash && ts_read32(p+a)!=0)return false;
    budget--;writes++;ts_put32(p+a,v);return true;
}
static bool erase(void *context,uint32_t a){
    if(!budget)return false;
    budget--;memset((uint8_t*)context+a,0,TS_PAGE);return true;
}
static ts_memory e={ee,ee,sizeof ee,program,NULL},f={flash,flash,sizeof flash,program,erase};
static int storage(void){
    ts_config one,two,three,read;
    uint32_t seq=0;
    ts_defaults(&one);
    two=one;two.value[TS_OFFSET]=-42;
    three=two;three.value[TS_OFFSET]=27;
    CHECK(ts_crc32("123456789",9)==0xcbf43926);
    for(int cut=0;cut<42;cut++){
        memset(ee,0,sizeof ee);budget=500;
        CHECK(ts_load_settings(&e,&read,&seq)==EMPTY);
        CHECK(ts_save_settings(&e,&one,&seq)==VALID && seq==1);
        CHECK(ts_save_settings(&e,&two,&seq)==VALID && seq==2);
        int before=writes;
        CHECK(ts_save_settings(&e,&two,&seq)==UNCHANGED && writes==before);
        budget=cut;
        ts_result result=ts_save_settings(&e,&three,&seq);
        CHECK(ts_load_settings(&e,&read,&seq)==VALID);
        CHECK(read.value[TS_OFFSET]==(result==VALID?27:-42));
    }
    for(unsigned i=0;i<140;i++){
        ee[i]^=1;
        CHECK(ts_load_settings(&e,&read,&seq)==VALID && read.value[TS_OFFSET]==-42);
        ee[i]^=1;
    }
    budget=10000;
    uint8_t x[4];
    for(unsigned i=0;i<75;i++){
        ts_put32(x,i);CHECK(ts_commit(&e,EVENTS,x,4,&seq)==VALID);
    }
    for(unsigned i=0;i<62;i++){
        CHECK(ts_fetch(&e,EVENTS,i,x,4,&seq)==VALID && ts_read32(x)==74-i);
    }
    CHECK(ts_fetch(&e,EVENTS,62,x,4,&seq)==EMPTY);
    char text[768];ts_error error;
    size_t n=ts_format_config(&three,text,sizeof text);
    CHECK(n>0 && !ts_format_config(&three,text,n-1));
    CHECK(ts_parse((uint8_t*)text,n,&read,&error)==TS_OK && !memcmp(read.value,three.value,sizeof read.value));
    return 0;
}
static int logging(void){
    ts_log log;
    ts_sample s;
    for(int cut=0;cut<9;cut++){
        budget=10000;memset(flash,0,sizeof flash);
        CHECK(ts_log_open(&log,f));
        for(unsigned i=0;i<78;i++)
            CHECK(ts_append(&log,100+i*60,(int16_t)(i-50),60,true)==LOG_OK);
        CHECK(ts_append(&log,4780,28,60,false)==LOG_FULL);
        budget=cut;
        bool done=ts_append(&log,4780,28,60,true)==LOG_OK;
        CHECK(ts_log_open(&log,f));
        CHECK(log.samples==(done?53u:78u));
        for(unsigned j=0;j<log.samples;j++){
            unsigned i=j+(done?26:0);
            CHECK(ts_sample_at(&log,j,&s) && s.time==100+i*60 && s.tenths==(int)i-50);
        }
    }
    budget=10000;
    for(unsigned i=79;i<400;i++){
        CHECK(ts_append(&log,100+i*60,i-50,60,true)==LOG_OK);
        CHECK(ts_log_open(&log,f));
        CHECK(ts_sample_at(&log,log.samples-1,&s) && s.time==100+i*60 && s.tenths==(int)i-50);
    }
    CHECK(ts_append(&log,25000,-345,300,true)==LOG_OK);
    CHECK(ts_log_open(&log,f) && log.last_time==25000 && log.interval==300);
    CHECK(ts_append(&log,25000,15,300,true)==LOG_ERROR);
    return 0;
}
static int recording(void){
    ts_recorder r;
    ts_error err;
    ts_config c;
    uint32_t epoch=0;
    const char *iso="UTC=2024-02-29T12:34:56Z";
    CHECK(ts_clock((const uint8_t*)iso,strlen(iso),&epoch) && epoch==1709210096u);
    CHECK(!ts_clock((const uint8_t*)"UTC=2025-02-29T12:34:56Z",24,&epoch));
    CHECK(!ts_clock((const uint8_t*)"UTC=2001-13-40T24:34:56Z",24,&epoch));
    char text[768];
    for(int cut=0;cut<30;cut++){
        memset(ee,0,sizeof ee);memset(flash,0,sizeof flash);budget=5000;
        CHECK(ts_boot(&r,e,f) && r.config.value[TS_MODE]==TS_MODE_THERMOMETER);
        c=r.config;c.value[TS_MODE]=TS_MODE_LOGGER;c.value[TS_RESUME]=1;
        size_t n=ts_format_config(&c,text,sizeof text);
        CHECK(n && ts_configure(&r,(const uint8_t*)text,n,&err));
        CHECK(ts_start(&r,epoch));
        CHECK(ts_tick(&r,epoch,42,true,false)==RECORDED);
        budget=cut;
        (void)ts_tick(&r,epoch+60,53,true,false);
        budget=5000;
        CHECK(ts_boot(&r,e,f));
        CHECK(r.total==r.log.samples && r.total==(cut?2u:1u));
        CHECK(ts_tick(&r,epoch+60,53,true,false)==(cut?IDLE:RECORDED));
        CHECK(r.total==2 && r.current==53 && r.minimum==42 && r.maximum==53);
    }
    for(int mode=0;mode<4;mode++){
        memset(ee,0,sizeof ee);memset(flash,0,sizeof flash);budget=50000;
        CHECK(ts_boot(&r,e,f));
        CHECK(ts_calibrate(&r,-2));
        ts_defaults(&c);
        c.value[TS_MODE]=mode;
        if(mode==TS_MODE_THERMOMETER){
            c.value[TS_ALARM]=0;c.value[TS_EVENT_LOG]=0;c.value[TS_RESUME]=0;
        }else{
            c.value[TS_ALARM_DELAY]=60;
            c.value[TS_ALARM]=c.value[TS_RESUME]=c.value[TS_EVENT_LOG]=1;
        }
        c.value[TS_USB_LOGGING]=0;
        size_t n=ts_format_config(&c,text,sizeof text);
        CHECK(n && ts_configure(&r,(const uint8_t*)text,n,&err));
        CHECK(r.trim==-2 && r.config.value[TS_MODE]==mode);
        CHECK(ts_start(&r,epoch));
        CHECK(!ts_configure(&r,(const uint8_t*)text,n,&err));
        CHECK(ts_tick(&r,epoch,52,true,true)==IDLE);
        CHECK(ts_tick(&r,epoch,52,true,false)==RECORDED && r.current==50);
        CHECK(ts_tick(&r,epoch+1,60,true,false)==IDLE);
        CHECK(ts_tick(&r,epoch+60,85,true,false)==RECORDED && !r.active);
        CHECK(ts_boot(&r,e,f));
        if(mode==TS_MODE_THERMOMETER){
            CHECK(!r.running && !r.log.samples);continue;
        }
        CHECK(r.running && r.pending==HIGH);
        CHECK(ts_tick(&r,epoch+120,85,true,false)==RECORDED && r.active==HIGH);
        CHECK(ts_tick(&r,epoch+180,80,true,false)==RECORDED && r.active==HIGH);
        CHECK(ts_tick(&r,epoch+240,77,true,false)==RECORDED && !r.active && r.latched==HIGH);
        CHECK(ts_ack(&r) && !r.latched);
        CHECK(r.log.samples==(mode==TS_MODE_MONITOR?0u:5u));
        if(mode==TS_MODE_BLACKBOX){
            for(unsigned i=5;i<14;i++) CHECK(ts_tick(&r,epoch+60*i,50,true,false)==RECORDED);
            CHECK(ts_tick(&r,epoch+840,50,true,false)==FINISHED && !r.running);
            CHECK(r.log.samples==15);
        }else CHECK(ts_stop(&r,epoch+250));
        CHECK(ts_boot(&r,e,f) && !r.running && r.alarms==1);
        CHECK(ts_start(&r,epoch+900));
        CHECK(ts_tick(&r,epoch+900,0,false,false)==FAULT && !r.running);
    }
    return 0;
}
int test_main(void){
    int result=storage();
    if(result)return result;
    result=logging();
    if(result)return result;
    return recording();
}
