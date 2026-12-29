"""Simulate the WF2 endpoint in memory. No device access."""
from pathlib import Path
import sys,zlib
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'Windows'))
from stage import stage,check_package
package=root/'UPDATE'/'ATARISIO.UPD'
data=package.read_bytes()
class Peer:
    def __init__(self,version='0.9.7',ready=True):
        self.version=version
        self.ready=ready
        self.got=bytearray()
        self.done=False
    def write(self,line):
        words=line.decode().split()
        op=words[0]
        self.reply={'SYNCSTATUS':'SYNC READY' if self.ready else 'SYNC OFF',
                    'INFO':'FW '+self.version,'PING':'PICO-PC 2','UPDSTATUS':'UPDATE B TO A'}.get(op,'OK')
        if op=='PUTR':
            assert self.ready and words[1:3]==['UPDATE','ATARISIO.UPD']
            assert int(words[3])==len(data) and int(words[4],16)==zlib.crc32(data)
        elif op=='DATA':
            assert int(words[1])==len(self.got)
            self.got+=bytes.fromhex(words[2])
        elif op=='END':
            assert self.got==data
            self.done=True
        elif op not in ('SYNCSTATUS','INFO','PING','UPDSTATUS'):raise AssertionError(op)
    def readline(self):return (self.reply+'\n').encode()
p=Peer()
stage(p,package,lambda _:'y')
assert p.done
for p in [Peer(ready=False),Peer('0.9.8')]:
    try:stage(p,package,lambda _:'y')
    except (ValueError,RuntimeError):pass
    else:raise AssertionError('must refuse')
    assert not p.got
try:check_package(data[:-1]+bytes([data[-1]^1]),(0,9,7))
except ValueError:pass
else:raise AssertionError('bad checksum')
print("PASS simulated upload, sync gate, equal version, bad checksum")
