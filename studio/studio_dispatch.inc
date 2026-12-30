// Bit 3 alternates on each new application call, so OS retries are idempotent.
unsigned studio_id=frame[3]&0xf7;
if(frame[0]==MIDI_DEVICE&&frame[1]==0x78&&((studio_id>=PD_EDITOR&&studio_id<=PD_DESK)||studio_id==PD_TRACK||studio_id==PD_FB)){
    sleep_us(1000);
    if(!studio_active()&&(frame[2]!='?'||fw_busy()||sio_xfer_active()||pc_files_busy()||
        piano_busy()||rx_lease()||mus_owner||gfx_active||sc55_busy(atomic_load(&sc55_state))||
        din_status()==DIN_PLAYING||mp_state()==MP_LOADING||mp_state()==MP_PLAYING)){
        send_byte(0x4e);continue;
    }
    send_byte(0x41);sleep_us(1000);
    if(!studio_active()){
        if(wifi_active)wifi_stop();
        midi_stop_request();
        if(!midi_wait_stopped()){send_byte(0x45);continue;}
    }
    uint8_t packet[PD_SIZE];
    if(!studio_request(frame[3],frame[2],packet)){send_byte(0x45);continue;}
    send_byte(0x43);sleep_us(1000);
    send_bytes(packet,PD_SIZE);
    send_byte(checksum(packet,PD_SIZE));
    continue;
}
if(studio_active()){continue;}
