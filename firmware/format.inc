/* Included by config.c to reuse the generated keys and normalization rules. */
#include "store.h"

void ts_defaults(ts_config *out){
    memset(out,0,sizeof *out);
    for(unsigned k=0;k<TS_KEY_COUNT;k++) reset_field(out,k);
    normalize(out);
}
static const char *option_at(unsigned k,int32_t v){
    if(v<0) return NULL;
    const char *p=rules[k].options;
    while(v--){
        while(*p && *p!='|') p++;
        if(!*p) return NULL;
        p++;
    }
    return p;
}
bool ts_config_valid(const ts_config *c){
    size_t n=0;
    while(n<sizeof c->name && c->name[n]) n++;
    ts_config temp=*c;
    if(!decode(&temp,TS_NAME,c->name,n)) return false;
    for(unsigned k=1;k<TS_KEY_COUNT;k++){
        int32_t v=c->value[k];
        switch(rules[k].type){
        case CHOICE: if(!option_at(k,v)) return false; break;
        case ZONE: if(v < -720 || v>840) return false; break;
        default: if(v<rules[k].min || v>rules[k].max) return false;
        }
    }
    const int32_t *v=c->value;
    if(v[TS_ALARM_HIGH]-v[TS_ALARM_LOW]<=2*v[TS_HYSTERESIS] ||
       (v[TS_CSV_SEPARATOR]==TS_CSV_SEPARATOR_COMMA &&
        v[TS_DECIMAL_SEPARATOR]==TS_DECIMAL_SEPARATOR_COMMA)) return false;
    normalize(&temp);
    return !memcmp(c->value,temp.value,sizeof temp.value);
}
static unsigned digits(char *p,uint32_t v,unsigned width){
    unsigned n=0;
    do {p[n++]='0'+v%10; v/=10;} while(v || n<width);
    for(unsigned j=0;j<n/2;j++){
        char a=p[j];p[j]=p[n-1-j];p[n-1-j]=a;
    }
    return n;
}
size_t ts_format_config(const ts_config *c,char *dst,size_t cap){
    if(!ts_config_valid(c)) return 0;
    size_t used=0;
    for(unsigned k=0;k<TS_KEY_COUNT;k++){
        char buf[32],*p=buf;
        int32_t v=c->value[k];
        uint32_t mag=(uint32_t)(v<0?-v:v);
        switch(rules[k].type){
        case TEXT: p+=strlen(c->name);memcpy(buf,c->name,p-buf);break;
        case CHOICE:{
            const char *a=option_at(k,v);
            while(*a && *a!='|') *p++=*a++;
            break;
        }
        case ZONE:
            *p++=v<0?'-':'+';
            p+=digits(p,mag/60,2);*p++=':';p+=digits(p,mag%60,2);break;
        case TENTHS:
            if(v<0) *p++='-';
            p+=digits(p,mag/10,1);*p++='.';*p++='0'+mag%10;break;
        default: p+=digits(p,mag,1);break;
        }
        size_t key=strlen(rules[k].name),len=p-buf;
        if(used+key+len+3>cap) return 0;
        memcpy(dst+used,rules[k].name,key);used+=key;
        dst[used++]='=';
        memcpy(dst+used,buf,len);used+=len;
        dst[used++]='\r';dst[used++]='\n';
    }
    return used;
}
