static void sc_draw(Gui *g){
    text(12,4,7,"AXIOM 25    /    ROLAND SC-55                       LIVE   DIN");
    text(12,36,7,"Keys  CH 01    Program %03d       Pads  CH 10",1+s->program[0]);
    uiButton(g,(Hit){446,30,84,29,'T'},s->fb.learn?"Cancel":"Learn",3);
    uiButton(g,(Hit){538,30,90,29,'X'},"Panic",4);
    text(12,433,6,"%s",s->msg);
    if(s->fb.learn){
        int j=s->fb.learn-1;
        text(24,108,6,"MIDI LEARN    /    %02d of 16",j<8?j+1:j-5);
        if(j<8)text(24,168,7,"Turn B%d   /   %s",j+1,sc_names[j]);
        else text(24,168,7,"Strike C%d   /   %s",j,sc_kit[j-14]);
        text(24,224,7,"Use absolute CC knobs and note or momentary CC pads.");
        text(24,258,7,"Use distinct controls. T cancels. Finish to save on SD.");
        return;
    }
    for(int i=0;i<8;i++){
        int x=12+156*(i%4),y=i<4?151:70;
        int col=s->slider==i?3:7;
        text(x,y,col,"B%d %s",i+1,sc_names[i]);
        uiKnob(g,(Hit){x,y+19,46,46,SLIDER+i},s->controls[i],127);
        text(x+56,y+33,col,"%03d",s->controls[i]);
    }
    uiButton(g,(Hit){12,227,104,28,'O'},"Voice -",4);
    uiButton(g,(Hit){124,227,104,28,'P'},"Voice +",4);
    text(250,234,6,"1-8 select   < > adjust   O/P voice");
    text(12,272,6,"PERCUSSION    /    ASDF lower row    GHJK upper row");
    for(int i=0;i<8;i++){
        char name[20];
        snprintf(name,sizeof name,"C%d %s",14+i,sc_kit[i]);
        uiButton(g,(Hit){12+156*(i%4),i<4?359:304,148,47,"ASDFGHJK"[i]},
                 name,s->fb.pad==14+i?3:4);
    }
    text(12,458,7,"T Learn    X Panic    ESC Exit    Drag knobs up/down or use wheel");
}
