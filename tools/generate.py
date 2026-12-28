"""Compile editable profiles into flash tables."""
from pathlib import Path
import json, sys

root = Path(__file__).resolve().parents[1]
def check(ok):
    if not ok:
        raise ValueError("invalid profile field or MIDI byte")

def packet(data, dev, prefix=False):
    if not data:
        return "{0}"
    b=[]
    for token in data.split():
        if token=="id":
            b.append(dev)
        elif token=="sum":
            check(b[:2]==[240,65] and b[3:5]==[66,18])
            b.append(-sum(b[5:]) & 127)
        else:
            b.append(int(token,16))
    check(2<=len(b)<=32 and b[0]==240 and (prefix or b[-1]==247))
    check(all(0<=v<128 for v in (b[1:] if prefix else b[1:-1])))
    return "{%d,{%s}}"%(len(b),','.join(map(str,b)))

def profile(p):
    key=bytes.fromhex(p['identity'] or '')
    check(not key or (len(key)==(7 if key[0]==0 else 5) and max(key)<128))
    check(key not in seen)
    if key: seen.add(key)
    src=p['source']
    if src=='all': src=list(range(1,17))
    check(all(1<=c<=16 for c in src) and 0<=p['channel']<=16 and 0<p['priority']<=255)
    check(p['role'] in ('module','synth+keyboard','controller','drums'))
    if p['role']=='controller': check(not src)
    dev=p.get('device',0)
    check(0<=dev<127 and bool(p.get('probe'))==bool(p.get('reply')))
    out=[json.dumps(p[k],ensure_ascii=False) for k in ('name','role','voices','controls','sysex')]
    check(len(p['name'])<=20 and all(s.isascii() for s in out))
    out += [str(sum(1<<(c-1) for c in set(src))),str(p['channel']),str(p['priority']),
            str(len(key)), '{'+(','.join(map(str,key)) or '0')+'}',
            packet(p.get('probe'),dev), packet(p.get('reply'),dev,True)]
    for mode in ('notes','programs'):
        table=list(range(128))
        if mode in p:
            table=[255]*128
            if mode=='notes': pairs=p[mode].items()
            else: pairs=zip(p['targets'],p[mode],strict=True)
            for target,keys in pairs:
                for k in keys:
                    check(0<=k<128 and 0<=int(target)<128 and table[k]==255)
                    table[k]=int(target)
        out.append('{'+','.join(map(str,table))+'}')
    acts=[]
    for name,frames in p.get('actions',{}).items():
        check(1<=len(frames)<=2 and len(name)<=14)
        acts.append('{'+json.dumps(name)+',{'+','.join(packet(x,dev) for x in frames)+'}}')
    check(len(acts)<=4)
    return '{'+','.join(out+[str(len(acts)),'{'+(','.join(acts) or '{.name=0}')+'}'])+'}'

def generate():
    files=sorted((root/'profiles').glob('*.json'))
    check(0<len(files)<=13)
    print('#define SC55_DEFAULT '+json.dumps((root/'profiles/SC55.CFG').read_text()))
    print('static const Profile profiles[]={')
    for f in files:
        print(profile(json.loads(f.read_text())),',')
    print('};')
if __name__=="__main__":
    seen=set()
    with open(sys.argv[1],'w') as sys.stdout:
        generate()
