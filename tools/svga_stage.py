"""Adapt the existing PIO2 and chained DMA scanout in the build tree."""
def install(fw,edit):
    v=fw/'wifi/vga.c'
    edit(v,'static uint32_t pixels[480][80],syncs[525];','''// The Axiom codec is synchronous on core 0. Studio rejects other
// requests until core 1 relinquishes VGA and restores normal operation.
#include "keypad.h"
static union {
    struct { uint32_t rows[480][80]; union {uint8_t codec[65536]; uiKeypad keypad;}; } vga;
    uint32_t svga[600][80];
} screen_ram;
#define pixels screen_ram.vga.rows
uint8_t *studio_codec(void){return screen_ram.vga.codec;}
static uint32_t syncs[628];''')
    edit(fw/'axiom_files.c','static uint8_t bytes[AXSMF_MAX];','''extern uint8_t *studio_codec(void);
_Static_assert(AXSMF_MAX==65536,"VGA workspace size");
#define bytes (*(uint8_t (*)[AXSMF_MAX])studio_codec())''')
    edit(v,'    for(unsigned y=0;y<525;y++){','''    if(cmd==0x53564741u){
        memset(screen_ram.svga,0,sizeof screen_ram.svga);
        for(unsigned y=0;y<628;y++){
            unsigned vs=y>=601&&y<605;
            syncs[y]=vs|((vs|2)<<2)|(vs<<4)|((y<600?1u:0u)<<6);
        }
        return;
    }
    for(unsigned y=0;y<525;y++){''')
    edit(v,'#include "termvideo.pio.h"','''#include "termvideo.pio.h"
#include "svga.pio.h"
static bool studio_wide;
static const pio_program_t *sync_program(void){
    return studio_wide?&studio_sync_program:&term_sync_program;
}''')
    for old in ['pio_remove_program(pio2,&term_sync_program,off[0])',
                'pio_can_add_program(pio2,&term_sync_program)',
                'pio_add_program(pio2,&term_sync_program)']:
        edit(v,old,old.replace('&term_sync_program','sync_program()'))
    edit(v,'if(clock_get_hz(clk_sys)<50350000)', '''studio_wide=cmd==0x53564741u;
    first[1]=studio_wide?&screen_ram.svga[0][0]:&pixels[0][0];
    if(clock_get_hz(clk_sys)<(studio_wide?80000000u:50350000u))''')
    edit(v,':term_sync_program_get_default_config(off[i]);',
         ':studio_wide?studio_sync_program_get_default_config(off[i]):term_sync_program_get_default_config(off[i]);')
    edit(v,'true,true,i?24:7','true,true,i?(studio_wide?30:24):7')
    edit(v,'/50350000.0f','/(studio_wide?80000000.0f:50350000.0f)')
    edit(v,'sm[1],639','sm[1],studio_wide?799:639')
    edit(v,'stream(0,525);stream(1,480*80);','stream(0,studio_wide?628:525);stream(1,(studio_wide?600:480)*80);')
    with v.open('a') as f:
        f.write('''
#ifndef HOST_VIDEO
uiKeypad *pad_memory(void){return &screen_ram.vga.keypad;}
void pad_release(void){vga_stop();}
uint32_t *pad_frame(bool *borrowed){
    *borrowed=!active;
    if(!active&&!vga_start(31))return NULL;
    return studio_wide?NULL:&pixels[0][0];
}
uint32_t *studio_switch(bool high){
    din_release();
    if(!vga_start(high?0x53564741u:31))return NULL;
    din_owner=DIN_GM;
    return high?&screen_ram.svga[0][0]:&pixels[0][0];
}
#endif
''')
