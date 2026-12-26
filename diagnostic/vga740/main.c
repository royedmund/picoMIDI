// Launch the original VGA8.COM mode without DOS, an SD card or SIO.
#include <stdio.h>
#include "pico/stdlib.h"
#include "vga.h"

int main(void){
    bool ok=vga_start(30);
    stdio_init_all();
    for(;;){
        if(ok) puts("VGA740 | original VGA8 mode 30 started | GP15 HS GP14 VS");
        else puts("VGA740 | vga_start failed");
        sleep_ms(1000);
    }
}
