"""Run FBTEST in py65. Mock OS CIO/SIO, use the real C scheduler and serializer."""
import ctypes as c
import sys
from pathlib import Path
from py65.devices.mpu6502 import MPU
lib=c.CDLL(sys.argv[2])
data=Path(sys.argv[1]).read_bytes()
def wire():
    return bytes((c.c_ubyte*256).in_dll(lib,'wire'))[:c.c_int.in_dll(lib,'count').value]
def word(m,p):return m[p]+256*m[p+1]
def test(mode):
    cpu=MPU();m=cpu.memory
    pos=2
    while pos<len(data):
        lo=word(data,pos);n=word(data,pos+2)-lo+1;pos+=4
        assert n>0 and len(data)>=pos+n
        m[lo:lo+n]=data[pos:pos+n];pos+=n
    cpu.pc=word(m,736);cpu.stPushWord(0xbfff)
    m[0xe459]=m[0xe456]=96
    lib.reset();log=[];screen=[];gen=0;closed=False;polls=0
    for _ in range(4000000):
        if cpu.pc==0xc000:break
        if cpu.pc==0xe456:
            p=word(m,836);n=word(m,840)
            line=bytes(m[p:p+n]).split(b'\x9b')[0]
            assert len(line)<=38,line
            screen.append(line)
        if cpu.pc==0xe459:
            cmd=m[770];op=m[778];ptr=word(m,772)
            assert m[768:770]==[109,1]
            m[771]=1
            if cmd==119:
                assert word(m,776)==128 and op==0
                if mode=='load':m[771]=139
                else:
                    page=bytes(m[ptr:ptr+128]);gen=page[4]
                    assert lib.load(page)
            else:
                assert cmd==118 and word(m,776)==16
                if op==2:
                    assert lib.play(m[779])
                    lib.tick(0);polls=0
                    if mode=='exit':m[764]=28
                    if mode=='scan':
                        if not log:m[764]=62
                        if len(log)==16:m[764]=33
                    if mode=='repeat' and len(log) in (1,2):m[764]=33
                elif op==0:
                    polls+=1;lib.tick(200)
                    if mode=='fail':m[771]=144
                    if lib.state()==4:
                        log.append(wire())
                        if len(log)==dict(scan=18,repeat=4).get(mode,260):m[764]=28
                elif op==3:
                    lib.stop()
                elif op==4:
                    lib.stop();closed=True
                else:assert op==1
                m[ptr:ptr+16]=list(b'MUS1')+[1,int(op!=4),lib.state(),1,0,1,0,gen,0,0,0,0]
                if op==2 and mode=='malformed':m[ptr]=0
            cpu.p&=127
        cpu.step()
    else:raise AssertionError(mode)
    assert closed
    if mode=='loop':
        assert log[0]==bytes([144,60,88,128,60,0])
        for i,b in enumerate(log[1:]):
            assert b==bytes([192,i%48]+[v for k in (60,64,67) for v in (144,k,88,128,k,0)])
        assert b'VOICE 48 / 48    CURRENT BANK    C E G' in screen
    if mode=='scan':
        assert [b[0] for b in log[1:17]]==list(range(144,160))
        assert log[-1][0]==207
    if mode=='repeat':assert log[1]==log[2] and log[3][1]==1
    if mode=='exit':assert wire()==bytes([144,60,88,128,60,0])
    if mode in ('fail','malformed','load'):assert b'FAILED' in screen[-1]
    print('PASS',mode,len(log))
for case in ('exit','load','fail','malformed','scan','repeat','loop'):test(case)
