// Show the controller as seen from the bench, upper row first.
static void fb_prompt(char *line){
    int i=s->fb.learn-1;
    if(i<8)snprintf(line,40,"Turn B%d",1+i);
    else if(i<14)snprintf(line,40,"Press %s",fb_buttons[i-8]);
    else snprintf(line,40,"Strike pad C%d",i);
}
static void fb_draw(Gui *g){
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
            (!i&&!s->fb.page)?s->fb.part*127/7:fb_raw(i),127,c);
    }
    const char *names[]={"Part -","Part +","Page -","Page +","Voice -","Voice +"};
    for(int i=0;i<6;i++)uiButton(g,(Hit){12+104*i,235,98,26,"BCJKOP"[i]},names[i],4);
    text(12,279,6,"PADS   /   %s     CH 2-5     Last pitch %d",s->fb.kit?"Kit sent":"External setup",s->lastnote);
    const char *kit[]={"ElectDr","Snare","Tom","Cymbal"};
    for(int i=0;i<8;i++){
        int x=12+156*(i%4),y=i<4?353:308;
        box(g,x,y,144,37,s->fb.pad==14+i?3:4);
        text(x+6,y+10,s->fb.pad==14+i?0:7,"C%d %-7s %s",14+i,kit[i%4],i<4?"LO":"HI");
    }
    text(12,403,7,"1-8 select   < > adjust     -- unknown    System channel 1");
}
static void fb_panel(uint8_t *p,int r){
    char t[48]={0};
    if(!r)snprintf(t,sizeof t," AXFB01   /   AXIOM 25   /   %s",state());
    if(r==1)snprintf(t,sizeof t," SD %.12s %s  %d events",s->name,s->changed?"*":"",song()->n);
    if(r==2)snprintf(t,sizeof t," Part %d   %s   Loop %s",s->fb.part+1,fb_pages[s->fb.page],s->loop?"on":"off");
    if(r==3&&s->fb.learn)fb_prompt(t);
    if(r>=4&&r<12){
        int i=r-4;char v[8];fb_value(v,i);
        snprintf(t,sizeof t," B%d  %-12s %4s",i+1,fb_fields[s->fb.page][i].name,v);
    }
    if(r==13)strcpy(t," C18-21  Elec  Snare  Tom  Cymbal  HI");
    if(r==14)strcpy(t," C14-17  Elec  Snare  Tom  Cymbal  LO");
    if(r==16)snprintf(t,sizeof t," Last pad %d    Last pitch %d",s->fb.pad,s->lastnote);
    if(r==20)snprintf(t,sizeof t," %.38s",s->msg);
    if(r==21)strcpy(t," B/C part  J/K page  O/P voice  G kit");
    if(r==22)strcpy(t," T learn  1-8 select  < > set  W save");
    if(r==23)strcpy(t," R rec  SPACE play  X stop  ESC exit");
    pd_init(p,PD_FB,r,PD_ACTIVITY);pd_text(p,t,!r||r==4+s->slider);
    for(int i=0;i<8;i++){p[48+i]=s->bars[i];if(s->bars[i])s->bars[i]--;}
}
