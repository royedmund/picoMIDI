; ca65. Invoke PICO_CALL with an address and a 16-bit auxiliary value.
; Consumes A/X/Y and the OS DCB. A=1 on success. Test BNE directly.
; Code and 130-byte buffer must be writable RAM outside the screen and DOS.
PICO_ID     = $49
PICO_DIN    = $55
PICO_RX     = $52
PICO_NET    = $71
PICO_VIDEO  = $74
PICO_DRAW   = $75
PICO_CLIP   = $76
PICO_EVENTS = $77
PICO_READ   = $40
PICO_WRITE  = $80
PICO_PANEL = $78
PD_GM = $e1
PD_DIN = $a1
; Copy the descriptor on every transaction. SIO overwrites DSTATS.
; The OS returns negative status on failure. CLD preserves that flag.
.macro PICO_TRANSFER descriptor
    .local copy
    ldx #11
copy:
    lda descriptor,x
    sta $300,x
    dex
    bpl copy
    jsr $e459
    cld
.endmacro
.macro PICO_CALL cmd,dir,buffer,size,aux,timeout
    .local desc,go
    jmp go
desc:
    .byte $6d,1,cmd,dir
    .word buffer,timeout,size,aux
go:
    PICO_TRANSFER desc
    lda $303
    cmp #1
.endmacro
.macro PICO_GFX buffer,action
    PICO_CALL PICO_VIDEO,PICO_READ,buffer,12,action,2
.endmacro
.macro PICO_SHAPE buffer,shape
    PICO_CALL PICO_DRAW,PICO_WRITE,buffer,84,shape,2
.endmacro
.macro PICO_MIDI buffer,action,generation
    PICO_CALL PICO_CLIP,PICO_READ,buffer,16,(action+256*generation),2
.endmacro
.macro PICO_LOAD buffer,page
    PICO_CALL PICO_EVENTS,PICO_WRITE,buffer,128,page,2
.endmacro
.macro PICO_INPUT buffer,action
    PICO_CALL PICO_RX,PICO_READ,buffer,64,action,2
.endmacro
.macro PICO_WIFI buffer,action,tag
    PICO_CALL PICO_NET,PICO_READ,buffer,48,(action+256*tag),6
.endmacro
