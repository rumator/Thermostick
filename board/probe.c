/* Diagnostic only. Runs from SRAM after reset under debugger control.
   No MCU flash, EEPROM or backup-domain writes. Requires a running RTC source. */
#include "display.h"
#define REG(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define LCD 0x40002400u
#define RCC 0x40021000u
#define PORT_H 0x50001c00u
static volatile struct {
    uint32_t signature,stage,clock,button,edges,updates,last_sr;
#ifdef SENSOR_TEST
    uint32_t raw;
    int32_t temperature;
    uint32_t status,samples;
    int32_t minimum,maximum;
    uint32_t log_status,stored;
#endif
} report __attribute__((section(".report")));

static void stop(void){for(;;)__asm volatile("nop");}
static void fault(void){report.stage=0xef;stop();}
void probe_reset(void);
__attribute__((section(".vectors"),used))
static const uintptr_t vectors[48]={
    0x20004f00u,(uintptr_t)probe_reset,[2 ... 47]=(uintptr_t)fault
};

static bool wait_sr(uint32_t mask,uint32_t expected){
    for(unsigned i=0;i<200000;i++){
        report.last_sr=REG(LCD+8);
        if((report.last_sr&mask)==expected)return true;
    }
    return false;
}
static void lcd_pins(uint32_t port,uint32_t pins){
    for(unsigned i=0;i<16;i++)if(pins&(1u<<i)){
        uint32_t alt=port+0x20+4*(i/8),shift=4*(i%8);
        REG(alt)=(REG(alt)&~(15u<<shift))|(1u<<shift);
        REG(port+0x0c)&=~(3u<<(2*i));
        REG(port)=(REG(port)&~(3u<<(2*i)))|(2u<<(2*i));
    }
}
#ifdef SENSOR_TEST
#include "log.h"
#include <string.h>
static uint8_t history[4096] __attribute__((section(".history"),aligned(4)));
static ts_log logbook;
static bool write_word(void *base,uint32_t offset,uint32_t value){
    if(offset>sizeof history-4 || (offset&3))return false;
    ts_put32((uint8_t*)base+offset,value);
    return true;
}
static bool erase_page(void *base,uint32_t offset){
    if(offset>sizeof history-TS_PAGE || offset%TS_PAGE)return false;
    memset((uint8_t*)base+offset,0,TS_PAGE);
    return true;
}
extern unsigned sense(uint32_t *,int32_t *);
static void paint(void){
    ts_frame f;
    uint32_t raw=0;
    int32_t t=-32768;
    unsigned status=sense(&raw,&t);
    report.raw=raw;report.temperature=t;report.status=status;
    if(status)ts_digits(&f,9900+status);
    else {
        report.log_status=ts_append(&logbook,report.samples,t,1,true);
        report.stored=logbook.samples;
        if(t<report.minimum)report.minimum=t;
        if(t>report.maximum)report.maximum=t;
        ts_temperature(&f,t,false,true,false);
    }
    report.samples++;
#else
static void paint(unsigned high){
    REG(0x40007000u)|=1u<<8; ts_frame f;
    if(high)ts_digits(&f,1234);
    else ts_temperature(&f,249,false,true,false);
#endif
    if(!wait_sr(4,0)){REG(0x40007000u)&=~(1u<<8); report.stage=0xe3;stop();}
    for(unsigned i=0;i<4;i++)REG(LCD+0x14+8*i)=f.com[i];
    REG(LCD+8)=4;
    if(!wait_sr(4,0)){REG(0x40007000u)&=~(1u<<8); report.stage=0xe4;stop();}
    report.updates++;
}
void probe_main(void){
    REG(0xe000ed08)=0x20000000u;
    report.signature=0x54535031;report.stage=1;report.button=0;report.edges=report.updates=report.last_sr=0;
    report.clock=REG(RCC+0x50);
    uint32_t source=(report.clock>>16)&3u;
    if(!((source==1 && (report.clock&512)) || (source==2 && (report.clock&2)))){
        report.stage=0xe1;stop();
    }
    REG(RCC+0x2c)|=0x83u;
    (void)REG(RCC+0x2c);
    REG(PORT_H)&=~3u;
    REG(PORT_H+0x0c)&=~3u;
    REG(RCC+0x38)|=(1u<<9)|(1u<<28);
    (void)REG(RCC+0x38);
    REG(0x40007000u)|=1u<<8;
    (void)REG(0x40007000u);
    REG(LCD)=0;
    lcd_pins(0x50000000u,0x0706u);
    lcd_pins(0x50000400u,0xfe03u);
    for(unsigned i=0;i<16;i++)REG(LCD+0x14+i*4)=0;
    REG(LCD+8)=4;
    REG(LCD+4)=0x00c1cc10u;
    REG(LCD)=0x4cu;
    REG(LCD)|=1u;
    if(!wait_sr(32,32)){REG(0x40007000u)&=~(1u<<8); report.stage=0xe2;stop();}
    if(!wait_sr(0x31,0x31)){REG(0x40007000u)&=~(1u<<8); report.stage=0xe5;stop();}
    report.button=REG(PORT_H+0x10)&1;
#ifdef SENSOR_TEST
    memset(history,0,sizeof history);
    report.stored=0;report.log_status=0;
    if(!ts_log_open(&logbook,(ts_memory){history,history,sizeof history,write_word,erase_page})){
        report.stage=0xe6;stop();
    }
    report.samples=0;report.minimum=1001;report.maximum=-501;
    unsigned previous=0xff;
    for(;;){
        unsigned now=REG(0x40002800u)&0x7f;
        (void)REG(0x40002804u);
        if(now!=previous){previous=now;paint();report.stage=2;}
    }
#else
    paint(report.button);
    report.stage=2;
    unsigned stable=0, elapsed=0;
    unsigned previous=REG(0x40002800u)&0x7f;
    unsigned pattern=report.button;
    for(;;){
        unsigned now=REG(0x40002800u)&0x7f;
        (void)REG(0x40002804u);
        if(now!=previous){
            previous=now;
            if(++elapsed==2){
                elapsed=0;pattern^=1;paint(pattern);
            }
        }
        unsigned sample=REG(PORT_H+0x10)&1;
        if(sample==report.button){stable=0;continue;}
        if(++stable>=2000){
            stable=0;report.button=sample;report.edges++;pattern=sample;elapsed=0;paint(sample);
        }
    }
#endif
}
__attribute__((naked,noreturn)) void probe_reset(void){
    __asm volatile("cpsid i\nldr r0, =0x20004f00\nmsr msp,r0\nmovs r0,#0\nmsr control,r0\nisb\nb probe_main");
}
