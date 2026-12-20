#include "disk.h"
#include <string.h>
/* 1 boot + 2 x 17 FAT + 2 root + 4096 one-sector clusters. */
enum { DATA=ROOT_LBA+2, HTML=2,
#ifdef TS_FLASH
       CONFIG=130,
#else
       CONFIG=146, /* 144 sectors for the uncompressed reference UI */
#endif
       STATUS=CONFIG+2, CSV=STATUS+1, LINE=20 };
static void put16(uint8_t *p,uint16_t n){p[0]=n;p[1]=n>>8;}
static char *text(char *p,const char *s){while(*s)*p++=*s++;return p;}
static char *number(char *p,uint32_t v,unsigned n){
    for(unsigned j=n;j;j--){p[j-1]='0'+v%10;v/=10;}
    return p+n;
}
static char *report(char *p,const char *s,uint32_t n){
    p=text(p,s);p=number(p,n,10);return text(p,"\r\n");
}
static unsigned sectors(uint32_t n){return (n+511)/512;}
#ifdef TS_FLASH
#define ROW_BYTES 40u
static unsigned bcd(unsigned n){return (n/10)*16+n%10;}
/* Hardware RTC and CSV share the same 2000..2099 BCD conversion. */
void ts_datetime(unsigned utc,unsigned *dr,unsigned *tr){
 unsigned days=utc/86400u,weekday=(days+3)%7+1;
 days-=10957;
 unsigned year=0,month=0;
 while(days>=365+(year%4==0?1u:0u)){days-=365+(year%4==0);year++;}
 const unsigned lengths[]={31,28+(year%4==0),31,30,31,30,31,31,30,31,30,31};
 while(days>=lengths[month]){days-=lengths[month];month++;}
 *tr=bcd(utc/3600%24)<<16|bcd(utc/60%60)<<8|bcd(utc%60);
 *dr=bcd(year)<<16|weekday<<13|bcd(month+1)<<8|bcd(days+1);
}
static void calendar_column(char *p,char sep,unsigned utc,bool header){
 *p++=sep;
 if(header){memcpy(p,"utc_time_yyyy_mm_dd",19);return;}
 if(utc<946684800u || utc>=4102444800u){memset(p,' ',19);return;}
 unsigned dr,tr;
 ts_datetime(utc,&dr,&tr);
 memcpy(p,"2000-00-00 00:00:00",19);
 for(unsigned i=0;i<6;i++){
  unsigned x=(i<3?dr:tr)>>(8*(2-i%3));
  if(i==1)x&=31;
  p[2+3*i]='0'+((x>>4)&15);p[3+3*i]='0'+(x&15);
 }
}
static char *temp(char *p,int t,char dot){
    unsigned mag=t<0?-t:t;
    *p++=t<0?'-':'+';
    p=number(p,mag/10,3);*p++=dot;*p++='0'+mag%10;return p;
}
#define EVLINE 48u
extern unsigned supply_mv,sensor_status;
extern unsigned time_base(unsigned);
/* Keep fixed-width rows and the original UTC encoding. R = epoch+elapsed,
   E = estimated Unix seconds. Tags prevent accidental date conversion. */
static unsigned stamp(const ts_disk *d,char *p,unsigned id,unsigned value){
 if(!id){number(p,value,10);return value;}
 unsigned base=id==d->relative?0:time_base(id);
 unsigned resolved=base?base+value:0;
 p[0]=base?'E':'R';
 if(base)value+=base;
 else{
  for(int j=3;j>=1;j--){p[j]="0123456789ABCDEF"[id&15];id>>=4;}
  value--;
 }
 unsigned radix=base?16:36;
 for(unsigned j=9;j>(base?0u:3u);j--){
  p[j]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"[value%radix];value/=radix;
 }
 return resolved;
}
extern char volume[12];
static unsigned le16(const uint8_t *p){return p[0]+256u*p[1];}
static void web_read(const ts_disk *d,unsigned off,uint8_t *p){
 const uint8_t *a=d->html;
 unsigned pre=le16(a),n=le16(a+2),enc=4*((n+2)/3);
 a+=4;
 for(unsigned j=0;j<512 && off<d->html_size;j++,off++){
  if(off<pre)p[j]=a[off];
  else if(off>=pre+enc)p[j]=a[off-enc+n];
  else{
   unsigned x=off-pre,k=x/4*3,pos=x%4;
   unsigned v=a[pre+k]<<16;
   if(k+1<n)v|=a[pre+k+1]<<8;
   if(k+2<n)v|=a[pre+k+2];
   p[j]=k+pos>n?'=':"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"[(v>>(18-6*pos))&63];
  }
 }
}
static unsigned run_blocks(const ts_disk *d){return 1+d->source->log.pages/64;}
static void run_sector(const ts_log *l,unsigned b,uint8_t *p){
 if(!b)p[0]='~';
 for(unsigned k=0;k<64;k++){
  unsigned i=b*64+k;
  if(i>=l->pages)break;
  const uint8_t *h=ts_at(&l->mem,((l->first+i)%(l->mem.size/128))*128);
  if(ts_read32(h+20)==0x32554e52u)number((char*)p+8*k+1,l->starts[i]+(i>=l->split?65536:0),6);
 }
}
static unsigned web_blocks(const ts_disk *d){
 return sectors(d->html_size)+sectors(d->config_size)+sectors(d->csv_size)+sectors((1+d->source->notice_count)*EVLINE)+2+run_blocks(d);
}
extern unsigned device_tag;
extern unsigned plan_start,plan_end,options,reset_flags,boot_count,uptime,shock_count,programmed,erased;
static void diag_sector(const ts_disk *d,uint8_t *buf){
 char *p=(char*)buf;
 for(unsigned j=0;j<14;j++){p=number(p,d->diag[j],10);*p++=' ';}
}
static void event_sector(const ts_disk *d,unsigned off,uint8_t *p){
    const ts_recorder *r=d->source;
    char sep=d->sep,dot=d->dot;
    for(unsigned n=0;n<512 && off<(1+r->notice_count)*EVLINE;){
        char row[EVLINE];
        unsigned i=off/EVLINE,skip=off%EVLINE;
        unsigned utc=0;
        if(!i)memcpy(row,"unix_utc_s;event___;temp_C",26);
        else{
            const ts_notice *e=r->notices+i-1;
            utc=stamp(d,row,e->type>>4,e->utc);
            memcpy(row+11,(e->type&15)==BELOW?"LOW     ":(e->type&15)==ABOVE?"HIGH    ":"RECOVERY",8);
            temp(row+20,e->t,dot);
        }
        calendar_column(row+26,sep,utc,!i);
        row[46]='\r';row[47]='\n';
        row[10]=row[19]=sep;
        unsigned len=EVLINE-skip;if(len>512-n)len=512-n;
        memcpy(p+n,row+skip,len);n+=len;off+=len;
    }
}
#else
#define ROW_BYTES LINE
#endif
bool ts_mount(ts_disk *d,const ts_recorder *r,const uint8_t *html,uint32_t size){
    if(!size || size>(CONFIG-HTML)*512u || !html || !r->ready || r->running || r->log.samples>124362)return false;
    d->source=r;d->html=html;d->html_size=size;
    d->config_size=ts_format_config(&r->config,d->config,sizeof d->config);
    if(!d->config_size)return false;
    d->csv_size=(1+r->log.samples)*ROW_BYTES;
    if(CSV+sectors(d->csv_size)>TS_CLUSTERS+2)return false;
#ifdef TS_FLASH
    unsigned info[]={reset_flags,boot_count,uptime,programmed,erased,shock_count,r->log.pages,r->log.sequence,options,plan_start,plan_end,*(volatile unsigned*)0x40002858,r->generation,device_tag};
    d->relative=r->log.writing;
    memcpy(d->diag,info,sizeof info);
    int sep=r->config.value[TS_CSV_SEPARATOR];
    d->sep=sep==TS_CSV_SEPARATOR_TAB?'\t':sep==TS_CSV_SEPARATOR_COMMA?',':';';
    d->dot=r->config.value[TS_DECIMAL_SEPARATOR]==TS_DECIMAL_SEPARATOR_COMMA?',':'.';
    unsigned gz=le16(html+2);
    d->html_size=size-4-gz+4*((gz+2)/3);
    if(CSV+sectors(d->csv_size)>9900)return false;
    static const char *names[]={"LOGGER","THERMOMETER","MONITOR","BLACKBOX"};
    char *p=text(d->status,"ThermoStick 2.5.0-rc5\r\n");
    p=text(p,r->config.name);p=text(p,"\r\n");
    p=report(p,"VDD mV = ",supply_mv);
    p=text(p,names[r->config.value[TS_MODE]]);
    p=text(p,r->finished?" FROZEN\r\n":!r->running_snapshot?" STOP\r\n":(r->config.value[TS_MODE]==TS_MODE_THERMOMETER || r->config.value[TS_MODE]==TS_MODE_MONITOR)?" LIVE\r\n":" RUN\r\n");
    if(r->clock_result==3)p=text(p,"ThermoStick: time rejected\r\n");
    if(r->clock_result==4)p=text(p,"RTC write failed\r\n");
    p=text(p,r->time?"UTC OK\r\n":r->log.writing?"REL / Cas od startu - ThermoStick\r\n":"Set time / Nastav cas: ThermoStick\r\n");
    p=text(p,"CSV R=relative E=estimate\r\n");
    p=report(p,"Samples / Vzorky = ",r->log.samples);
    p=text(p,"Last / Posledni = ");stamp(d,p,r->log.session,r->log.last_time);p+=10;p=text(p,"\r\n");
    p=report(p,"Config / Profil = ",r->generation);
    p=text(p,"Alarm = ");
    p=text(p,!r->config.value[TS_ALARM]?"OFF":r->active==LOW?"LOW":r->active==HIGH?"HIGH":
            r->latched?"LATCHED":r->pending?"PENDING":"OK");
    p=text(p,"\r\n");
    p=report(p,"Alarms = ",r->alarms);
    p=report(p,"Events / Udalosti = ",r->notice_count);
    p=report(p,"Post = ",r->post);
    p=text(p,"DATA.CSV MIN/MAX C = ");
    if(r->log.samples){p=temp(p,r->minimum,'.');p=text(p," / ");p=temp(p,r->maximum,'.');}
    else p=text(p,"--");
    p=text(p,"\r\nSession MIN/MAX C = ");
    if(r->total){p=temp(p,r->run_min,'.');p=text(p," / ");p=temp(p,r->run_max,'.');}
    else p=text(p,"--");
    p=text(p,"\r\n");
    p=text(p,"Boot A/B ");
    for(unsigned j=0;j<2;j++){
        unsigned ver=*(volatile uint32_t*)(0x20004fecu+j*4);
        p=number(p,ver>>8,1);*p++='.';p=number(p,ver&255,1);*p++=j?'\r':'/';
    }
    *p++='\n';
    if(sensor_status)p=text(p,"SENSOR ERROR\r\n");
    if(*(volatile uint32_t*)0x20004f70u)p=text(p,"STORAGE ERROR\r\n");
#else
    char *p=text(d->status,"ThermoStick 0.2 | Offline snapshot / Snimek\r\n");

    p=text(p,r->config.name);p=text(p,"\r\n");
    p=report(p,"Samples / Vzorky = ",r->log.samples);
    p=report(p,"Last UTC (Unix) / Posledni UTC = ",r->log.last_time);
    p=report(p,"Alarms / Alarmy = ",r->alarms);
    p=report(p,"Config generation / Verze nastaveni = ",r->generation);
#endif
    d->status_size=p-d->status;
#ifdef TS_FLASH
    if(d->status_size>480)return false;
#endif
    return true;
}
static void file(uint8_t *p,const char *name,uint16_t start,uint32_t n){
    memcpy(p,name,11);p[11]=0x21;put16(p+24,0x21);put16(p+26,start);ts_put32(p+28,n);
}
static uint16_t chain(const ts_disk *d,unsigned i){
    if(i<2)return i?0xffff:0xfff8;
    unsigned first,bytes;
#ifdef TS_FLASH
    if(i>=10000){first=10000;bytes=512*web_blocks(d);}
    else if(i<CONFIG)return 0;
#else
    if(i<CONFIG){first=HTML;bytes=d->html_size;}
#endif
    else if(i<STATUS){first=CONFIG;bytes=d->config_size;}
    else if(i<CSV){first=STATUS;bytes=d->status_size;}
#ifdef TS_FLASH
    else if(i>=9900){first=9900;bytes=(1+d->source->notice_count)*EVLINE;}
#endif
    else {first=CSV;bytes=d->csv_size;}
    unsigned end=first+sectors(bytes);
    return i>=end?0:i+1==end?0xffff:i+1;
}
static void copy(uint8_t *p,const void *base,unsigned size,unsigned off){
    if(off<size)memcpy(p,(const uint8_t *)base+off,size-off<512?size-off:512);
}
static bool csv_sector(const ts_disk *d,unsigned offset,uint8_t *buf){
    const ts_recorder *r=d->source;
#ifdef TS_FLASH
    ts_read_cache cache={0};
    char delim=d->sep,dot=d->dot;
#else
    int sep=r->config.value[TS_CSV_SEPARATOR];
    char delim=sep==TS_CSV_SEPARATOR_TAB?'\t':sep==TS_CSV_SEPARATOR_COMMA?',':';';
    char dot=r->config.value[TS_DECIMAL_SEPARATOR]==TS_DECIMAL_SEPARATOR_COMMA?',':'.';
#endif
    for(unsigned at=0;at<512 && offset+at<d->csv_size;){
        char row[ROW_BYTES];
#ifdef TS_FLASH
        unsigned utc=0;
#endif
        unsigned index=(offset+at)/ROW_BYTES,skip=(offset+at)%ROW_BYTES;
        if(!index){
            memcpy(row,"unix_utc_s;temp__C\r\n",LINE);row[10]=delim;
        }else{
            ts_sample sample;
#ifdef TS_FLASH
            if(!ts_cached_sample(&r->log,index-1,&sample,&cache))return false;
            utc=stamp(d,row,sample.session,sample.time);
#else
            if(!ts_sample_at(&r->log,index-1,&sample))return false;
            number(row,sample.time,10);
#endif
            row[10]=delim;
            int value=sample.tenths;
            row[11]=value<0?'-':'+';
            unsigned mag=value<0?-value:value;
            number(row+12,mag/10,4);row[16]=dot;row[17]='0'+mag%10;
            row[18]='\r';row[19]='\n';
        }
#ifdef TS_FLASH
        calendar_column(row+18,delim,utc,!index);
        row[38]='\r';row[39]='\n';
#endif
        unsigned n=ROW_BYTES-skip;
        if(n>512-at)n=512-at;
        memcpy(buf+at,row+skip,n);at+=n;
    }
    return true;
}
bool ts_sector(const ts_disk *d,unsigned sector,uint8_t *p){
    if(sector>=TS_SECTORS || d->source->running)return false;
    memset(p,0,512);
    if(!sector){
        p[0]=0xeb;p[1]=0x3c;p[2]=0x90;memcpy(p+3,"TSTICK  ",8);
        put16(p+11,512);p[13]=1;put16(p+14,1);p[16]=2;
        put16(p+17,32);put16(p+19,TS_SECTORS);p[21]=0xf8;put16(p+22,FAT_N);
        put16(p+24,32);put16(p+26,64);p[36]=128;p[38]=0x29;
        ts_put32(p+39,0x54530002);memcpy(p+43,"THERMOSTICKFAT16   ",19);
#ifdef TS_FLASH
        memcpy(p+43,volume,11);
#endif
        p[510]=85;p[511]=170;
    }else if(sector<ROOT_LBA){
        unsigned i=((sector-1)%FAT_N)*256;
        for(unsigned j=0;j<256;j++)put16(p+2*j,chain(d,i+j));
    }else if(sector==ROOT_LBA){
        memcpy(p,"THERMOSTICK",11);p[11]=8;
#ifdef TS_FLASH
        memcpy(p,volume,11);
        file(p+32,"START   HTM",10000,512*web_blocks(d));
#else
        file(p+32,"START   HTM",HTML,d->html_size);
#endif
        file(p+64,"PROFILE CFG",CONFIG,d->config_size);
        file(p+96,"STATUS  TXT",STATUS,d->status_size);
        file(p+128,"DATA    CSV",CSV,d->csv_size);
#ifdef TS_FLASH
        file(p+160,"EVENTS  CSV",9900,(1+d->source->notice_count)*EVLINE);
#endif
    }else if(sector>=DATA){
        unsigned i=sector-DATA+2;
#ifdef TS_FLASH
        if(i>=10000){
            unsigned block=i-10000,h=sectors(d->html_size),c=h+sectors(d->config_size),v=c+sectors(d->csv_size);
            if(block>=web_blocks(d))return true;
            memset(p,' ',512);
            if(block<h)web_read(d,block*512,p);
            else if(block<c)copy(p,d->config,d->config_size,(block-h)*512);
            else if(block<v)return csv_sector(d,(block-c)*512,p);
            else if(block+2==web_blocks(d)){p[0]='~';diag_sector(d,p+1);}
            else if(block+2<web_blocks(d) && block+2+run_blocks(d)>=web_blocks(d))
                run_sector(&d->source->log,block+2+run_blocks(d)-web_blocks(d),p);
            else if(block+2<web_blocks(d))event_sector(d,(block-v)*512,p);
            else {
                static const char end[]="\x60;openUI()</script>";
                memcpy(p,"~",1);memcpy(p+1,d->status,d->status_size);
                memcpy(p+1+d->status_size,end,sizeof end-1);
            }
        }
        else if(i<CONFIG)return true;
#else
        if(i<CONFIG)copy(p,d->html,d->html_size,(i-HTML)*512);
#endif
        else if(i<STATUS)copy(p,d->config,d->config_size,(i-CONFIG)*512);
        else if(i<CSV)copy(p,d->status,d->status_size,0);
#ifdef TS_FLASH
        else if(i>=9900)event_sector(d,(i-9900)*512,p);
#endif
        else return csv_sector(d,(i-CSV)*512,p);
    }
    return true;
}
