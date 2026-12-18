"""Decode a bench history snapshot. Timestamps are relative RTC ticks."""
from pathlib import Path
import struct,sys,zlib

def decode(data):
    if len(data)!=4096:
        raise ValueError("Expected 4096 bytes")
    pages={}
    for i in range(0,len(data),128):
        p=data[i:i+128]
        if not any(p):continue
        magic,seq,start,step,crc=struct.unpack_from("<5I",p)
        if magic!=0x31474c54 or crc!=zlib.crc32(p[:16]) or step!=1 or seq in pages:
            raise ValueError(f"Bad page at {i}")
        rows=[]
        for j,(t,check) in enumerate(struct.iter_unpack("<hH",p[24:])):
            if not t and not check:continue
            if j!=len(rows) or (~t&65535)!=check or not -500<=t<=1000:
                raise ValueError(f"Bad sample at {i+24+j*4}")
            rows.append((start+j,t))
        if not rows:raise ValueError("Empty sealed page")
        pages[seq]=rows
    keys=sorted(pages)[-31:]
    if not keys or keys[-1]-keys[0]+1!=len(keys):raise ValueError("Missing pages")
    rows=[row for key in keys for row in pages[key]]
    if any(a[0]>=b[0] for a,b in zip(rows,rows[1:])):raise ValueError("Bad time order")
    return rows

if __name__=="__main__":
    rows=decode(Path(sys.argv[1]).read_bytes())
    lines=["elapsed_s;temperature_C"]+[f"{s};{t/10:.1f}".replace(".",",") for s,t in rows]
    Path(sys.argv[2]).write_text("\n".join(lines)+"\n",encoding="ascii")
    print(len(rows),rows[0],rows[-1])
