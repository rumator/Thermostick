"""ADC transition thresholds, in tenths of a degree Celsius."""
from pathlib import Path
import math
def model(raw):
    r=20000*raw/(65520-raw)
    l=math.log(r)
    return math.floor(10/(0.001150682+0.0002312696*l+9.30711e-8*l**3)+0.5)-2732
levels=[model(x) for x in range(1,65520)]
assert all(a>=b for a,b in zip(levels,levels[1:]))
from bisect import bisect_right
descending=[-x for x in levels]
thresholds=[bisect_right(descending,-x) for x in range(1001,-501,-1)]
assert all(1001-bisect_right(thresholds,raw-1)==t for raw,t in enumerate(levels,1) if -500<=t<=1000)
Path(__file__).with_name('ntc.inc').write_text(',\n'.join(','.join(map(str,thresholds[i:i+16])) for i in range(0,len(thresholds),16)))

delta=[b-a for a,b in zip(thresholds,thresholds[1:])]
assert min(delta)>=0 and max(delta)<256
diff=[b-a+2 for a,b in zip(delta,delta[1:])]
assert all(0<=v<5 for v in diff)
packed=[diff[i]+5*diff[i+1]+25*diff[i+2] for i in range(0,len(diff),3)]
check=[delta[0]]
for x in packed:
 for j in range(3):
  check.append(check[-1]+x%5-2)
  x//=5
assert check==delta
Path(__file__).with_name('steps.inc').write_text('#define INITIAL '+str(thresholds[0])+'\n#define STEP0 '+str(delta[0])+'\nstatic const uint8_t steps[]={'+','.join(map(str,packed))+'};\n')
