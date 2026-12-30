"""Repack only the disposable factory build. Do not run on user media."""
from pathlib import Path
from datetime import datetime
from unittest.mock import patch
import json,sys,subprocess,zipfile
home=Path(__file__).resolve().parents[1]
sdk=home/'sdk'
sys.path.insert(0,str(Path.cwd()/'PICO/tools'))
import picohd_v003 as hd
import desktop

# SDK catalogue is authoritative. Local clients are assembled below.
layout={k:[] for k in ('MUSIC','TOOLS','COMMS','VGA')}
for folder,name in desktop.paths():
    stem=name[:-4]
    if stem not in ('MIDIBEAT','MIDIEDIT','MIDILIVE','VGAGUI','MIDITRAK','AXFB01','BOXES'):
        layout[folder].append('TERM30' if stem=='VT200' else stem)

def listing(source):
    rows=source.splitlines()
    numbers=[int(row.split()[0]) for row in rows]
    assert sorted(set(numbers))==numbers and max(map(len,rows))<=110
    return ('\x1b'.join(rows)+'\x1b').encode('ascii').replace(b'\x1b',b'\x9b')
def rebuild_system(master,startup):
    # Use the platform factory formatter and preserve the boot code and DOS.
    src=hd.volume(master,0)
    fresh=hd.blank(master,0)
    w=hd.ImageWriter(hd.volume(fresh,0))
    omit={'APT','APETIME','IDEP2TD','RTIME8','S2UTIME','SIDE3TD','ULSD12TD','XFSIO'}
    before=hd.inventory(src)
    del before[('CONFIG.BAT',)]
    for folder in ('DOS','MAN'):
        w.mkdir(folder)
        for name,data in hd.contents(src,[folder]).items():
            if name.split('.')[0] in omit:
                del before[folder,name]
            else:w.add([folder],name,data)
    w.add([],'STARTUP.BAT',startup)
    entries=hd.Volume(w.sector,hd.N,256).resolve(['DOS'])
    hd.putle(w.boot,40,next(e.map for e in entries if e.name=='XBW15.DOS'))
    w.finish()
    return hd.apply(fresh,w,0),before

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
        for stem in names:
            data=files[stem+'.COM']
            # Fixed-width screen labels, after upstream binary comparisons.
            if stem in ('ANSI80','TERM80','TERM30'):
                def rename(a,b,delta):
                    nonlocal data
                    old=bytes(v+delta for v in a.encode())
                    assert len(a)==len(b) and data.count(old)==1
                    data=data.replace(old,bytes(v+delta for v in b.encode()))
                for shift in (-32,96):rename('0.7.41','0.9.18',shift)
                if stem=='TERM30':
                    rename('TERM30','VT200 ',96)
                    stem='VT200'
            data=desktop.tracker(data) if stem=="RMTMIDI" else desktop.attach(folder,stem+".COM",data)
            if stem in desktop.PAD_APPS:(out/(stem+".COM")).write_bytes(data)
            install(folder,stem+'.COM',data)
    obj=out/'boxes.o'
    subprocess.run(['ca65','-I',sdk,sdk/'boxes.s','-o',obj],check=True)
    subprocess.run(['ld65','-t','none','-o',out/'BOXES.COM',obj],check=True)
    obj.unlink()
    subprocess.run([sys.executable,home/'tests/sdk.py',out/'BOXES.COM'],check=True)
    install('VGA','BOXES.COM',(out/'BOXES.COM').read_bytes())
    from build_studio import build as studio_clients
    for app in studio_clients(out):
        install('VGA' if app.stem=='VGAGUI' else 'MUSIC',app.name,app.read_bytes())
    if set(desktop.paths())!=set(expected):raise ValueError("DESK catalogue differs from D2")
    desktop.build(out)
    install("TOOLS","DESK.COM",(out/"DESK.COM").read_bytes())
    # Keep the display API and its examples together in the release.
    import shutil
    shutil.copytree(sdk,out/'SDK'/'picoMIDI',dirs_exist_ok=True)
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
    parts[0],before=rebuild_system(parts[0],startup)
    image=hd.pack(parts)
    readback=hd.split(image)
    assert readback==parts and parts[2:]==original[2:] and len(image)==67107216
    for i,p in enumerate(readback):hd.Writer(hd.volume(p,i)).validate()
    before[('STARTUP.BAT',)]=hd.sha(startup)
    assert before==hd.inventory(hd.volume(readback[0],0))
    got=hd.inventory(hd.volume(readback[1],1))
    assert got=={**{(d,):None for d in layout},**expected}
    assert len(set(expected.values()))==len(expected)
    path.write_bytes(image)
    manifest=dict(startup=startup[:-1].decode('latin1').split('\x9b'),image_sha256=hd.sha(image),
       partitions=dict(zip(hd.LABELS,map(hd.sha,readback))),D2={'>'.join(k):v for k,v in sorted(expected.items())})
    (out/'MANIFEST.json').write_text(json.dumps(manifest,indent=2)+'\n')
    # Export only the applications that actually survived factory curation.
    # Raw build output has older filenames, extra programs and different labels.
    with zipfile.ZipFile(out/'picoMIDI-D2.zip','w',zipfile.ZIP_DEFLATED) as kit:
        for folder in layout:
            for name, data in sorted(hd.contents(hd.volume(readback[1],1),[folder]).items()):
                if hd.sha(data) != expected[folder,name]:
                    raise ValueError(f'Unexpected application {folder}/{name}')
                kit.writestr(f'D2/{folder}/{name}', data)
        kit.write(sdk/'Applications.md','Applications.md')
        kit.write(sdk/"MIDITrack.md","MIDITrack.md")
        kit.write(out/'MANIFEST.json','MANIFEST.json')
    print('PASS clean factory disk',len(expected),'unique files, verified paths and partition contents')
if __name__=='__main__':
    with patch('bwdos_write.datetime') as clock:
        clock.now.return_value=datetime(2026,12,29)
        curate(Path(sys.argv[1]))
