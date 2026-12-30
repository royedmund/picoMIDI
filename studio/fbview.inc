// Show the controller as seen from the bench, upper row first.
static void fb_prompt(char *line){
    int i=s->fb.learn-1;
    if(i<8)snprintf(line,40,"Turn B%d",1+i);
    else if(i<14)snprintf(line,40,"Press %s",fb_buttons[i-8]);
    else snprintf(line,40,"Strike pad C%d",i);
}
static void fb_draw(Gui *g){
    text(12,4,7,"AXFB01    /    LIVE                       AXIOM 25  >  YAMAHA FB-01");
    text(12,35,7,"Keys   CH %d        Pads   CH 2-5        Map   %s",s->fb.part+1,s->fb.loaded?"SD":"Local");
    text(12,438,6,"%s",s->msg);
    text(12,460,7,"T Learn    G Kit    Y LCD %s    X Panic    ESC Exit",s->fb.lcd?"on":"off");
    text(12,66,6,"AXIOM 25  >  FB-01    PART %d   /   %s",s->fb.part+1,fb_pages[s->fb.page]);
    uiButton(g,(Hit){462,61,80,25,'T'},s->fb.learn?"Cancel":"Learn",3);
    uiButton(g,(Hit){548,61,82,25,'G'},s->confirm=='G'?"Confirm":"Kit",4);
    if(s->fb.learn){
        char prompt[40];fb_prompt(prompt);
        text(24,148,6,"MIDI LEARN   /   %02d of 22",s->fb.learn);
        text(24,190,7,"%s",prompt);
        text(24,236,3,"CC knobs / CC or MMC buttons / note or CC pads");
        text(24,270,7,"T cancels. Completed maps auto-save to SD.");
        return;
    }
    for(int i=0;i<8;i++){
        int x=12+156*(i%4),y=i<4?172:99;
        int c=i==s->slider?3:6;
        char v[8];fb_value(v,i);
        text(x,y,c,"B%d %-10s %3s",i+1,fb_fields[s->fb.page][i].name,v);
        uiSlider(g,(Hit){x,y+24,139,17,SLIDER+i},
            fb_raw(i),127,c);
    }
    const char *names[]={"Page","Voice -","Voice +","Panic","Part -","Part +"};
    for(int i=0;i<6;i++)uiButton(g,(Hit){12+104*i,235,98,26,fb_keys[i]},names[i],4);
    text(12,279,6,"PERCUSSION   /   C14 - C21                 High and low pairs");
    const char *kit[]={"ElectDr","Snare","Tom","Cymbal"};
    for(int i=0;i<8;i++){
        int x=12+156*(i%4),y=i<4?353:308;
        box(g,x,y,144,37,s->fb.pad==14+i?3:4);
        text(x+6,y+10,s->fb.pad==14+i?0:7,"C%d %-7s %s",14+i,kit[i%4],i<4?"LO":"HI");
    }
    text(12,403,7,"1-8 select   < > adjust     K page     O/P voice     B/C part");
}
// PD1 overlays all sixteen output-channel peaks on every Atari poll.
// Channel labels are static. No controller menus or file information.
static void fb_panel(uint8_t *p,int r){
    char t[41]={0};
    if(!r)strcpy(t,"          MIDI OUT 1   /   LIVE");
    if(r==2)strcpy(t," CH     ROUTE                   VELOCITY");
    if(r>=4&&r<20){
        int ch=r-4;
        static const char *const route[]={"Keyboard","Electric drum","Snare","Tom","Cymbal"};
        snprintf(t,sizeof t," %02d     %s",ch+1,ch<5?route[ch]:"-");
    }
    pd_init(p,PD_FB,r,PD_ACTIVITY);pd_text(p,t,!r);
    for(int i=0;i<16;i++){
        p[PD_BARS+i]=s->bars[i];
        if(s->bars[i])s->bars[i]--;
    }
}
