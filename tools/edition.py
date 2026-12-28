"""Repack only the disposable factory build. Do not run on user media."""
from pathlib import Path
from datetime import datetime
from unittest.mock import patch
import json,sys,subprocess
home=Path(__file__).resolve().parents[1]
sdk=home/'sdk'
sys.path.insert(0,str(Path.cwd()/'PICO/tools'))
import picohd_v003 as hd

# Names in the upstream staging release. Anything else is excluded.
layout={
 'MUSIC':'DINLINK VGAGM VGAMULTI MIDIMON MIDIDEV PIANO PIANOTUT SONGTUT CHORDTUT AXIOM AXREC AXSTUDIO GAIAEDIT GAIALIB GAIADUMP GAIADIAG GAIAVIEW GAIASTUD MIDISYN MIDIDRUM MIDISONG MIDISFX RMTMIDI',
 'TOOLS':'WIFISYNC PICOUPD FTP WIFI IPCONFIG PING SDCHECK PICOBUS REBOOT TIMESYNC DARK',
 'COMMS':'TELNET TERM80 ANSI80 TERM30',
 'VGA':'VGA8DIAG'}
def listing(source):
    rows=source.splitlines()
    numbers=[int(row.split()[0]) for row in rows]
    assert sorted(set(numbers))==numbers and max(map(len,rows))<=110
    return ('\x1b'.join(rows)+'\x1b').encode('ascii').replace(b'\x1b',b'\x9b')
def curate(out):
    path=out/'PICOHD.IMG'
    parts=hd.split(path.read_bytes())
    original=parts.copy()
    source=hd.volume(parts[1],1)
    files={}
    for folder in ['MUSIC','COMMS','TOOLS']:
        for name,data in hd.contents(source,[folder]).items():
            assert name not in files
            files[name]=data
    assert files['TELNET.COM']==files['WIFITERM.COM']
    blank=hd.blank(parts[1],1)
    writer=hd.ImageWriter(hd.volume(blank,1))
    expected={}
    def install(folder,name,data):
        if name.endswith('.COM'):hd.xex(data)
        assert (folder,name) not in expected
        writer.add([folder],name,data)
        expected[folder,name]=hd.sha(data)
    for folder,names in layout.items():
        writer.mkdir(folder)
        for stem in names.split():
            data=files[stem+'.COM']
            if stem=='TERM30':stem='VT200'
            install(folder,stem+'.COM',data)
    obj=out/'boxes.o'
    subprocess.run(['ca65','-I',sdk,sdk/'boxes.s','-o',obj],check=True)
    subprocess.run(['ld65','-t','none','-o',out/'BOXES.COM',obj],check=True)
    obj.unlink()
    subprocess.run([sys.executable,home/'tests/sdk.py',out/'BOXES.COM'],check=True)
    install('VGA','BOXES.COM',(out/'BOXES.COM').read_bytes())
    lib=(sdk/'basic.txt').read_text()
    install('VGA','PICOLIB.LST',listing(lib))
    for demo in ['MANDEL','SHAPES','NOTE','PROBE']:
        install(dict(NOTE='MUSIC',PROBE='TOOLS').get(demo,'VGA'),demo+'.LST',
                listing((sdk/(demo+'.txt')).read_text()+lib))
    parts[1]=hd.apply(blank,writer,1)
    sysdisk=hd.volume(parts[0],0)
    old=hd.contents(sysdisk,[])['STARTUP.BAT']
    assert old.count(b'D2:>COMMS')==1
    startup=old.replace(b'D2:>COMMS',b'D2:>COMMS;D2:>VGA')
    system=hd.ImageWriter(sysdisk)
    system.add([],'STARTUP.BAT',startup,overwrite=True)
    parts[0]=hd.apply(parts[0],system,0)
    image=hd.pack(parts)
    readback=hd.split(image)
    assert readback==parts and parts[2:]==original[2:] and len(image)==67107216
    for i,p in enumerate(readback):hd.Writer(hd.volume(p,i)).validate()
    before=hd.inventory(sysdisk)
    before[('STARTUP.BAT',)]=hd.sha(startup)
    assert before==hd.inventory(hd.volume(readback[0],0))
    got=hd.inventory(hd.volume(readback[1],1))
    assert got=={**{(d,):None for d in layout},**expected}
    assert len(set(expected.values()))==len(expected)
    path.write_bytes(image)
    manifest=dict(startup=startup[:-1].decode('latin1').split('\x9b'),image_sha256=hd.sha(image),
       partitions=dict(zip(hd.LABELS,map(hd.sha,readback))),D2={'>'.join(k):v for k,v in sorted(expected.items())})
    (out/'MANIFEST.json').write_text(json.dumps(manifest,indent=2)+'\n')
    print('PASS clean factory disk',len(expected),'unique files, verified paths and partition contents')
if __name__=='__main__':
    with patch('bwdos_write.datetime') as clock:
        clock.now.return_value=datetime(2026,12,28)
        curate(Path(sys.argv[1]))
