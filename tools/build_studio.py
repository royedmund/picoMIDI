"""Build the PD1 clients using the same SIO and ANTIC implementation."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
import sys
root=Path(__file__).resolve().parents[1]
def build(out):
    out.mkdir(exist_ok=True,parents=True)
    with TemporaryDirectory() as tmp:
        obj=Path(tmp)/'panel.o'
        for name,service in zip(('MIDIEDIT','MIDIBEAT','MIDILIVE','VGAGUI','MIDITRAK','AXFB01'),('EDITOR','BEAT','LIVE','GUI','TRACK','FB')):
            target=out/(name+'.COM')
            run(['ca65','-I',root/'sdk','-D','PD_SERVICE='+str(dict(EDITOR=226,BEAT=227,LIVE=228,GUI=229,TRACK=240,FB=241)[service]),root/'atari/studio.s','-o',obj],check=True)
            run(['ld65','-t','none','-o',target,obj],check=True)
            yield target
if __name__=='__main__':
    for path in build(Path(sys.argv[1])):print(path)
