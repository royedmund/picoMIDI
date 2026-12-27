// Use the tested BW-DOS 0.7.41 driver unchanged. Read back local pad edges.
#include <stdio.h>
#include "pico/stdlib.h"
#include "vga.h"

static volatile uint32_t lines, frames, last_frame, period;
static void edge(uint pin, uint32_t events){
    (void)events;
    if(pin==15) lines++;
    else if(pin==14){
        uint32_t now=time_us_32();
        period=now-last_frame;
        last_frame=now;
        frames++;
    }
}

int main(void){
    stdio_init_all();
    sleep_ms(2000);
    if(!vga_start(30)){
        for(;;){
            printf("VGA741 start failed %02x\n",vga_failure());
            sleep_ms(1000);
        }
    }
    gpio_set_input_enabled(14,true);
    gpio_set_input_enabled(15,true);
    gpio_set_irq_enabled_with_callback(15,GPIO_IRQ_EDGE_FALL,true,edge);
    gpio_set_irq_enabled(14,GPIO_IRQ_EDGE_FALL,true);
    for(;;){
        uint32_t h=lines,v=frames,t=time_us_32();
        sleep_ms(1000);
        uint32_t elapsed=time_us_32()-t;
        unsigned hz=(uint64_t)(lines-h)*1000000/elapsed;
        unsigned count=frames-v;
        unsigned us=count>=2?period:0;
        printf("VGA741 | GP15 %u Hz | GP14 %u frames in %u ms | last frame %u us | %s\n",
               hz,count,(unsigned)(elapsed/1000),us,
               hz>=31000 && hz<=32000 && count>=58 && count<=62 &&
               us>=16400 && us<=17000 ? "LOCAL SYNC OK":"CHECK LOCAL SYNC");
    }
}
