; Toggle the isolated MIDI IN -> OUT 2 relay and print its new state.
.segment "CODE"
.word $ffff,$4800,finish-1
.org $4800
start:
    ldx #11
copy:
    lda dcb,x
    sta $300,x
    dex
    bpl copy
    jsr $e459
    bmi failed
    lda #$9b
    sta buf+39
    ldx #0
    lda #9
    sta $342
    lda #<buf
    sta $344
    lda #>buf
    sta $345
    lda #40
    sta $348
    stx $349
    jmp $e456
failed:
    rts
dcb:
    .byte $6d,1,$78,$40
    .word buf,5,40
    .byte 'T',128
buf: .res 40,0
finish:
.word $2e0,$2e1,start
