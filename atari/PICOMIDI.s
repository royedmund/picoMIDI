; BW-DOS binary. One SIO read per row. AUX1 carries a key, AUX2 the row.
.segment "CODE"
.word $ffff,$4800,finish-1
.org $4800
start:
    lda #125
    jsr put
    lda #0
    sta row
.ifdef VGAGM
 .ifdef VGAMULTI
    lda #1
 .else
    lda #63
 .endif
    sta command
    jmp poll
.endif
loop:
    lda #0
    sta command
    lda $02fc
    cmp #255
    beq poll
    jsr readkey
    cmp #'a'
    bcc save
    cmp #'z'+1
    bcs save
    and #$df
save:
    sta command
poll:
.ifdef VGAGM
    lda row
    ora #192 ; GM row with native ANTIC codes from firmware 0.9.5
    sta auxrow
.endif
    ldx #11
copy:
    lda dcb,x
    sta $300,x
    dex
    bpl copy
    jsr $e459
    bmi error
    lda command
    cmp #27
.ifdef VGAGM
    bne normal
    lda buf
    beq done
    jmp poll
normal:
.else
    beq done
.endif
    lda $58
    sta store+1
    lda $59
    sta store+2
    ldx row
    beq ready
offset:
    clc
    lda store+1
    adc #40
    sta store+1
    bcc next
    inc store+2
next:
    dex
    bne offset
ready:
    ldx #0
write:
    lda buf,x
.ifndef VGAGM
    cmp #32
    bcc space
    cmp #96
    bcs lower
    sec
    sbc #32
    jmp store
space:
    lda #0
lower:
.endif
store:
    sta $ffff,x
    inx
    cpx #40
    bne write
    inc row
    lda row
    cmp #24
    bcc again
    lda #0
    sta row
again:
    jmp loop
error:
    lda #63
    jsr put
    rts
done:
    lda #125
put:
    ldx #0
    stx $348
    stx $349
    pha
    lda #11
    sta $342
    pla
    jmp $e456
readkey:
    lda $e425
    pha
    lda $e424
    pha
    rts
dcb:
    .byte $6d,1,$78,$40
    .word buf,5,40
command: .byte 0
.ifdef VGAGM
auxrow: .byte 0
.endif
row: .byte 0
buf: .res 40,0
finish:
.word $2e0,$2e1,start
