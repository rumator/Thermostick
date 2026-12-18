#include <stdint.h>
#include <stdbool.h>
#define R(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define ADC 0x40012400u
#define PA 0x50000000u
#define RCC 0x40021000u
#ifdef TS_FLASH
#include "steps.inc"
#else
static const uint16_t thresholds[]={
#include "ntc.inc"
};
#endif
static bool wait_flag(unsigned reg,unsigned mask,unsigned value){
    for(unsigned i=0;i<100000;i++)if((R(reg)&mask)==value)return true;
    return false;
}
static void pause_short(void){
    for(volatile unsigned i=0;i<180;i++)__asm volatile("nop");
}
#ifdef TS_FLASH
unsigned supply_mv;
static void reference(void){
    static unsigned skip;
    if(skip){skip--;return;}
    /* Keep the sensor divider active during VREFINT conversion. */
    R(RCC+0x34)|=1;
    unsigned old=R(0x40010020);
    R(0x40010020)=old|257;
    R(ADC+0x308)|=1u<<22;
    R(ADC+0x28)=1u<<17;
    pause_short();pause_short();
    R(ADC)=8;
    R(ADC+8)|=4;
    unsigned val=wait_flag(ADC,8,8)?R(ADC+0x40)&65535u:0;
    unsigned mv=val?48000u*(*(volatile uint16_t*)0x1ff80078)/val:0;
    supply_mv=mv>=1700 && mv<=3700?mv:0;
    R(0x20004fa0)=supply_mv;
    R(0x40010020)=old;
    if(supply_mv)skip=29;
}
#endif
unsigned sense(uint32_t *raw,int32_t *temperature){
    unsigned status=1;
    R(PA+0x18)=8; /* preload PA3 high */
    R(PA)=(R(PA)&~(3u<<6))|(1u<<6)|(3u<<10);
    R(RCC+0x34)|=512;
    (void)R(RCC+0x34);
    R(RCC+0x24)|=512;
    R(RCC+0x24)&=~512u;
    R(ADC+0x10)=0xc000000du;
    R(ADC+0x14)=6;
    R(ADC+0x28)=32;
    R(ADC+8)=1u<<28;
    pause_short();
    R(ADC+8)|=1u<<31;
    if(!wait_flag(ADC+8,1u<<31,0))goto done;
    pause_short();
    status=2;
    R(ADC+8)|=1;
    if(!wait_flag(ADC,1,1))goto done;
    R(PA+0x18)=8u<<16;
    pause_short();
    status=3;
    R(ADC+8)|=4;
    if(!wait_flag(ADC,8,8))goto done;
    *raw=R(ADC+0x40)&65535u;
#ifdef TS_FLASH
    reference();
#endif
    status=0;
done:
    R(PA+0x18)=8;
    R(RCC+0x24)|=512;
    R(RCC+0x24)&=~512u;
    R(RCC+0x34)&=~512u;
    if(status)return status;
#ifdef TS_FLASH
    if(*raw<=INITIAL)return 4;
    unsigned level=INITIAL+STEP0,step=STEP0;
    int t=1000;
    if(*raw<=level){*temperature=t;return 0;}
    for(unsigned i=0;i<sizeof steps;i++){
        unsigned x=steps[i];
        for(unsigned j=0;j<3;j++){
            step+=x%5-2;x/=5;level+=step;t--;
            if(*raw<=level){*temperature=t;return 0;}
        }
    }
    return 4;
#else
    if(*raw<=thresholds[0] || *raw>thresholds[1501])return 4;
    unsigned lo=1,hi=1502;
    while(lo<hi){
        unsigned mid=(lo+hi)/2;
        if(*raw<=thresholds[mid])hi=mid;
        else lo=mid+1;
    }
    *temperature=1001-(int32_t)lo;
    return 0;
#endif
}
