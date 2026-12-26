"""Adapt only the disposable VGA8 stage of the pinned BW-DOS build."""
from pathlib import Path
import shutil, subprocess, sys
home=Path(__file__).resolve().parents[1]
fw=Path('PICO/firmware')
def edit(file,old,new):
    p=Path(file)
    s=p.read_text()
    if s.count(old)!=1: raise RuntimeError(f'{p}: expected one {old!r}')
    p.write_text(s.replace(old,new))
if sys.argv[1]=='firmware':
    for f in (home/'player').iterdir(): shutil.copy(f,fw)
    subprocess.run([sys.executable,home/'tools/generate.py',fw/'catalog.h'],check=True)
    edit(fw/'CMakeLists.txt','    native_usb/usb_hcd.c native_usb/midi_desc.c native_usb/otg_midi.c)',
         '    din.c)\n  pico_generate_pio_header(atari_sio_updater ${CMAKE_CURRENT_LIST_DIR}/thru.pio)')
    main=fw/'sio_update_main.c'
    edit(main,'int main(void)', '#include "din.h"\nint main(void)')
    edit(main,'    uart_init(PORT, 19200);','    din_boot();\n    din_init();\n    uart_init(PORT, 19200);')
    disk=fw/'sio_disk.c'
    edit(disk,'void sio_disk_mount(void){','''#include "din.h"
static bool media_unavailable;
bool din_media_unavailable(void){return media_unavailable;}
void sio_disk_mount(void){
    media_unavailable=false;''')
    edit(disk,'if(f_mount(&fs,"0:",1)!=FR_OK)return;','''FRESULT mount_rc=f_mount(&fs,"0:",1);
    if(mount_rc!=FR_OK){
        media_unavailable=mount_rc==FR_NOT_READY || mount_rc==FR_DISK_ERR;
        return;
    }''')
    edit(main,'fw_boot_accept(sio_disk_mounted()||sio_disk_patch_fault());',
         'fw_boot_accept(din_storage(sio_disk_mounted(),sio_disk_patch_fault(),din_media_unavailable()));')
    edit(main,'            mp_service();','            din_boot_poll();\n            din_poll();\n            mp_service();')
    edit(main,'        /* Read-only service discovery','#include "dispatch.inc"\n        /* Read-only service discovery')
    edit(main,'reset_block_num(RESET_USBCTRL);','/* UART stays available */')
    edit(main,'while (midi_running() && hcd_port_speed()!=HCD_SPEED_NONE)', 'if (midi_running())')
    sd=fw/'sd_player.c'
    edit(sd,'#include "otg_midi.h"','#include "otg_midi.h"\n#include "din.h"')
    edit(sd,':otg_send(s>>4,s,a,b,false);',':din_event(s,a,b);')
    edit(sd,'return saa_play||mode_multi||otg_send','return !din_passthrough()||saa_play||mode_multi||otg_send')
    video=fw/'wifi/vga.c'
    edit(video,'#include "vga.h"','#include "vga.h"\n#include "../release.h"\n#include "../din.h"')
    edit(video,'bool vga_start(unsigned cmd){','bool vga_start(unsigned cmd){\n    din_release();')
    for target in (video,fw/'wifi/player.inc'):
        edit(target,'0.7.43"', '" DIN_VERSION')
    with (fw/'wifi/vga.c').open('a') as f: f.write('\n#include "../display.inc"\n')
elif sys.argv[1]=='image':
    out=Path(sys.argv[2])
    for name,folder in [('PICOMIDI','MUSIC'),('MIRROR','TOOLS'),('DINLINK','COMMS')]:
        src=home/'atari'/name
        obj=out/(name+'.o')
        subprocess.run(['ca65',str(src)+'.s','-o',obj],check=True)
        subprocess.run(['ld65','-t','none','-o',out/(name+'.COM'),obj],check=True)
        obj.unlink()
    edit('build_path_image.py','    sysdisk=hd.volume(parts[0],0)',"    startup+=b'MIRROR\\x9b'\n    sysdisk=hd.volume(parts[0],0)")
    edit('package_xegs.py',r'DARK\x9b',r'DARK\x9bMIRROR\x9b')
    edit('package_xegs.py','        parts[1] = hd.apply',"""        for folder,name in [('MUSIC','PICOMIDI.COM'),('TOOLS','MIRROR.COM'),('COMMS','DINLINK.COM')]:
            data=(Path(__import__('os').environ['DIN_OUT'])/name).read_bytes()
            hd.xex(data)
            writer.add([folder],name,data)
            expected[folder,name]=hd.sha(data)
        parts[1] = hd.apply""")
else:
    script='Build-XEGS.sh'
    edit(script,'    firmware Standard','    : # only the DIN VGA8 target')
    edit(script,'    git apply "$vga/firmware.patch"','    git apply "$vga/firmware.patch"\n    python3 "$DIN_HOME/tools/overlay.py" firmware')
    edit(script,'        python3 package_xegs.py','        export DIN_OUT="$out"\n        python3 "$DIN_HOME/tools/overlay.py" image "$out"\n        python3 package_xegs.py')
    edit(script,'==18','==21')
    edit(script,'18 applications','21 applications')
    edit(script,'-DATARI_FW_MINOR=7 -DATARI_FW_PATCH=43','-DATARI_FW_MINOR=8 -DATARI_FW_PATCH=2')
    edit(script,r'ATUP2350\x00\x07\x2b\x01',r'ATUP2350\x00\x08\x02\x01')
    # The Wi-Fi updater needs a trial image. BOOTSEL also works on blank Picos.
    edit(script,'    cp "$b/atari_sio_updater.uf2" "$out/$name/"','')
    hook='assert hashlib.sha256(data[48:]).digest()==data[16:48]\nPY'
    edit(script,hook,hook+'''
    cmake -S PICO/firmware -B "$b" -DATARI_UPDATE_TBYB=OFF
    cmake --build "$b" --target atari_sio_updater --parallel 4
    cp "$b/atari_sio_updater.uf2" "$out/$name/"''')
