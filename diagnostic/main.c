#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "hardware/clocks.h"
#include "hardware/dma.h"
#include "hardware/pio.h"
#include "hardware/pio_instructions.h"
#include "pattern.h"

static uint32_t frame[COLS*LINES/4];
static const uint32_t *first=frame;
static void start_video(void){
    uint8_t *bytes=(uint8_t *)frame;
    for(unsigned y=0;y<LINES;y++)
        for(unsigned x=0;x<COLS;x++)bytes[y*COLS+x]=sample_at(x,y);

    // One PIO instruction, one atomic write for RGB and both sync signals.
    // 3.15 MHz * 8 pixels = 25.2 MHz. 100 words of 8 pixels per line.
    PIO p=pio0;
    uint sm=pio_claim_unused_sm(p,true);
    const uint16_t instruction=pio_encode_out(pio_pins,8);
    const struct pio_program program={.instructions=&instruction,.length=1,.origin=-1};
    uint off=pio_add_program(p,&program);
    pio_sm_config cfg=pio_get_default_sm_config();
    sm_config_set_wrap(&cfg,off,off);
    sm_config_set_out_pins(&cfg,10,8);
    sm_config_set_out_shift(&cfg,true,true,32);
    sm_config_set_fifo_join(&cfg,PIO_FIFO_JOIN_TX);
    sm_config_set_clkdiv(&cfg,(float)clock_get_hz(clk_sys)/3150000.0f);
    pio_sm_init(p,sm,off,&cfg);
    for(uint pin=10;pin<=15;pin++){
        if(pin==13)continue;
        pio_gpio_init(p,pin);
        gpio_set_input_enabled(pin,true);
        pio_sm_set_consecutive_pindirs(p,sm,pin,1,true);
    }
    int data=dma_claim_unused_channel(true),rewind_ch=dma_claim_unused_channel(true);
    dma_channel_config a=dma_channel_get_default_config(data);
    channel_config_set_dreq(&a,pio_get_dreq(p,sm,true));
    channel_config_set_chain_to(&a,rewind_ch);
    dma_channel_configure(data,&a,&p->txf[sm],frame,sizeof frame/4,false);
    dma_channel_config b=dma_channel_get_default_config(rewind_ch);
    channel_config_set_read_increment(&b,false);
    dma_channel_configure(rewind_ch,&b,&dma_hw->ch[data].al3_read_addr_trig,&first,1,false);
    dma_start_channel_mask(1u<<data);
    while(pio_sm_is_tx_fifo_empty(p,sm))tight_loop_contents();
    pio_sm_set_enabled(p,sm,true);
}

// Count transitions at the Pico pads, independent of the DMA buffer.
// This tests local timing only. No feedback from the monitor is available.
static volatile uint32_t hs,vs;
static void edges(uint pin,uint32_t events){
    if(pin==15)hs++;
    if(pin==14)vs++;
}
int main(void){
    start_video();
    gpio_set_irq_enabled_with_callback(15,GPIO_IRQ_EDGE_FALL,true,edges);
    gpio_set_irq_enabled(14,GPIO_IRQ_EDGE_FALL,true);
    stdio_init_all();
    // The Pico 2 W LED belongs to the CYW43. No network stack or connection.
    bool led=cyw43_arch_init()==0;
    for(;;){
        uint32_t h=hs,v=vs,t=time_us_32();
        sleep_ms(500);
        uint32_t elapsed=time_us_32()-t;
        h=(uint64_t)(hs-h)*1000000/elapsed;
        v=(uint64_t)(vs-v)*1000000/elapsed;
        bool ok=h>=31000&&h<=32000&&v>=57&&v<=63;
        printf("VGAONLY 1.0 | GP15 H %lu Hz | GP14 V %lu Hz | %s | LED %s\r\n",
            (unsigned long)h,(unsigned long)v,ok?"SYNC OK":"CHECK SYNC",led?"OK":"OFF");
        if(led){
            for(unsigned i=0;i<(ok?1u:3u);i++){
                cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN,1);
                sleep_ms(ok?500:85);
                cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN,0);
                if(!ok)sleep_ms(85);
            }
        }else sleep_ms(500);
    }
}
