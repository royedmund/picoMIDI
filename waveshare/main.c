#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include "hardware/pio.h"
#include "hardware/sync.h"
#include "bars.pio.h"
#include "raster.h"

// This dedicated bench generator has one job. Feed from SRAM, no DMA or interrupts.
static void __not_in_flash_func(feed)(void) {
    for(;;)
        for(unsigned y=0;y<ROWS;y++)
            for(unsigned i=0;i<WORDS;i++)
                pio_sm_put_blocking(pio0,0,raster[y][i]);
}

int main(void) {
    set_sys_clock_khz(126000,true);
    draw();
    uint offset=pio_add_program(pio0,&bars_program);
    pio_sm_config cfg=bars_program_get_default_config(offset);
    sm_config_set_out_pins(&cfg,10,6);
    sm_config_set_out_shift(&cfg,true,true,32);
    sm_config_set_fifo_join(&cfg,PIO_FIFO_JOIN_TX);
    pio_sm_init(pio0,0,offset,&cfg);
    for(unsigned pin=10;pin<=15;pin++){
        if(pin==13) continue;
        pio_gpio_init(pio0,pin);
        gpio_set_drive_strength(pin,pin<=12?GPIO_DRIVE_STRENGTH_8MA:GPIO_DRIVE_STRENGTH_4MA);
        pio_sm_set_consecutive_pindirs(pio0,0,pin,1,true);
    }
    save_and_disable_interrupts();
    pio_sm_set_enabled(pio0,0,true);
    feed();
}
