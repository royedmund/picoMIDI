"""Attach Studio only to the disposable VGA firmware stage."""
import shutil
def install(home,fw,edit):
    for f in list((home/'studio').glob('*'))+[home/'sdk'/n for n in ('sequence.h','sd_midi.h','gui.h','studio_midi.h','ui_usb.h','ui_demo.h','ui_mouse.h','clear_font.h','desktop.h','apps.def','keypad.h','ui_files.h')]:
        shutil.copy(f,fw)
    # Budget 2 KiB of the former lwIP heap for the HID host.
    edit(fw/'wifi/lwipopts.h','MEM_SIZE 18000','MEM_SIZE 15952')
    main=fw/'sio_update_main.c'
    edit(main,'#include "../sdk/pd.h"','#include "../sdk/pd.h"\n#include "studio.h"')
    edit(main,'            din_poll();','            if(studio_active()){studio_poll();continue;}\n            pad_idle();\n            din_poll();')
    edit(main,'#include "dispatch.inc"','#include "pad_dispatch.inc"\n#include "studio_dispatch.inc"\n#include "dispatch.inc"')
    edit(main,'static void din_worker(void) {','#include "studio.h"\nstatic void din_worker(void) {')
    edit(main,'\n        if(!midi_running()){','\n        if(studio_worker())continue;\n        if(!midi_running()){')
    player=fw/'sd_player.c'
    edit(player,'static union { uint8_t song','#include "studio_state.h"\nstatic union { Studio studio; uint8_t song')
    with player.open('a') as f:
        f.write('\nStudio *studio_claim(void){mp_stop();set(MP_IDLE);return &storage.studio;}\n')
    with (fw/'wifi/vga.c').open('a') as f:
        f.write('\nuint32_t *studio_strip(void){return previous;}\nuint32_t *studio_frame(void){return &pixels[0][0];}\nunsigned studio_font(unsigned c,unsigned y){return glyph(c,y);}\n')
    with (fw/'CMakeLists.txt').open('a') as f:
        f.write('''
if(TARGET atari_sio_updater)
  target_sources(atari_sio_updater PRIVATE studio.c)
  pico_generate_pio_header(atari_sio_updater ${CMAKE_CURRENT_LIST_DIR}/svga.pio)
  target_include_directories(atari_sio_updater PRIVATE ${CMAKE_CURRENT_LIST_DIR})
  target_link_libraries(atari_sio_updater PRIVATE tinyusb_host)
  set_property(TARGET atari_sio_updater PROPERTY LINKER_LANGUAGE C)
endif()
''')
    import svga_stage
    svga_stage.install(fw,edit)
