"""Run RMTMIDI through the editor loop, SDK calls, and video restoration."""
from pathlib import Path
import sys
from py65.devices.mpu6502 import MPU
from desk_load import segments,word

def check(binary,mode):
    cpu=MPU()
    m=cpu.memory
    for addr,data in segments(binary):
        m[addr:addr+len(data)]=data
    cpu.pc=word(m,736)
    cpu.stPushWord(0xbfff)
    m[0xd01f]=7
    m[0xe459]=96
    m[0x22f]=34
    m[0x230:0x232]=[123,156]
    calls=[]
    pages=[]
    started=False
    for t in range(300000):
        if cpu.pc==0xc000:break
        if t%100==0:m[20]=(m[20]+1)&255
        if cpu.pc==0x407d:
            if started:m[764]=28
            else:
                started=True
                m[764]=12
                m[0x43ea:0x43ec]=[7,63]
                if mode!='empty':
                    for i in range(64):
                        a=0x7f00+4*i
                        m[a:a+3]=[40+i,i if mode=='overflow' else i%4,90]
        if cpu.pc==0xe459:
            cmd=m[770]
            op=m[778]
            calls.append((cmd,op))
            assert m[768:770]==[109,1]
            p=word(m,772)
            m[771]=1
            cpu.p&=127
            if cmd==119:
                assert op==len(pages) and word(m,776)==128
                pages.append(bytes(m[p:p+128]))
                if mode=='fail':m[771]=138
            else:
                assert cmd==118 and word(m,776)==16
                assert m[779]==int(op==2)
                m[p:p+16]=list(b'MUS1')+[1,int(op!=4),4 if op==0 else 2,1,132,63,0,1,0,0,0,0]
                if mode=='bad' and op==1:m[p]=0
                if mode=='cancel' and op==2:m[764]=28
        cpu.step()
    assert started and cpu.pc==0xc000 and m[0x22f:0x232]==[34,123,156],(mode,hex(cpu.pc))
    if mode in ('empty','overflow'):assert not calls
    elif mode in ('fail','bad'):
        assert calls[-1]==(118,4) and (118,2) not in calls
    else:
        assert calls==[(118,1)]+[(119,i) for i in range(6)]+[(118,2)]+([] if mode=='cancel' else [(118,0)])+[(118,4)]
        assert all(p[:8]==bytes([132,0,208,7,1,0,0,0]) for p in pages)
        stream=b''.join(p[8:] for p in pages)
        events=[]
        for row in range(16):
            for c in range(4):
                if row==0:events.append((0,192+c,c,0))
                events.append((125*row,144+c,40+4*row+c,90))
            for c in range(4):events.append((125*row+100,128+c,40+4*row+c,0))
        assert stream==b''.join(t.to_bytes(2,'little')+bytes(rest) for t,*rest in events).ljust(720,b'\0')

if __name__=='__main__':
    for mode in ('full','cancel','empty','overflow','bad','fail'):
        check((Path(sys.argv[1])/'RMTMIDI.COM').read_bytes(),mode)
    print('PASS RMT editor page, six uploads, note pairs, cancel, limits, bad signature, failed upload and display restore')
