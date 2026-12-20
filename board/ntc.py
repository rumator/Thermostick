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

# Check every 16-bit ADC word, including both out-of-range bands.
from bisect import bisect_left
for raw in range(65536):
    index=bisect_left(thresholds,raw)
    actual=1001-index if 0<index<len(thresholds) else None
    expected=levels[raw-1] if 1<=raw<=len(levels) else None
    if expected is not None and not -500<=expected<=1000:expected=None
    assert actual==expected,(raw,actual,expected)
