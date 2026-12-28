/* Extra Universal Identity profiles. Parsed from a bounded text file at scan
 * time. SD data never supplies pointers, auto-transmitted bytes or code. */
#include <stdlib.h>
#define BUILT ((int)(sizeof profiles/sizeof *profiles))
#define EXTRA 3
#define LIMIT (BUILT+EXTRA)
typedef struct {
    Profile p;
    char text[448];
} Local;
static Local local[EXTRA];
static int extras;
#define N (BUILT+extras)
static const Profile *profile_at(int i){
    return i<BUILT?profiles+i:&local[i-BUILT].p;
}
static int load_path(const char *,const U *,int,U);
static int load_local(const U *key,int len,U id){
    if(extras==EXTRA)return -1;
    char path[40];
    int pos=snprintf(path,sizeof path,"0:/PROFILES/");
    for(int i=0;i<len;i++){
        if(i==len-4)path[pos++]='/';
        pos+=snprintf(path+pos,sizeof path-pos,"%02X",key[i]);
    }
    strcpy(path+pos,".CFG");
    return load_path(path,key,len,id);
}
static int load_path(const char *path,const U *key,int len,U id){
    if(extras==EXTRA)return -1;
    Local *l=local+extras;
    memset(l,0,sizeof *l);
    if(!read_cfg(path,l->text,sizeof l->text))return -1;
    char *field[8],*s=l->text;
    for(int i=0;i<8;i++){
        field[i]=s;
        char *end=strpbrk(s,"\r\n");
        if(!end && i<7)return -1;
        if(end){char sep=*end;*end=0;s=end+1;if(sep=='\r'&&*s=='\n')s++;}
        if(!*field[i] || strlen(field[i])>150)return -1;
    }
    Profile *p=&l->p;
    p->name=field[0];p->role=field[1];p->voices=field[2];p->controls=field[3];p->sysex=field[4];
    if(strlen(p->name)>20 || (strcmp(p->role,"controller") && strcmp(p->role,"module")
       && strcmp(p->role,"synth+keyboard") && strcmp(p->role,"drums")))return -1;
    char *end;
    unsigned long mask=strtoul(field[5],&end,16);
    if(*end||mask>65535||(!strcmp(p->role,"controller")&&mask))return -1;
    p->mask=mask;p->priority=60;
    unsigned long ch=strtoul(field[6],&end,10);
    if(*end||ch>16)return -1;
    p->channel=ch;
    for(int i=0;i<128;i++)p->notes[i]=p->programs[i]=i;
    if(strcmp(field[7],"-")){
        Packet *f=&p->actions[0].frames[0];
        for(char *t=strtok(field[7]," ");t;t=strtok(NULL," ")){
            if(f->n>=32)return -1;
            unsigned long b=id;
            if(strcmp(t,"id")){
                b=strtoul(t,&end,16);
                if(*end||b>255)return -1;
            }
            f->b[f->n++]=(U)b;
        }
        if(f->n<3||f->b[0]!=240||f->b[f->n-1]!=247)return -1;
        for(int j=1;j<f->n-1;j++)if(f->b[j]>127)return -1;
        p->actions[0].name="SD SYSEX";p->count=1;
    }
    p->len=len;memcpy(p->key,key,len);
    int slot=N;
    extras++;
    return slot;
}
