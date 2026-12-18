"""Build the freestanding parser and run Thumb code against the USB editor."""
import json,shutil,struct,subprocess,tempfile,sys
from pathlib import Path
from unicorn import Uc,UC_ARCH_ARM,UC_MODE_THUMB,UC_MODE_MCLASS
from unicorn.arm_const import UC_ARM_REG_R0,UC_ARM_REG_SP,UC_ARM_REG_LR,UC_ARM_REG_PC

root=Path(__file__).resolve().parents[1]
gcc=shutil.which("arm-none-eabi-gcc")
if not gcc:
    gcc=str(next(Path("C:/ST").glob("STM32CubeIDE*/STM32CubeIDE/plugins/*gnu-tools*/tools/bin/arm-none-eabi-gcc.exe")))
def tool(name):
    return str(Path(gcc).with_name("arm-none-eabi-"+name+Path(gcc).suffix))
def run(*args):
    return subprocess.check_output(args,cwd=root).decode()

js=(root/"src/schema.js").read_text(encoding="utf8")
js+="""
let cases=[];
function add(change){
 values={...defaults(),...change};
 if(errors(values).length)throw Error(errors(values));
 let v=effective(values);
 let expected=fields.map(([k,d,c,b,a])=>{
  let x=v[k];
  if(a==='text')return 0;
  if(a==='zone')return (x[0]==='-'?-1:1)*(Number(x.slice(1,3))*60+Number(x.slice(4)));
  if(a===true)return Number(x==='YES');
  if(choices(a))return a.indexOf(x);
  return Math.round(Number(x)*(a[2]?10:1));
 });
 cases.push([config(),expected,v.NAME]);
}
for(lang of [0,1]){
 add({});
 for(let MODE of choices(fields[3][4]))for(let DISPLAY of ['BUTTON','OFF','ALWAYS'])
  for(let ALARM of ['YES','NO'])add({MODE,DISPLAY,ALARM,NAME:'Test-01',OFFSET:'-1.7',UTC_OFFSET:'-03:30',DISPLAY_TIMEOUT:'33',UNIT:'F',ALARM_LOW:'-25.3',ALARM_HIGH:'-10.0',MEMORY_MODE:'STOP',EVENT_LOG:'NO',DISPLAY_ROTATE:'YES',AUTO_START:'YES'});
 add({NAME:'A'.repeat(24),INTERVAL:'86400',OFFSET:'10.0',ALARM_LOW:'-50',ALARM_HIGH:'100',HYSTERESIS:'20',ALARM_DELAY:'86400',UTC_OFFSET:'+14:00',CSV_SEPARATOR:'COMMA',DECIMAL_SEPARATOR:'DOT',POWER_MODE:'ECO'});
 add({OFFSET:'-10',INTERVAL:'1',UTC_OFFSET:'-12:00',CSV_SEPARATOR:'TAB',POWER_MODE:'PERFORMANCE',USB_LOGGING:'NO'});
}
console.log(JSON.stringify(cases));
"""
cases=json.loads(subprocess.check_output(['node','-'],input=js.encode()))
assert cases[0][0].encode()==(root/'USB/PROFILE.CFG').read_bytes()
with tempfile.TemporaryDirectory() as tmp:
    elf=Path(tmp)/'test.elf'
    raw=Path(tmp)/'test.bin'
    run(gcc,'-mcpu=cortex-m0plus','-mthumb','-std=c11','-Os','-Wall','-Wextra','-Werror','-fstack-usage',
        '-ffunction-sections','-fdata-sections','-nostartfiles','--specs=nano.specs','--specs=nosys.specs',
        '-Wl,-Ttext=0x08000000,-e,ts_parse,--gc-sections','firmware/config.c','-o',elf)
    print(run(tool('size'),elf))
    for f in Path(tmp).glob('*.su'):print(f.read_text())
    entry=next(int(l.split()[0],16) for l in run(tool('nm'),elf).splitlines() if l.endswith(' ts_parse'))
    run(tool('objcopy'),'-O','binary','-j','.text','-j','.rodata',elf,raw)
    binary=raw.read_bytes()
u=Uc(UC_ARCH_ARM,UC_MODE_MCLASS|UC_MODE_THUMB)
base=0x08000000
u.mem_map(base,65536)
u.mem_write(base,binary)
ram=0x20000000
u.mem_map(ram,0x5000)
out=ram+0x2100
err=out+256
stop=base+65534
count=0
def check(data,status=0,line=None,key=None):
    global count
    old=bytes(u.mem_read(out,124))
    u.mem_write(ram,data)
    for i,x in enumerate((ram,len(data),out,err)):u.reg_write(UC_ARM_REG_R0+i,x)
    u.reg_write(UC_ARM_REG_SP,ram+0x5000)
    u.reg_write(UC_ARM_REG_LR,stop+1)
    u.emu_start(entry+1,stop,count=2000000)
    assert u.reg_read(UC_ARM_REG_PC)==stop
    result=u.reg_read(UC_ARM_REG_R0)
    info=struct.unpack('<HH',u.mem_read(err,4))
    assert result==status,(count,result,status,info)
    if line is not None:assert info[0]==line,info
    if key is not None:assert info[1]==key,info
    now=bytes(u.mem_read(out,124))
    if status:assert old==now
    count+=1
    return now
for txt,nums,name in cases:
    got=check(txt.encode(),line=0,key=24)
    assert list(struct.unpack('<24i',got[:96]))==nums
    assert got[96:].split(b'\0')[0].decode()==name
data=cases[0][0].encode()
assert b'MODE=THERMOMETER' in data
data=data.replace(b'MODE=THERMOMETER',b'MODE=LOGGER').replace(b'ALARM=NO',b'ALARM=YES')
check(b'\xef\xbb\xbf'+data.replace(b'\r\n',b'\n').rstrip())
check(data+b'#' + b' '*(8191-len(data)))
check(b' '*8193,1)
check(b'',6,0,0)
check(data+b'NAME=X',4,data.count(b'\n')+1,0)
check(data+b'BAD=1',3)
check(data+b'BAD',2)
check(data+b'#\0',2)
check(data.replace(b'UNIT=C',b''),6,0,1)
for old,new,status in [
 (b'INTERVAL=60',b'INTERVAL=0',5),(b'OFFSET=0',b'OFFSET=0.11',5),
 (b'OFFSET=0',b'OFFSET=0,1',5),(b'OFFSET=0',b'OFFSET=99999999',5),
 (b'ALARM_LOW=2',b'ALARM_LOW=8',7),(b'HYSTERESIS=0.5',b'HYSTERESIS=3',8),
 (b'SEMICOLON\r\n',b'COMMA\r\n',9),(b'+01:00\r\n',b'+14:01\r\n',5),
 (b'NAME=ThermoStick_01',b'NAME='+b'Z'*25,5),(b'MODE=LOGGER',b'MODE=unknown',5)]:
    assert old in data
    check(data.replace(old,new),status)
for line in data.splitlines():
    if not line or line.startswith(b'#'):continue
    check(data.replace(line+b'\r\n',b''),6)
    check(data+line,4)
    check(data+line.split(b'=')[0]+b'=\x00',2)
print('PASS',count,'ARM cases including',len(cases),'CZ/EN editor exports')
