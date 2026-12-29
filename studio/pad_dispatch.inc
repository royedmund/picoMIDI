// Existing applications retain their file, transport and approval logic.
if(!studio_active()&&frame[0]==MIDI_DEVICE&&frame[1]==0x78&&frame[3]==PD_PAD){
    sleep_us(1000);
    if(fw_busy()||sio_xfer_active()||pc_files_busy()){
        pad_close();send_byte(0x4e);continue;
    }
    send_byte(0x41);sleep_us(1000);
    uint8_t panel[PD_SIZE];
    if(mus_owner)mus_renew();
    if(gfx_active)gfx_renew();
    pad_reply(frame[2],panel);
    send_byte(0x43);sleep_us(1000);
    send_bytes(panel,PD_SIZE);send_byte(checksum(panel,PD_SIZE));continue;
}
pad_close();
