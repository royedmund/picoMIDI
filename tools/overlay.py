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
    shutil.copy(home/'sdk/pd.h','PICO/sdk/pd.h')
    for f in (home/'player').iterdir():
        if f.is_file():shutil.copy(f,fw)
    for name in ('din_io.h','din_wire.h','din_serial.inc'):
        shutil.copy(home/'sdk'/name,fw)
    subprocess.run([sys.executable,home/'tools/generate.py',fw/'catalog.h'],check=True)
    edit(fw/'CMakeLists.txt','    native_usb/usb_hcd.c native_usb/midi_desc.c native_usb/otg_midi.c)',
         '    din.c)\n  pico_generate_pio_header(atari_sio_updater ${CMAKE_CURRENT_LIST_DIR}/thru.pio)')
    update=fw/'fw_update.c'
    edit(update,'static bool select_target(void) {','static bool check_target(uint32_t *result) {')
    edit(update,'    target=start; return true;', '    *result=start; return true;')
    edit(update,'static void reject(unsigned e)', '''static bool select_target(void){return check_target(&target);}
#include "slots.inc"
static void reject(unsigned e)''')
    main=fw/'sio_update_main.c'
    edit(main,'int main(void)', '#include "din.h"\n#include "../sdk/pd.h"\nint main(void)')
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
         'fw_boot_accept(din_storage(sio_disk_mounted(),sio_disk_patch_fault(),din_media_unavailable()));\n    din_check_slots();')
    edit(main,'            mp_service();','            din_poll();\n            mp_service();')
    edit(main,'        /* Read-only service discovery','#include "dispatch.inc"\n        /* Read-only service discovery')
    edit(main,'reset_block_num(RESET_USBCTRL);','/* UART stays available */')
    edit(main,'while (midi_running() && hcd_port_speed()!=HCD_SPEED_NONE)', 'if (midi_running())')
    # Validate the actual closed staging file before replacing a known package.
    # Preserve the original 10 second READY check after this SD read.
    pc=fw/'pc_files.c'
    edit(pc,'        // SD flush/close can block.', """        if(updating&&!verify_stage()){
            if(!failed&&f_unlink(temp)!=FR_OK)failed=true;
            say("ERR STAGE_CRC\\n");return;
        }
        // SD flush/close can block.""")
    # Only create UPDATE after network opt-in and the live Atari READY check.
    edit(pc,'            dir="0:/UPDATE/";', """            FRESULT mk=f_mkdir("0:/UPDATE");
            if(mk!=FR_OK&&mk!=FR_EXIST){say("ERR UPDATE_DIR\\n");return;}
            dir="0:/UPDATE/";""")
    edit(pc,'    if(!strcmp(op,"SYNCSTATUS")&&!a)', """    if(!strcmp(op,"UPDSTATUS")&&!a){
        if(!network_updates)say("UPDATE DISABLED\\n");
        else say(fw_slot_status());
        return;
    }
    if(!strcmp(op,"SYNCSTATUS")&&!a)""")
    edit(fw/'fw_update.h','void fw_invalidate_package(void);',
         'void fw_invalidate_package(void);\nconst char *fw_slot_status(void);')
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
    from serial_stage import convert
    convert(fw)
    from services import extend
    extend(fw,edit)
    from studio_stage import install
    install(home,fw,edit)
    for name in ('terminal','strips','pages'):
        subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-fsanitize=undefined',
                        '-I',fw/'wifi',home/'tests'/(name+'.c'),'-o',name],check=True)
        subprocess.run(['./'+name],check=True)
    print('PASS VT200, ANSI isolation, 40 columns, graphics strips and packed clears')
elif sys.argv[1]=='image':
    out=Path(sys.argv[2])
    subprocess.run([sys.executable,'PICO/tools/build_picoupd.py',out/'PICOUPD.COM'],check=True)
    for name,folder in [('PICOMIDI','MUSIC'),('VGAGM','MUSIC'),('DINLINK','COMMS')]:
        src=home/'atari'/name
        obj=out/(name+'.o')
        subprocess.run(['ca65',*(['-D','VGAGM=1'] if name=='VGAGM' else []),str(src)+'.s','-o',obj],check=True)
        subprocess.run(['ld65','-t','none','-o',out/(name+'.COM'),obj],check=True)
        obj.unlink()
    from serial_stage import clients
    clients(out)
    # Patch the fresh base volume in place before any new allocations.
    # Reallocating files leaves superseded status screens in free sectors.
    edit('package_xegs.py','        dev = hd.volume(parts[1],1)',"""        from serial_stage import labels
        initial = hd.volume(parts[1],1)
        original = hd.inventory(initial)
        target = original.copy()
        for folder in ('MUSIC','TOOLS','COMMS'):
            for name,data in hd.contents(initial,[folder]).items():
                if name.endswith('.COM'):
                    target[folder,name]=hd.sha(labels(data))
        parts[1]=labels(parts[1])
        dev=hd.volume(parts[1],1)
        if hd.inventory(dev)!=target:raise ValueError('D2 client conversion mismatch')""")
    edit('package_xegs.py','        parts[1] = hd.apply',"""        for folder,name in [('TOOLS','PICOUPD.COM'),('MUSIC','PICOMIDI.COM'),('MUSIC','VGAGM.COM'),('COMMS','DINLINK.COM')]:
            data=(Path(__import__('os').environ['DIN_OUT'])/name).read_bytes()
            hd.xex(data)
            writer.add([folder],name,data,overwrite=name=='PICOUPD.COM')
            expected[folder,name]=hd.sha(data)
        parts[1] = hd.apply""")
else:
    from sdk_clients import prepare
    prepare(home, edit)
    shutil.copyfile(home/'tools/serial_stage.py','serial_stage.py')
    client='PICO/tools/build_picoupd.py'
    edit(client,"'FIRMWARE UPDATE','0.3'","'FIRMWARE UPDATE','0.4'")
    edit(client,'diag(BUF+6,28); E(0x60)', '''diag(BUF+6,28)
    A(0xad,0x303); I(0xc9,1); far(0xd0,'bad_link')
    for number,reason in enumerate((
        'UPDATE FILE MISSING OR UNREADABLE','INVALID UPDATE PACKAGE',
        'SAME OR OLDER VERSION','CHECKSUM MISMATCH',
        'NO SAFE A/B FLASH TARGET','SECOND CORE NOT READY',
        'FLASH WRITE FAILED','FLASH VERIFY FAILED',
        'FLASH UPDATES DISABLED','BOOT CHECK FAILED'),1):
        A(0xad,BUF+6); I(0xc9,number); far(0xd0,'skip_reason'+str(number))
        text(15,2,reason.ljust(36)); E(0x60)
        L('skip_reason'+str(number))
    text(15,2,'CHECK STATUS AND UPDATE SETTINGS    '); E(0x60)
    L('bad_link'); text(15,2,'SIO COMMUNICATION FAILED            '); E(0x60)''')
    script='Build-XEGS.sh'
    edit(script,'    firmware Standard','    : # only the DIN VGA8 target')
    edit(script,'    git apply "$vga/firmware.patch"','    git apply "$vga/firmware.patch"\n    python3 "$DIN_HOME/tools/overlay.py" firmware')
    edit(script,'        python3 package_xegs.py','        export DIN_OUT="$out"\n        python3 "$DIN_HOME/tools/overlay.py" image "$out"\n        python3 package_xegs.py')
    edit(script,'==18','==22')
    edit(script,'18 applications','22 applications')
    edit(script,'-DATARI_FW_MINOR=7 -DATARI_FW_PATCH=43','-DATARI_FW_MINOR=9 -DATARI_FW_PATCH=17')
    edit(script,r'ATUP2350\x00\x07\x2b\x01',r'ATUP2350\x00\x09\x11\x01')
    # The Wi-Fi updater needs a trial image. BOOTSEL also works on blank Picos.
    edit(script,'    cp "$b/atari_sio_updater.uf2" "$out/$name/"','')
    edit(script,'(cd "$out" && find','python3 -c "from serial_stage import guides; from pathlib import Path; import sys; guides(Path(sys.argv[1]))" "$out"\n(cd "$out" && find')
    hook='assert hashlib.sha256(data[48:]).digest()==data[16:48]\nPY'
    edit(script,hook,hook+'''
    cmake -S PICO/firmware -B "$b" -DATARI_UPDATE_TBYB=OFF
    cmake --build "$b" --target atari_sio_updater --parallel 4
    cp "$b/atari_sio_updater.uf2" "$out/$name/"''')
