#include "msc.h"
#include <string.h>
#define CHECK(x) do{if(!(x))return __LINE__;}while(0)
static ts_inbox b;
static ts_disk d;
static ts_recorder r;
static uint8_t sector[512];
static bool write_word(void *p,uint32_t offset,uint32_t value){
    ts_put32((uint8_t*)p+offset,value);return true;
}
static void put16(uint8_t *p,unsigned v){p[0]=v;p[1]=v>>8;}
static unsigned cluster(unsigned k){return k%2?70+k:40+k;}
static ts_msc bot;
static uint8_t cb[31],reply[64];
static bool command(unsigned op,bool in,unsigned size,unsigned lba){
    memset(cb,0,sizeof cb);ts_put32(cb,0x43425355);ts_put32(cb+4,0x1234);
    ts_put32(cb+8,size);cb[12]=in?128:0;cb[14]=10;cb[15]=op;
    if(op==0x28 || op==0x2a){
        cb[20]=lba;cb[19]=lba>>8;cb[23]=size/512;
    }else if(op==0x1b) cb[19]=2;
    else cb[19]=size;
    return ts_msc_out(&bot,cb,31);
}
static bool status(unsigned code){
    return ts_msc_in(&bot,reply)==13 && ts_read32(reply)==0x53425355 &&
           ts_read32(reply+4)==0x1234 && !ts_read32(reply+8) && reply[12]==code;
}
static bool send(unsigned addr,const uint8_t *src){
    if(!command(0x2a,false,512,addr))return false;
    for(unsigned i=0;i<512;i+=64)
        if(!ts_msc_out(&bot,src+i,64))return false;
    return status(0);
}
static bool receive(unsigned addr,uint8_t *dst){
    if(!command(0x28,true,512,addr))return false;
    for(unsigned i=0;i<512;i+=64)
        if(ts_msc_in(&bot,dst+i)!=64)return false;
    return status(0);
}
int inbox_main(unsigned length,unsigned test){
    uint8_t *ee=(uint8_t*)0x08080000;
    uint8_t *flash=(uint8_t*)0x08020000;
    const uint8_t *data=(const uint8_t*)0x08010000;
    ts_memory e={ee,ee,6144,write_word,NULL},f={flash,flash,1024,write_word,NULL};
    CHECK(ts_boot(&r,e,f));
    CHECK(ts_mount(&d,&r,data,length));
    CHECK(ts_inbox_begin(&b,&d));
    CHECK(ts_read(&b,0,sector));
    sector[37]=1;
    CHECK(ts_write(&b,0,sector) && ts_read(&b,0,sector) && sector[37]==1);
    sector[37]=0;
    CHECK(ts_write(&b,0,sector) && ts_read(&b,0,sector) && sector[37]==0);
    sector[37]=4;
    CHECK(!ts_write(&b,0,sector) && b.failed);
    CHECK(ts_inbox_begin(&b,&d) && ts_read(&b,0,sector));
    sector[11]^=1;
    CHECK(!ts_write(&b,0,sector) && b.failed);
    CHECK(ts_inbox_begin(&b,&d));
    ts_msc_init(&bot,&b,&r);
    CHECK(command(0x12,true,36,0) && ts_msc_in(&bot,reply)==36 && !memcmp(reply+16,"ThermoStick",11) && status(0));
    CHECK(command(0x25,true,8,0) && ts_msc_in(&bot,reply)==8 && reply[6]==2 && status(0));
    CHECK(receive(0,sector) && sector[510]==85 && sector[511]==170);
    CHECK(command(0x28,true,1024,35));
    for(unsigned j=0;j<16;j++)CHECK(ts_msc_in(&bot,reply)==64);
    CHECK(status(0));
    if(test==5){
        CHECK(command(0x2a,false,512,70) && ts_msc_out(&bot,data,64));
        ts_msc_reset(&bot);
        CHECK(command(0x1b,false,0,0)&&status(1)&&!r.generation);
        CHECK(!ts_msc_out(&bot,cb,30)&&bot.phase==NEED_RESET);
        return 0;
    }
    unsigned n=(length+511)/512;
    for(unsigned i=n;i;i--){
        if(test==1 && i==2)continue;
        CHECK(send(35+cluster(i-1),data+(i-1)*512));
    }
    memset(sector,0,512);
    memcpy(sector,"UTC=2024-02-29T12:34:56Z\r\n",26);
    if(test==2)sector[6]='Q';
    CHECK(send(35+110,sector));
    CHECK(receive(1,sector));
    for(unsigned i=0;i<n;i++)
        put16(sector+2*cluster(i),i+1==n?0xffff:cluster(i+1));
    put16(sector+220,0xffff);
    if(test==3)put16(sector+2*cluster(0),cluster(0));
    CHECK(send(1,sector));
    CHECK(receive(18,sector) && sector[220]==255);
    CHECK(receive(35,sector));
    put16(sector+64+26,cluster(0));
    ts_put32(sector+64+28,length);
    memcpy(sector+160,"TIME    TXT",11);
    sector[171]=0x20;
    put16(sector+186,110);
    ts_put32(sector+188,26);
    CHECK(send(35,sector));
    uint32_t clock=0;ts_error err;
    CHECK(command(0x35,false,0,0) && status(0) && !r.generation);
    CHECK(command(0x1b,false,0,0) && status(test==0?0:1));
    enum ts_import res=bot.imported;
    clock=bot.clock_request;
    if(test==0){
        CHECK(res==ACCEPTED && clock==1709210096u);
        CHECK(ts_boot(&r,e,f));
        CHECK(r.config.value[TS_INTERVAL]==301 && r.config.value[TS_OFFSET]==-13);
        CHECK(ts_eject(&b,&r,&clock,&err)==BAD_MEDIA);
    }else{
        CHECK(res==(test==2?BAD_TIME:test==4?BAD_CONFIG:BAD_MEDIA));
        CHECK(!clock && !r.generation && r.config.value[TS_INTERVAL]==60);
        for(unsigned j=0;j<6144;j++) CHECK(!ee[j]);
    }
    return 0;
}
