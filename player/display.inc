// Same framebuffer as the native VGA applications, no extra scanout DMA.
static int din_owner;
void din_release(void){
    if(din_owner){vga_stop();din_owner=0;}
}
void din_show(unsigned row,const uint8_t *data,bool mirror){
    int wanted=mirror?1:2;
    if(din_owner!=wanted){
        din_release();
        if(!vga_start(31))return; // native display takes priority
        din_owner=wanted;
    }
    for(int i=0;i<40;i++){
        uint8_t code=data[i];
        if(!mirror)code=(code>=32&&code<127)?code-32:0;
        // Screen codes 64..95 are Atari graphics, not DEC graphics.
        else if((code&127)>=64&&(code&127)<96)code=(code&128)|14;
        cell(row+3,i+20,code,mirror?7:row==0?15:row==2?3:row==7?6:7);
    }
}
