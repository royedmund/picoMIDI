"""One-time migration of the published standalone 0.9.6 on one Pico 2 W."""
import hashlib, shutil, subprocess, sys, tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent
A, B, SIZE = 0x10000, 0x110000, 0x400000
LEN = 610048
OLD = '36936d5b33e392634b32a76d8208294705ca4fa452d76a9bd18e2f6e3538a975'
NEW = '04e49d9fe0bc9208fb9cd081de86a0fe44dadc9552cad8fe9621620d02868ed6'
TABLE = '36422a3af83040c95ca1a3e38daf3d8eb27a03818f736ed6f9628fd87895b0af'

def require(ok, message):
    if not ok:
        raise ValueError(message)

def digest(b):
    return hashlib.sha256(b).hexdigest()

def prepare(flash, table, upd):
    require(len(flash) == SIZE, 'Expected 4 MiB flash.')
    require(digest(table) == TABLE and 0 < len(table) <= A, 'Wrong table.')
    require(digest(upd) == NEW and upd[:12] == b'ATUP2350\x00\x09\x07\x01'
            and int.from_bytes(upd[12:16], 'little') == len(upd)-48
            and hashlib.sha256(upd[48:]).digest() == upd[16:48], 'Wrong trial package.')
    if flash.startswith(table):
        raise ValueError('Table already present. Cold boot with SD and check VGA.')
    require(digest(flash[:LEN]) == OLD, 'Not the exact standalone 0.9.6 build. Check backup before proceeding.')
    require(flash[B:B+4096] == b'\xff'*4096, 'B start is occupied. Preserve backup and inspect before migration.')
    end = (A + LEN + 4095) & ~4095
    require(all(x in (0,255) for x in flash[LEN:end]), 'Data after standalone image. Inspect backup.')
    return (table.ljust(A,b'\xff') + flash[:LEN]).ljust(end,b'\xff')

def tool():
    found = shutil.which('picotool')
    if found:
        return found
    options = sorted((Path.home()/'.pico-sdk'/'picotool').glob('**/picotool.exe'))
    require(options, 'picotool missing. Install Raspberry Pi picotool 2.x with USB support.')
    return str(options[-1])

def main():
    exe = tool()
    folder = Path(tempfile.mkdtemp(prefix='backup-',dir=ROOT))
    def run(*args):
        subprocess.run([exe,*args],cwd=folder,check=True)
    def read(name):
        run('save','-a','-v',name)
        return (folder/name).read_bytes()
    print('Tool:',exe,'\nPrivate backup:',folder,flush=True)
    run('info','-a')
    data = read('before.bin')
    print('Backup SHA256',digest(data))
    (folder/'before.sha256').write_text(digest(data)+'  before.bin\n')
    image = prepare(data,(ROOT/'table.bin').read_bytes(),(ROOT/'UPDATE'/'ATARISIO.UPD').read_bytes())
    print('Matched published standalone 0.9.6. Slot A at 0x10010000. B header blank.')
    print('Replace first',len(image),'bytes with the partition table, padding and relocated firmware.')
    print('Future PICOUPD installs use the full A/B region through offset 0x20FFFF.')
    if input('Type YES to provision this Pico, or Enter to keep backup only: ').strip() != 'YES':
        print('No writes.')
        return
    require(read('recheck.bin') == data, 'Flash changed before write.')
    (folder/'recheck.bin').unlink()
    (folder/'migration.bin').write_bytes(image)
    require((folder/'migration.bin').read_bytes()==image,'Local file changed.')
    run('load','--family','absolute','-v','migration.bin','-o','0x10000000')
    require(read('after.bin') == image + data[len(image):], 'Readback mismatch. Stay in BOOTSEL.')
    print('Full flash verified. Disconnect USB and cold boot with the normal SD setup. Check for READY / target B.')

if __name__ == '__main__':
    try:
        main()
    except (OSError, ValueError, subprocess.CalledProcessError, EOFError) as exc:
        sys.exit('STOP. Keep your backup. Do not run PICOUPD. '+str(exc))
