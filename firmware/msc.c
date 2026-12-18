#include "msc.h"
#include <string.h>

static unsigned be16(const uint8_t *p){return ((unsigned)p[0]<<8)|p[1];}
static uint32_t be32(const uint8_t *p){return (be16(p)<<16)|be16(p+2);}
static void big(uint8_t *p,uint32_t v){
    for(unsigned i=0;i<4;i++)p[3-i]=v>>(8*i);
}
static unsigned min(unsigned a,unsigned b){return a<b?a:b;}
void ts_msc_init(ts_msc *m,ts_inbox *disk,ts_recorder *r){
    *m=(ts_msc){.media=disk,.recorder=r,.imported=NO_CHANGE};
}
void ts_msc_reset(ts_msc *m){
    if(m->media && (m->phase==DATA_OUT || m->phase==NEED_RESET))m->media->failed=true;
    m->phase=WAIT_CBW;m->prevent=false;m->cursor=m->left=0;
}
static bool halt(ts_msc *m){m->phase=NEED_RESET;return false;}
static bool fail(ts_msc *m,unsigned sense,unsigned asc){
    m->status=1;m->sense=sense;m->asc=asc;
    m->phase=m->residue?SHORT_IN:SEND_CSW;
    return true;
}
static bool command(ts_msc *m,const uint8_t *cb){
    unsigned len=cb[14];
    if(ts_read32(cb)!=0x43425355 || cb[13] || (cb[12]&127) || !len || len>16)return halt(m);
    m->tag=ts_read32(cb+4);m->residue=ts_read32(cb+8);
    m->cursor=0;m->status=0;m->left=0;
    bool in=cb[12]==128;
    const uint8_t *c=cb+15;
    uint8_t *p=m->buffer;
    memset(p,0,512);
    if(m->residue && in==(c[0]==0x2a))return halt(m);
    if(len<(c[0]>=0x20?10u:6u)) return halt(m);
    if(m->ejected && c[0]!=3 && c[0]!=0x12){
        if(!in && m->residue)return halt(m);
        return fail(m,2,0x3a);
    }
    unsigned n=0;
    switch(c[0]){
    case 0x00:case 0x35: /* TEST UNIT READY, SYNCHRONIZE CACHE */
        if(m->residue)return halt(m);
        break;
    case 0x03:
        p[0]=0x70;p[2]=m->sense;p[7]=10;p[12]=m->asc;
        n=min(c[4],18);m->sense=m->asc=0;break;
    case 0x12:
        if(c[1]&1){
            if(c[2])return fail(m,5,0x24);
            p[3]=1;n=min(c[4],5);
        }else{
            p[1]=128;p[2]=4;p[3]=2;p[4]=31;
            memcpy(p+8,"Thermo  ThermoStick     0.20",28);
            n=min(c[4],36);
        }
        break;
    case 0x1a:p[0]=3;n=min(c[4],4);break;
    case 0x5a:p[1]=6;n=min(be16(c+7),8);break;
    case 0x1e:
        if(m->residue)return halt(m);
        m->prevent=c[4]&1;break;
    case 0x1b:
        if(m->residue)return halt(m);
        if((c[4]&3)==2 && !m->ejected){
            if(m->prevent)return fail(m,5,0x53);
            m->imported=ts_eject(m->media,m->recorder,&m->clock_request,&m->detail);
            if(m->imported!=ACCEPTED && m->imported!=NO_CHANGE)return fail(m,3,0x0c);
            m->ejected=true;
        }
        break;
    case 0x23:
        p[3]=8;big(p+4,TS_SECTORS);p[8]=2;p[10]=2;n=min(be16(c+7),12);break;
    case 0x25:big(p,TS_SECTORS-1);big(p+4,512);n=8;break;
    case 0x28:case 0x2a:{
        m->lba=be32(c+2);
        unsigned blocks=be16(c+7);
        if(m->residue!=blocks*512u)return halt(m);
        if(m->lba>=TS_SECTORS || blocks>TS_SECTORS-m->lba){
            if(!in)return halt(m);
            return fail(m,5,0x21);
        }
        if(!blocks)break;
        m->left=m->residue;
        m->phase=in?DATA_IN:DATA_OUT;
        if(in && !ts_read(m->media,m->lba,p))return fail(m,3,0x11);
        return true;
    }
    default:return fail(m,5,0x20);
    }
#if defined(TS_USB_PROBE) || defined(TS_BOOT)
    if(c[0]==0x1a)p[2]=128;
    if(c[0]==0x5a)p[3]=128;
#endif
    m->left=min(n,m->residue);
    m->phase=m->left?DATA_IN:m->residue?SHORT_IN:SEND_CSW;
    return true;
}
bool ts_msc_out(ts_msc *m,const uint8_t *data,unsigned n){
    if(m->phase==WAIT_CBW)return n==31?command(m,data):halt(m);
    if(m->phase!=DATA_OUT || n!=64 || n>m->left)return halt(m);
    memcpy(m->buffer+m->cursor,data,n);
    m->cursor+=n;m->left-=n;m->residue-=n;
    if(m->cursor==512){
#ifdef TS_FLASH
        volatile uint32_t *trace=(volatile uint32_t *)0x20004f60u;
        unsigned lba=m->lba;
        trace[0]++;
        if(!lba)trace[1]=ts_read32(m->buffer+36);
#endif
        if(!ts_write(m->media,m->lba++,m->buffer)){
#ifdef TS_FLASH
            if(!trace[2])trace[2]=lba+1;
#endif
            m->status=1;m->sense=3;m->asc=0x0c;
        }
        m->cursor=0;
    }
    if(!m->left)m->phase=SEND_CSW;
    return true;
}
int ts_msc_in(ts_msc *m,uint8_t *p){
    if(m->phase==SHORT_IN){m->phase=SEND_CSW;return 0;}
    if(m->phase==SEND_CSW){
        ts_put32(p,0x53425355);ts_put32(p+4,m->tag);ts_put32(p+8,m->residue);
        p[12]=m->status;m->phase=WAIT_CBW;return 13;
    }
    if(m->phase!=DATA_IN)return -1;
    unsigned n=min(m->left,64);
    memcpy(p,m->buffer+m->cursor,n);
    m->left-=n;m->residue-=n;m->cursor+=n;
    if(!m->left)m->phase=(n==64 && m->residue)?SHORT_IN:SEND_CSW;
    else if(m->cursor==512){
        m->cursor=0;
        if(!ts_read(m->media,++m->lba,m->buffer))fail(m,3,0x11);
    }
    return (int)n;
}
