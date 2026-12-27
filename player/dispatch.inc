// New commands after frame checksum validation, before legacy device handling.
din_boot_frame(frame[0],frame[1]);
if(frame[0]==MIDI_DEVICE && frame[1]==0x79){
    uint8_t data[40];
    sleep_us(1000);
    if(frame[2]>=24 || frame[3] || !gpio_get(CMD_PIN)){send_byte(0x4e);continue;}
    send_byte(0x41);
    uint64_t end=time_us_64()+250000;
    unsigned j=0;
    for(;j<=40;j++){
        while(!uart_is_readable(PORT)&&gpio_get(CMD_PIN)&&time_us_64()<end)tight_loop_contents();
        if(!gpio_get(CMD_PIN)||!uart_is_readable(PORT))break;
        uint32_t v=uart_get_hw(PORT)->dr;
        if(v&0xf00){uart_get_hw(PORT)->rsr=0;break;}
        if(j==40){if((uint8_t)v!=checksum(data,40))break;}
        else data[j]=(uint8_t)v;
    }
    sleep_us(1000);
    if(j!=41){if(gpio_get(CMD_PIN))send_byte(0x4e);continue;}
    send_byte(0x41);
    din_show(frame[2],data,true);
    sleep_us(1000);send_byte(0x43);continue;
}
if(frame[0]==MIDI_DEVICE && frame[1]==0x78){
    sleep_us(1000);
    if((frame[3]&127)>=24 || fw_busy() || sio_xfer_active() || pc_files_busy() ||
       piano_busy() || rx_lease() || mus_owner || gfx_active || sc55_busy(atomic_load(&sc55_state))){
        send_byte(0x4e);continue;
    }
    send_byte(0x41);sleep_us(1000);
    if(wifi_active)wifi_stop();
    if(!midi_start()){send_byte(0x45);continue;}
    uint64_t end=time_us_64()+750000;
    while(usb_status()==USB_WAIT && time_us_64()<end)sleep_ms(1);
    unsigned previous=usb_status();
    if(previous==USB_WAIT || previous==USB_ERROR){send_byte(0x45);continue;}
    din_control(frame[2],previous==USB_PLAYING);
    if(previous!=USB_PLAYING && din_playing()){
        if(!atomic_compare_exchange_strong(&usb_state,&previous,USB_PLAYING))mp_abort();
    }
    uint8_t data[40];
    din_row(frame[3]&127,data);
    if(frame[2]==27)din_release();
    else if(!(frame[3]&128))din_show(frame[3],data,false);
    send_byte(0x43);sleep_us(1000);send_bytes(data,40);send_byte(checksum(data,40));continue;
}
if(frame[0]==MIDI_DEVICE && (frame[1]==0x71 || frame[1]==0x74 ||
   frame[1]==0x75 || midi_command(frame[1]))){
    // Native VGA acquisition releases the display. Keep it through TIMESYNC.
    if(usb_status()!=USB_PLAYING){din_control('X',0);din_legacy();}
}
