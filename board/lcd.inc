static void pins(uint32_t port,unsigned mask){
 for(unsigned i=0;i<16;i++)if(mask&(1u<<i)){
  uint32_t a=port+32+4*(i/8),k=4*(i%8);
  W(a)=(W(a)&~(15u<<k))|(1u<<k);
  W(port+12)&=~(3u<<(2*i));
  W(port)=(W(port)&~(3u<<(2*i)))|(2u<<(2*i));
 }
}
#define LCD 0x40002400u
static void lcd_start(void){
 W(RCC+0x2c)|=0x83;(void)W(RCC+0x2c);
 W(0x50001c00)&=~3u;W(0x50001c0c)&=~3u;
 W(RCC+0x38)|=0x10000200;(void)W(RCC+0x38);
 W(0x40007000)|=256;(void)W(0x40007000);
 W(LCD)=0;pins(0x50000000,0x706);pins(0x50000400,0xfe03);
 for(unsigned i=0;i<16;i++)W(LCD+20+i*4)=0;
 W(LCD+8)=4;W(LCD+4)=0xc1cc10;W(LCD)=0x4c;W(LCD)=0x4d;
 for(unsigned i=0;i<200000;i++)if((W(LCD+8)&0x31)==0x31){lcd_ok=true;break;}
}
