"""Adapt the pinned BW-DOS staging tree. No changes to the upstream checkout."""
import re
import shutil

def convert(fw):
    cm=fw/'CMakeLists.txt'
    s=cm.read_text()
    s=s[:s.index('add_executable(atari_sio_midi')]+s[s.index('# Optional SD target'):]
    s=s[:s.index('  add_executable(atari_sio_disk')]+s[s.index('endif()',s.index('  add_executable(atari_sio_disk')):]
    s=s.replace('target_include_directories(atari_sio_updater PRIVATE native_usb)','').replace('ATARI_USB_SCALE','ATARI_DIN_SCALE')
    assert 'native_usb' not in s
    cm.write_text(s)
    shutil.rmtree(fw/'native_usb')
    main=fw/'sio_update_main.c'
    s=main.read_text()
    a=s.index('        hcd_init();')
    b=s.index('                fw_core1_checkpoint();',s.index('while (midi_running() && hcd_port_speed()==HCD_SPEED_FULL)',a))
    s=s[:a]+"""        if(!midi_running())continue;
        {
#ifdef ATARI_MIDIMON
            atomic_store(&rx_available,true);
#endif
            din_set(DIN_READY);
            while(midi_running()){
"""+s[b:]
    s=s[:s.index('        /* No blind replay')]+s[s.index('        if (midi_running()) { fw_core1_checkpoint()',s.index('        /* No blind replay')):]
    # Update command $55 and its companion 6502 validator together.
    s=s.replace("status[0]='U'; status[1]='S'; status[2]='B';","status[0]='D'; status[1]='I'; status[2]='N';")
    main.write_text(s)
    sd=fw/'sd_player.c'
    s=sd.read_text().replace('&&hcd_port_speed()==HCD_SPEED_FULL','').replace('||hcd_port_speed()!=HCD_SPEED_FULL','')
    sd.write_text(s.replace('if(hcd_port_speed()!=HCD_SPEED_FULL)return false;',''))
    for p in fw.rglob('*'):
        if p.suffix not in ('.c','.h','.inc') or p.name=='sio_test.c':continue
        s=p.read_text()
        if not re.search('usb|otg_|hcd_',s,re.I):continue
        s=s.replace('#include "usb_hcd.h"','').replace('"otg_midi.h"','"din_wire.h"')
        s=s.replace('otg_send','din_send').replace('otg_receive','din_receive')
        s=s.replace('USB-MIDI','MIDI').replace('USB MIDI','MIDI').replace('USB','DIN').replace('usb','din')
        if 'hcd_' in s or 'otg_' in s:raise ValueError(p)
        p.write_text(s)

def labels(data):
    # Edit only known fixed-width UI strings, in ATASCII and ANTIC encoding.
    for old,new in [('USB HOST','DIN PORT'),('CHECK USB','CHECK DIN'),('USB READY','DIN READY'),
                    ('FOR USB','FOR DIN'),('USB ERROR','DIN ERROR'),('USB /','DIN /'),
                    ('USB MIDI','DIN MIDI'),('USB  00','DIN  00')]:
        for delta in (0,32):
            def encoded(t):return bytes(ord(c)-delta for c in t)
            data=data.replace(encoded(old),encoded(new))
    # Only this exact status comparison sequence is subject to relocation.
    return data.replace(bytes.fromhex('c955d01fad0160c953d018ad0260c942d011ad0360c921'),
                        bytes.fromhex('c944d01fad0160c949d018ad0260c94ed011ad0360c921'))

def clients(out):
    from pathlib import Path
    for folder in (out,Path('PICO/experimental/VGA/clients'),Path('PICO/atari/media')):
        for f in folder.glob('*.COM'):
            before=f.read_bytes()
            after=labels(before)
            if before!=after:f.write_bytes(after)

def guides(out):
    for p in out.rglob('*'):
        if p.suffix not in ('.md','.json','.txt'):continue
        s=p.read_text()
        s=s.replace('Connect Pico USB host to the USB MIDI interface. Use its DIN OUT to the','Connect picoMIDI DIN OUT 1 to the')
        s=s.replace('USB calls cover the existing MIDI host. Arbitrary USB devices, raw SysEx writes and new UART protocols are outside this interface.', 'DIN calls use UART1 on GP4 and GP5 at 31,250 baud.')
        s=s.replace('USB MIDI\n   enumeration','DIN startup').replace('USB is disconnected/error','the DIN worker reports an error')
        s=s.replace('USB reconnect','MIDI session restart').replace('With USB attached','With the module attached')
        s=s.replace('55534221','44494e21').replace('USB/MIDI','DIN MIDI').replace('USB-MIDI','DIN MIDI')
        s=s.replace('USB','DIN').replace('usb','din')
        p.write_text(s)
