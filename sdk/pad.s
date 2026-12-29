; Optional VGA keyboard. Only enter from foreground CH checks.
; Return A and N/Z as LDA CH would. Leave X,Y,DCB and other flags alone.
.include "pico.inc"
.segment "CODE"
.org PAD_ADDR
pad_read:
    php
    lda $d01f
    and #7
    cmp #3                      ; OPTION alone, active low
    beq pressed
    lda #0
    sta latch
plain:
    plp
    lda $02fc
    rts
pressed:
    lda latch
    bne plain
    lda $02fc
    cmp #255
    bne plain
    lda #1
    sta latch
    txa
    pha
    tya
    pha
    ldx #11
save:
    lda $300,x
    sta old,x
    dex
    bpl save
    lda #APP_ID
    sta aux
poll:
    jsr request
    bmi leave
    lda $02fc
    cmp #255
    bne close
    ldx #3
check:
    lda reply,x
    cmp signature,x
    bne close
    dex
    bpl check
    lda reply+4
    bne close
    lda reply+5
    beq poll
    cmp #4
    bne close
    lda reply+6
    cmp #64
    bcs close
    eor reply+7
    cmp #255
    bne close
    lda reply+6
    sta $02fc
close:
    lda #0
    sta aux
    jsr request
leave:
    ldx #11
restore:
    lda old,x
    sta $300,x
    dex
    bpl restore
    pla
    tay
    pla
    tax
    jmp plain
request:
    PICO_TRANSFER descriptor
    rts
signature: .byte "PD",1,PD_PAD
descriptor: .byte $6d,1,PICO_PANEL,PICO_READ
    .word reply,3,64
aux: .byte 0,PD_PAD
latch: .byte 0
old: .res 12,0
reply: .res 64,0
.assert * <= PAD_ADDR+512, error, "pad workspace"
