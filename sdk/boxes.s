; Atari DOS binary, ca65 + ld65 -t none. Pico draws a cyan frame.
.include "pico.inc"
.segment "CODE"
.word $ffff,$4800,finish-1
.org $4800
start:
    PICO_CALL PICO_ID,PICO_READ,buf,8,0,2
    beq open
    rts
open:
    PICO_GFX buf,1
    beq draw
    rts
draw:
    PICO_SHAPE rect,3
    bne close
    lda #255
    sta $2fc
waitkey:
    cmp $2fc
    beq waitkey
    sta $2fc
close:
    PICO_GFX buf,2
    rts
rect: .word 20,20,619,459
      .byte $a0
      .res 75,0
buf:  .res 130,0
finish:
.word $2e0,$2e1,start
