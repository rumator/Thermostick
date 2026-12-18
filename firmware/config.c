#include "config.h"
#include <string.h>

enum kind { TEXT, ZONE, CHOICE, NUMBER, TENTHS };
static const struct {
    const char *name, *options, *initial;
    enum kind type;
    int32_t min, max;
} rules[TS_KEY_COUNT] = {
#include "schema.inc"
};

const char *ts_key_name(unsigned k) {
    return k < TS_KEY_COUNT ? rules[k].name : "";
}

static int digit(char c) { return c >= '0' && c <= '9'; }
static int space(char c) { return c == ' ' || c == '\t'; }

static int decode(ts_config *c, unsigned k, const char *s, size_t n) {
    int32_t v = 0;
    if (!n) return 0;
    switch (rules[k].type) {
    case TEXT:
        if (n >= sizeof c->name) return 0;
        for (size_t j=0; j<n; ++j) {
            char a=s[j];
            if (!digit(a) && !(a>='a' && a<='z') && !(a>='A' && a<='Z')
                && a!='_' && a!='-') return 0;
            c->name[j]=a;
        }
        c->name[n]=0;
        return 1;
    case ZONE:
        if (n!=6 || (s[0]!='+' && s[0]!='-') || s[3]!=':' ||
            !digit(s[1]) || !digit(s[2]) || !digit(s[4]) || s[4]>'5' || !digit(s[5])) return 0;
        v=((s[1]-'0')*10+s[2]-'0')*60+(s[4]-'0')*10+s[5]-'0';
        if (s[0]=='-') v=-v;
        if (v < -720 || v > 840) return 0;
        break;
    case CHOICE: {
        const char *a=rules[k].options;
        for (;;) {
            const char *b=a;
            while (*b && *b!='|') ++b;
            if ((size_t)(b-a)==n && !memcmp(s,a,n)) break;
            if (!*b) return 0;
            a=b+1;
            ++v;
        }
        break;
    }
    default: {
        if (n>8) return 0; /* even after scaling the accumulator fits int32_t */
        int fixed=rules[k].type==TENTHS;
        size_t j=fixed && s[0]=='-';
        if (j==n || !digit(s[j])) return 0;
        while (j<n && digit(s[j])) v=v*10+(s[j++]-'0');
        if (fixed) {
            v*=10;
            if (j<n) {
                if (j+2!=n || s[j]!='.' || !digit(s[j+1])) return 0;
                v+=s[j+1]-'0';
                j+=2;
            }
            if (s[0]=='-') v=-v;
        }
        if (j!=n || v<rules[k].min || v>rules[k].max) return 0;
    }
    }
    c->value[k]=v;
    return 1;
}

static void reset_field(ts_config *c, unsigned k) {
    const char *s=rules[k].initial;
    decode(c,k,s,strlen(s));
}

/* Mirror effective() in the offline editor after validating every input field. */
static void normalize(ts_config *c) {
    int32_t *v=c->value;
    if (v[TS_DISPLAY]!=TS_DISPLAY_BUTTON) reset_field(c,TS_DISPLAY_TIMEOUT);
    if (v[TS_DISPLAY]==TS_DISPLAY_OFF) {
        reset_field(c,TS_DISPLAY_INTERVAL);
        reset_field(c,TS_DISPLAY_ROTATE);
    }
    if (v[TS_MODE]!=TS_MODE_LOGGER) {
        reset_field(c,TS_MEMORY_MODE);
        v[TS_ALARM]=TS_ALARM_YES;
    }
    if (v[TS_MODE]==TS_MODE_THERMOMETER) {
        v[TS_ALARM]=TS_ALARM_NO;
        v[TS_EVENT_LOG]=TS_EVENT_LOG_NO;
        v[TS_RESUME]=TS_RESUME_NO;
        reset_field(c,TS_AUTO_START);
    }
    if (v[TS_ALARM]==TS_ALARM_NO) {
        reset_field(c,TS_ALARM_LOW);
        reset_field(c,TS_ALARM_HIGH);
        reset_field(c,TS_ALARM_DELAY);
        reset_field(c,TS_HYSTERESIS);
        reset_field(c,TS_ALARM_LATCH);
    }
    if (v[TS_MODE]==TS_MODE_THERMOMETER ||
        (v[TS_MODE]==TS_MODE_MONITOR && v[TS_EVENT_LOG]==TS_EVENT_LOG_NO)) {
        reset_field(c,TS_CSV_SEPARATOR);
        reset_field(c,TS_DECIMAL_SEPARATOR);
    }
}

enum ts_status ts_parse(const uint8_t *input, size_t n, ts_config *output, ts_error *err) {
    const char *s=(const char *)input;
    *err=(ts_error){0,TS_KEY_COUNT};
    if (n>TS_CONFIG_LIMIT) return TS_SIZE;
    ts_config next={0};
    uint32_t seen=0;
    size_t i=(n>=3 && input[0]==0xef && input[1]==0xbb && input[2]==0xbf)?3:0;
    while (i<n) {
        ++err->line;
        err->key=TS_KEY_COUNT;
        size_t a=i;
        while (i<n && s[i]!='\n') {
            if (!s[i] || (s[i]=='\r' && (i+1>=n || s[i+1]!='\n'))) return TS_SYNTAX;
            ++i;
        }
        size_t b=i;
        if (i<n) ++i;
        if (b>a && s[b-1]=='\r') --b;
        while (a<b && space(s[a])) ++a;
        while (b>a && space(s[b-1])) --b;
        if (a==b || s[a]=='#') continue;
        size_t sep=a;
        while (sep<b && s[sep]!='=') ++sep;
        if (sep==b || sep==a) return TS_SYNTAX;
        size_t end=sep;
        while (end>a && space(s[end-1])) --end;
        unsigned k=0;
        for (; k<TS_KEY_COUNT; ++k)
            if (strlen(rules[k].name)==end-a && !memcmp(s+a,rules[k].name,end-a)) break;
        if (k==TS_KEY_COUNT) return TS_UNKNOWN;
        err->key=k;
        if (seen & (1u<<k)) return TS_DUPLICATE;
        seen|=1u<<k;
        ++sep;
        while (sep<b && space(s[sep])) ++sep;
        if (!decode(&next,k,s+sep,b-sep)) return TS_INVALID;
    }
    err->line=0;
    for (unsigned k=0; k<TS_KEY_COUNT; ++k) {
        err->key=k;
        if (!(seen & (1u<<k))) return TS_MISSING;
    }
    const int32_t *v=next.value;
    err->key=TS_ALARM_LOW;
    int32_t width=v[TS_ALARM_HIGH]-v[TS_ALARM_LOW];
    if (width<=0) return TS_LIMIT_ORDER;
    err->key=TS_HYSTERESIS;
    if (v[TS_HYSTERESIS]*2>=width) return TS_HYSTERESIS_RANGE;
    err->key=TS_CSV_SEPARATOR;
    if (v[TS_CSV_SEPARATOR]==TS_CSV_SEPARATOR_COMMA &&
        v[TS_DECIMAL_SEPARATOR]==TS_DECIMAL_SEPARATOR_COMMA) return TS_SEPARATOR_CONFLICT;
    normalize(&next);
    err->key=TS_KEY_COUNT;
    *output=next;
    return TS_OK;
}
#include "format.inc"
