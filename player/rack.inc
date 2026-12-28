// One DIN bus. The target chooses translation, the output channel chooses
// the actual receiver. These numeric codes form part of the SD file format.
enum {BASE,SC,EMT,RD,FB,GAIA,TARGETS};
static const char *const module_name[]={"PROFILE","SC-55","EMT-10","RD-6","FB-01","GAIA"};
static const char *const catalog_name[]={"","ROLAND SC-55","YAMAHA EMT-10","BEHRINGER RD-6","YAMAHA FB-01","ROLAND GAIA SH-01"};
static const Profile *module[TARGETS];
static U target[16];
static bool rack,repeat,skip_bad;
static void bind_modules(void){
    for(int j=1;j<TARGETS;j++)
        for(int k=0;k<BUILT;k++)
            if(!strcmp(profiles[k].name,catalog_name[j]))module[j]=profiles+k;
}
static void assign(unsigned ch,unsigned kind){
    const Profile *p=kind?module[kind]:device;
    target[ch]=kind;
    dest[ch]=(kind!=GAIA&&p&&p->channel)?p->channel:ch+1;
}
static void split(void){
    for(unsigned i=0;i<16;i++)assign(i,i==0?EMT:i==9?RD:SC);
    report("SPLIT / ISOLATE CH 1 AND 10 ON SC55");
}
static bool translate(unsigned ch,unsigned op,U *a){
    const Profile *p=module[target[ch]];
    if(!p)return true;
    if(op==192){
        if(target[ch]==RD)return false;
        *a=p->programs[*a&127];
    }else if(op<=160)*a=p->notes[*a&127];
    return *a<128;
}
static bool collision(void){
    for(unsigned i=0;i<16;i++)if(!(muted>>i&1))
        for(unsigned j=0;j<i;j++)
            if(!(muted>>j&1)&&dest[i]==dest[j])return true;
    return false;
}
// Separate rotating files per primary identity. Never change solo .A/.B.
typedef struct {
    U signature[4],seq,id,rx,flags,map[16],which[16],off[2],rev[4],crc;
} RackFile;
static int rack_bank;
static U rack_seq;
static U rack_crc(const RackFile *r){
    U crc=0;
    for(unsigned i=0;i<sizeof(*r)-1;i++){
        crc^=((const U*)r)[i];
        for(int j=0;j<8;j++)crc=(U)((crc<<1)^((crc&128)?7:0));
    }
    return crc;
}
static bool rack_read(int bank,RackFile *r){
    static FIL f;char path[56];UINT n=0;
    snprintf(path,sizeof path,"%s.M%d",root,bank);
    if(f_open(&f,path,FA_READ)!=FR_OK)return false;
    bool ok=f_size(&f)==sizeof *r&&f_read(&f,r,sizeof *r,&n)==FR_OK&&n==sizeof *r;
    if(f_close(&f)!=FR_OK||!ok||memcmp(r->signature,"MUL1",4)||r->id>126||
       r->rx>16||r->flags>3||r->crc!=rack_crc(r))return false;
    for(int i=0;i<16;i++)if(r->which[i]>=TARGETS||!r->map[i]||r->map[i]>16)return false;
    return true;
}
static bool rack_load(void){
    RackFile a,b;
    bool x=rack_read(0,&a),y=rack_read(1,&b);
    rack_bank=-1;rack_seq=0;repeat=skip_bad=false;
    memset(target,0,16);bind_modules();
    if(!x&&!y)return false;
    rack_bank=y&&(!x||(U)(b.seq-a.seq)<128);
    RackFile *r=rack_bank?&b:&a;
    rack_seq=r->seq;synth=r->rx;muted=r->off[0]+256u*r->off[1];
    repeat=r->flags&1;skip_bad=r->flags&2;
    if(!automatic){unit=r->id;memcpy(revision,r->rev,4);}
    memcpy(dest,r->map,16);memcpy(target,r->which,16);
    return true;
}
static bool rack_save(void){
    RackFile r={0},v;
    memcpy(r.signature,"MUL1",4);r.id=unit;r.rx=synth;r.seq=rack_seq+1;
    r.flags=repeat+2*skip_bad;
    r.off[0]=muted;r.off[1]=muted>>8;
    memcpy(r.map,dest,16);memcpy(r.which,target,16);memcpy(r.rev,revision,4);
    r.crc=rack_crc(&r);
    int bank=rack_bank==0?1:0;
    char path[56];snprintf(path,sizeof path,"%s.M%d",root,bank);
    if(!write_file(path,&r,sizeof r,false)||!rack_read(bank,&v)||memcmp(&r,&v,sizeof r))return false;
    rack_bank=bank;rack_seq=r.seq;return true;
}
