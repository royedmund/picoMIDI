// VGAGM and the terminal have exclusive ownership of the VGA screen.
// Reuse the terminal comparison cache while mode 31 owns the framebuffer.
// Each row contains 80 screen codes followed by one RGB111 foreground.
// A third copy describes the pixels already on screen, even across swaps.
enum { GM_STRIDE=81, GM_BYTES=30*GM_STRIDE, GM_LUT=3*GM_BYTES/4+1 };
_Static_assert(sizeof previous >= (GM_LUT+256)*sizeof(uint32_t),"VGAGM cache");
static void pages_reset(void){
    memset(previous,0,3*GM_BYTES);
    memset((unsigned char *)previous+2*GM_BYTES,255,GM_BYTES);
    // Expand each glyph bit into the low bit of a 3-bit RGB field.
    // Multiplication by 0..7 colours all eight pixels without carries.
    for(unsigned i=0;i<256;i++)previous[GM_LUT+i]=encode8(0,i,1,0);
}
static void page_line(bool files,unsigned y,unsigned colour,const char *text){
    if(y>=30)return;
    unsigned char *p=(unsigned char *)previous+files*GM_BYTES+y*GM_STRIDE;
    unsigned x=0;
    while(x<80 && *text){
        unsigned c=(unsigned char)*text++;
        p[x++]=c==160?128:c>=32&&c<127?c-32:0;
    }
    memset(p+x,0,80-x);
    p[80]=rgb111(rgb_pin(colour&7));
}
static void page_present(bool files){
    unsigned char *src=(unsigned char *)previous+files*GM_BYTES;
    unsigned char *old=(unsigned char *)previous+2*GM_BYTES;
    for(unsigned y=0;y<30;y++,src+=GM_STRIDE,old+=GM_STRIDE){
        if(!memcmp(src,old,GM_STRIDE))continue;
        for(unsigned x=0;x<80;x++){
            unsigned c=src[x];
            if(c==old[x] && (!c||src[80]==old[80]))continue;
            for(unsigned k=0;k<16;k++){
                unsigned mask=c==128?255:c?glyph(c,k)&255:0;
                pixels[y*16+k][x]=previous[GM_LUT+mask]*src[80];
            }
        }
        memcpy(old,src,GM_STRIDE);
    }
}
