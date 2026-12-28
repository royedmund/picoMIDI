"""Two original format-0 test files. No SysEx, no channel 1."""
import struct
import sys
from pathlib import Path

def vlq(n):
    b=[n&127]
    while n>=128:
        n >>= 7
        b.insert(0,128|(n&127))
    return bytes(b)

def demo(folder,full):
    events=[]
    def at(t,*data):
        events.append((t,bytes(data)))
    def note(t,ch,p,d,v):
        at(t,143+ch,p,v)
        at(t+d,127+ch,p,0)
    at(0,255,81,3,8,82,174)
    for ch,patch in [(2,4),(3,33),(4,89),(5,81)]:
        at(0,191+ch,patch)
        at(0,175+ch,7,86)
    if not full:
        for i,(ch,key) in enumerate([(2,62),(3,38),(4,65),(5,69),(10,36),(10,38)]):
            note(i*192,ch,key,130,78)
    else:
        for bar in range(16):
            root,voicing=[(38,[53,60,64]),(34,[53,57,62]),(41,[55,60,64]),(36,[52,58,62])][bar%4]
            t=bar*384
            for off in (0,144,240,336):
                note(t+off,3,root+(12 if off==240 else 0),40,85)
            for p in voicing:
                note(t,4,p,344,48)
                note(t+72,2,p+12,52,66)
                note(t+264,2,p+12,65,72)
            for beat in range(8):
                note(t+beat*48,10,42,10,42+14*(beat%2))
            for off in (0,168,216):note(t+off,10,36,20,83)
            for off in (96,288):note(t+off,10,38,20,76)
            if bar>=4:
                for j,off in enumerate((0,72,120,192,312)):
                    i=((0,2,1,2,0) if bar%2==0 else (2,1,0,1,2))[j]
                    note(t+off,5,voicing[i]+12,38 if j!=3 else 90,63)
    data=bytearray()
    last=0
    held=set()
    for t,msg in sorted(events,key=lambda e:e[0]):
        data+=vlq(t-last)+msg
        last=t
        if msg[0]>>4 in (8,9):
            k=(msg[0]&15,msg[1])
            if msg[0]>>4==9:
                assert k not in held
                held.add(k)
            else:held.remove(k)
    assert not held
    data+=b'\x00\xff\x2f\x00'
    path=folder/('RIDGE.MID' if full else 'CHECK.MID')
    path.write_bytes(b'MThd'+struct.pack('>IHHH',6,0,1,96)+b'MTrk'+struct.pack('>I',len(data))+data)

if __name__=='__main__':
    folder=Path(sys.argv[1])
    folder.mkdir(parents=True,exist_ok=True)
    for full in (False,True):demo(folder,full)
