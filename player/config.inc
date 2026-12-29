// VGA remains the editor. Atari shows our current output policy, not
// a claim that every downstream device has acknowledged the settings.
static const char *gm_part(unsigned i){
    if(rack)return module_name[target[i]];
    if(rd.map&&i==9)return "RD-6";
    if(gaia&&synth&&dest[i]==synth)return "SYNTH";
    return dest[i]==10?"DRUMS":"PCM";
}
static const char *gm_program(unsigned i){
    return (!rack&&rd.map&&i==9)?"RD-6 drums":instrument(i);
}
void gm_config(unsigned key,U *out){
    static unsigned next,prior;
    static uint32_t urgent;
    static bool background,scanning;
    refresh_views();
    if(key=='?'||key==1){next=urgent=0;prior=cursor;background=false;}
    else if(key){
        // Give edits priority but reserve every second poll for the sweep.
        urgent|=(1u<<(4+cursor))|(1u<<(4+prior))|(1u<<20)|(1u<<22);
        if(strchr("AGCDSHUR",key))urgent|=7;
        prior=cursor;
    }
    // Identity replies can arrive without an accompanying key.
    if(scanning&&!searching)urgent|=7|(1u<<22);
    scanning=searching;
    unsigned y;
    if(urgent&&!background){
        y=__builtin_ctz(urgent);background=true;
    }else{
        y=next;next=(next+1)%PD_ROWS;background=false;
    }
    urgent&=~(1u<<y);
    pd_init(out,PD_GM,y,PD_ACTIVITY);
    char s[48];
    const char *name=searching?"SCANNING":device?device->name:"GENERAL MIDI";
    switch(y){
    case 0:snprintf(s,sizeof s," %-20.20s  %-4s   DIN OUT 1",name,rack?"RACK":"SOLO");break;
    case 1:
        if(searching)strcpy(s," WAITING FOR MIDI REPLY");
        else if(gaia)snprintf(s,sizeof s," %s   ID $%02X   SYNTH CH %02u",automatic?"AUTO":"MANUAL",unit,synth);
        else if(sc55)snprintf(s,sizeof s," SC-55   ID $%02X   PANEL %02u",unit,unit+1);
        else snprintf(s,sizeof s," %s   %.23s",automatic?"AUTO":"MANUAL",identity);
        break;
    case 2:snprintf(s,sizeof s," %.38s",device&&!searching?device->voices:"");break;
    case 3:strcpy(s," IN OUT PART    PC  INSTRUMENT  VELOCITY");break;
    case 20:if(!device&&searching){s[0]=0;break;}snprintf(s,sizeof s," CH %02u   %-7.7s   %.19s",cursor+1,gm_part(cursor),gm_program(cursor));break;
    case 21:
        if(rd_open)snprintf(s,sizeof s," RD-6  CH %02u  %u BPM  %s",rd.channel,rd.bpm,rd_external?"DIN CLOCK":"GRID");
        else snprintf(s,sizeof s," %-4s   %.32s",playing?"PLAY":"FILE",song);
        break;
    case 22:snprintf(s,sizeof s,"%.40s",message);break;
    case 23:strcpy(s," J/K SELECT   M MUTE   O ROUTE   W SAVE");break;
    default:{
        unsigned i=y-4;
        if(!device&&searching){s[0]=0;break;}
        bool off=muted&(1u<<i);
        unsigned d=(!rack&&rd.map&&i==9)?rd.channel:dest[i];
        char pc[5]="---";
        if(!(rack?target[i]==RD:rd.map&&i==9))
            snprintf(pc,sizeof pc,"%03u",patch[i]+1);
        // Reserve columns 32..39 for the local meter overlay.
        snprintf(s,sizeof s,"%c%02u %02u  %-7.7s %3s %-12.12s",cursor==i?'>':' ',i+1,d,
                 gm_part(i),pc,off?"[MUTED]":gm_program(i));
    }}
    pd_text(out,s,y==0||y==3||y==cursor+4);
    for(unsigned i=0;i<16;i++)out[PD_BARS+i]=(levels[i]+15)/16;
}
