extern unsigned supply_mv;
unsigned request;
char volume[12];
static unsigned slot_addr,serial;
unsigned plan_start,plan_end,options;
unsigned reset_flags,boot_count,uptime,shock_count;
bool emergency;
/* The last 22 battery epochs share the service page with the volume name.
   Offsets are written atomically with the service record and CRC. */
#define EPOCHS 22u
static unsigned epoch,offsets[EPOCHS];
unsigned time_base(unsigned id){
 return id && id<=epoch && epoch-id<EPOCHS?offsets[id%EPOCHS]:0;
}
static void feed(void){W(0x40003000)=0xaaaa;}
static void reboot(bool update){
 H(USB+0x58)=0;
 W(0x20004ffc)=update?0x55445054u:0;
 __asm volatile("dsb":::"memory");
 W(0xe000ed0c)=0x05fa0004;
 for(;;){}
}
static bool commit_service(const char *label,unsigned pending_clear){
 uint32_t record[32]={serial+1,0,0,0,pending_clear,0};
 memcpy(record+1,label,11);
 record[5]=epoch|(options<<16);
 memcpy(record+6,offsets,sizeof offsets);
 record[28]=plan_start;record[29]=plan_end;record[30]=ts_crc32(record,120);
 unsigned a=slot_addr==0x0800fb00?0x0800fb80:0x0800fb00;
 if(!nv_op(a,0,true))return false;
 for(unsigned i=0;i<31;i++)if(record[i]&&!nv_op(a+4*i,record[i],false))return false;
 if(!nv_op(a+124,0x53564333,false))return false;
 slot_addr=a;serial++;memcpy(volume,record+1,11);return true;
}
bool save_label(const uint8_t *s,unsigned n){
 if(!n || n>11)return false;
 char label[11];memset(label,' ',11);
 for(unsigned i=0;i<n;i++){
  unsigned c=s[i];
  if(!(c>='A'&&c<='Z')&&!(c>='0'&&c<='9')&&c!='_'&&c!='-')return false;
  label[i]=c;
 }
 if(!memcmp(label,"TSUPDATE   ",11))return false;
 return commit_service(label,0);
}
static bool mark_clear(void){return commit_service(volume,1);}
static void wipe(void){
 for(unsigned a=NV_LOG;a<0x08030000;a+=128){
  if(a>=NV_END && a<0x08017600)continue;
  feed();
  for(unsigned i=0;i<128;i+=4)if(W(a+i)){
   if(!nv_op(a,0,true))fault();
   break;
  }
 }
 memset(offsets,0,sizeof offsets);
 if(!commit_service(volume,0))fault();
}
static void load_label(void){
 memcpy(volume,"THERMOSTICK",11);
 for(unsigned a=0x0800fb00;a<NV_START;a+=128){
  bool v3=W(a+124)==0x53564333 && ts_crc32((void*)a,120)==W(a+120);
  bool extended=v3 || (W(a+116)==0x53564332 && ts_crc32((void*)a,112)==W(a+112));
  if(!extended && (W(a+24)!=0x53564331 || ts_crc32((void*)a,20)!=W(a+20)))continue;
  if(!slot_addr || (int32_t)(W(a)-serial)>0){
   epoch=extended?(W(a+20)&65535):0;
   options=v3?W(a+20)>>16:0;
   plan_start=v3?W(a+112):0;plan_end=v3?W(a+116):0;
   if(extended)memcpy(offsets,(void*)(a+24),sizeof offsets);
   else memset(offsets,0,sizeof offsets);
   serial=W(a);slot_addr=a;memcpy(volume,(void*)(a+4),11);
  }
 }
 if(slot_addr && W(slot_addr+16)==1)wipe();
}
