// New commands after frame checksum validation, before legacy device handling.
din_boot_frame(frame[0],frame[1]);
if(frame[0]==MIDI_DEVICE && frame[1]==0x78){
    bool panel=frame[3]==PD_GM||frame[3]==PD_DIN;
    sleep_us(1000);
    if(((frame[3]&63)>=24 && !panel && frame[3]!=0xe0) || fw_busy() || sio_xfer_active() || pc_files_busy() ||
       piano_busy() || rx_lease() || mus_owner || gfx_active || sc55_busy(atomic_load(&sc55_state))){
        send_byte(0x4e);continue;
    }
    send_byte(0x41);sleep_us(1000);
    if(wifi_active)wifi_stop();
    if(!midi_start()){send_byte(0x45);continue;}
    uint64_t end=time_us_64()+750000;
    while(din_status()==DIN_WAIT && time_us_64()<end)sleep_ms(1);
    unsigned previous=din_status();
    if(previous==DIN_WAIT || previous==DIN_ERROR){send_byte(0x45);continue;}
    bool gm=(frame[3]&64)!=0;
    if(gm)gm_control(frame[2],previous==DIN_PLAYING);
    else din_control(frame[2],previous==DIN_PLAYING);
    if(previous!=DIN_PLAYING && din_playing()){
        if(!atomic_compare_exchange_strong(&din_state,&previous,DIN_PLAYING))mp_abort();
    }
    uint8_t data[PD_SIZE];
    if(panel){
        // The response size is fixed by AUX2, even while closing.
        if(frame[2]==27){
            bool waiting=previous==DIN_PLAYING;
            pd_init(data,frame[3],0,waiting?PD_STOPPING:PD_EXIT);
            if(!waiting&&gm)din_release();
        }else if(gm)gm_config(frame[2],data);
        else{
            static unsigned line_index;
            if(frame[2]=='?')line_index=0;
            uint8_t row[40];
            din_row(line_index,row);
            pd_init(data,PD_DIN,line_index,0);
            pd_text(data,(const char *)row,line_index==0);
            line_index=(line_index+1)%PD_ROWS;
        }
        send_byte(0x43);sleep_us(1000);
        send_bytes(data,PD_SIZE);send_byte(checksum(data,PD_SIZE));continue;
    }
    // AUX2 $E0 is an all-channel binary snapshot, outside the row range.
    if(gm&&frame[2]==27){
        memset(data,0,40);
        if(previous==DIN_PLAYING)data[0]=1;
        else din_release();
    }else if(frame[3]==0xe0)gm_vu(data);
    else if(gm)gm_row(frame[3]&63,data);
    else din_row(frame[3]&127,data);
    // Bit 7 selects native screen codes only in the GM bank. Keep ESC binary.
    if(gm && frame[3]!=0xe0 && (frame[3]&128) && frame[2]!=27){
        for(unsigned i=0;i<40;i++){
            unsigned c=data[i];
            data[i]=c<32?0:c<96?c-32:c;
        }
    }
    send_byte(0x43);sleep_us(1000);send_bytes(data,40);send_byte(checksum(data,40));continue;
}
if(frame[0]==MIDI_DEVICE && (frame[1]==0x71 || frame[1]==0x74 ||
   frame[1]==0x75 || midi_command(frame[1]))){
    // Native VGA acquisition releases the display. Keep it through TIMESYNC.
    if(din_status()!=DIN_PLAYING){din_control('X',0);din_legacy();}
}
