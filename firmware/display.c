#include "display.h"

/* A through G, clockwise from the top. Digit 0 is rightmost. */
static const uint8_t masks[]={63,6,91,79,102,109,125,7,127,111};
static void add(ts_frame *f,unsigned pos,unsigned mask){
    static const uint8_t low[]={13,11,6,1},high[]={14,12,10,5};
    static const uint8_t common[]={0,0,2,3,2,1,1};
    for(unsigned i=0;i<7;i++)
        if(mask&(1u<<i))f->com[common[i]]|=1u<<((0x46u&(1u<<i))?high[pos]:low[pos]);
}
void ts_digits(ts_frame *f,unsigned n){
    *f=(ts_frame){{0}};
    for(unsigned i=0;i<4;i++){add(f,i,masks[n%10]);n/=10;}
}
bool ts_temperature(ts_frame *f,int16_t tenths,bool fahrenheit,bool run,enum ts_indicator indicator){
    int v=tenths;
    if(fahrenheit)v=(v*9+(v<0?-2:2))/5+320;
    *f=(ts_frame){{0}};
    if(v < -999 || v>9999)return false;
    unsigned n=v<0?-v:v;
    unsigned pos=0;
    do{
        add(f,pos++,masks[n%10]);
        n/=10;
    }while(n || pos<2);
    if(v<0)add(f,pos,64);
    f->com[3]|=1u<<12;
    f->com[fahrenheit?3:2]|=1u<<15;
    if(run)f->com[0]|=1;
    /* The diagonal is shared. Only one of COM1 and COM2 may join it. */
    if(indicator){f->com[3]|=1;f->com[indicator]|=1;}
    return true;
}

void ts_label(ts_frame *f,unsigned id){
    /* 1 test, 2 Lo, 3 Hi, 4 AvG, 5 bAt, 6 PAUS, 7 FULL, 8 UPd, 9 rtc */
    static const uint8_t glyphs[][4]={
      {0},{127,127,127,127},{0,56,92,0},{0,118,6,0},{119,28,61,0},
      {124,119,120,0},{115,119,62,109},{113,62,56,56},{62,115,94,0},{80,120,88,0},
      /* PROFILE follows TS_MODE order: LoG, tHr, ALr, bLAC. */
      {56,92,61,0},{120,118,80,0},{119,56,80,0},{124,56,119,57}};
    *f=(ts_frame){{0}};
    if(id>=10)f->com[1]=1u<<15;
    if(id==1){for(unsigned i=0;i<4;i++)f->com[i]=0xffff;return;}
    for(unsigned i=0;i<4;i++)add(f,3-i,glyphs[id][i]);
}

/* bLdA, bLdb, UPd, donE, Err, U000..U100. Lowercase b differs from 8. */
void ts_update_frame(ts_frame *f,unsigned state,unsigned percent){
    static const uint8_t words[][4]={
        {124,56,94,119},{124,56,94,124},{62,115,94,0},
        {94,92,84,121},{121,80,80,0}};
    *f=(ts_frame){{0}};
    if(state>=5){
        add(f,3,62);
        for(unsigned i=0;i<3;i++){add(f,i,masks[percent%10]);percent/=10;}
    }else{
        for(unsigned i=0;i<4;i++)add(f,3-i,words[state][i]);
        if(state==3 || state==4){f->com[3]|=1;f->com[state==3?TS_CHECK:TS_CROSS]|=1;}
    }
}
