; DINCheck. No input echo. Use OUT 1 -> IN on the picoMIDI carrier.
.include "pico.inc"
.segment "CODE"
.word $ffff,$4800,finish-1
.org $4800
CH=$2fc
.macro show line
 lda #<line
 ldy #>line
 jsr print
.endmacro
start:
 cld
 lda #255
 sta CH
 show header
 ; Read old FIFO events before testing, then surrender RX lease.
 lda #5
 sta budget
flush:
 jsr readrx
 bcc :+
 jmp badrx
:
 dec budget
 bne flush
 jsr release
 bcs rxfailed
 lda #1
 jsr command
 bcs txfailed
 lda #60
 sta budget
ready:
 lda reply+7
 cmp #1
 beq upload
 cmp #3
 beq upload
 dec budget
 beq txfailed
 lda #0
 jsr command
 bcc ready
 bcs txfailed
upload:
 lda #1
 sta gen
 PICO_LOAD page,0
 bne txfailed
 lda #2
 jsr command
 bcs txfailed
 lda #150
 sta budget
wait:
 lda #0
 jsr command
 bcs txfailed
 lda reply+6
 cmp #4
 beq done
 dec budget
 bne wait
txfailed:
 lda #4
 jsr command
 show txerr
 rts
rxfailed:
 jmp badrx
done:
 lda reply+10
 cmp #4
 bne txfailed
 lda #4
 jsr command
 bcs txfailed
 show finished
 lda #45
 sta budget
 ; The UART buffers 12 bytes during playback. Read parsed events
 ; after closing MUS1, since RXM and MUS1 cannot own DIN together.
collect:
 jsr readrx
 bcs badrx
 jsr inspect
 lda bad
 bne mismatch
 lda pos
 cmp #12
 beq passed
 dec budget
 bne collect
 lda pos
 bne mismatch
 show silent
 jmp monitor
mismatch:
 show wrong
 jmp monitor
passed:
 show success
monitor:
 show listen
loop:
 lda CH
 cmp #28
 beq exit
 jsr readrx
 bcs badrx
 jsr inspect
 jmp loop
exit:
 jsr release
 bcs badrx
 rts
badrx:
 jsr release
 show rxerr
 rts
release:
 PICO_INPUT rx,2
 bne fail
 beq validate
readrx:
 PICO_INPUT rx,1
 bne fail
validate:
 ldx #4
:
 lda rx,x
 cmp magic,x
 bne fail
 dex
 bpl :-
 lda rx+5
 and #6
 bne fail
 lda rx+6
 cmp #7
 rts
fail:
 sec
 rts
inspect:
 lda rx+6
 beq endrx
 ldx #21
next:
 stx save
 lda rx,x
 cmp #$80
 bcc skip
 cmp #$a0
 bcs skip
 jsr byte
 inx
 jsr byte
 inx
 jsr byte
 show line
skip:
 ldx save
 txa
 clc
 adc #8
 tax
 dec rx+6
 bne next
endrx:
 rts
byte:
 lda rx,x
 ldy pos
 cpy #12
 bcs formatted
 cmp expect,y
 beq match
 inc bad
match:
 inc pos
formatted:
 pha
 txa
 sec
 sbc save
 sta column
 asl
 adc column
 tay
 pla
 pha
 lsr
 lsr
 lsr
 lsr
 jsr digit
 iny
 pla
 and #15
digit:
 cmp #10
 bcc :+
 adc #6
:
 clc
 adc #'0'
 sta digits,y
 rts
command:
    sta desc+10
    ldx #0
    cmp #2
    bne :+
    ldx gen
:
    stx desc+11
    PICO_TRANSFER desc
    lda $303
    cmp #1
    bne error
    ldx #4
check:
    lda reply,x
    cmp signature,x
    bne error
    dex
    bpl check
    lda desc+10
    cmp #4
    bne :+
    lda reply+5
    beq ok
    bne error
:
    lda reply+5
    cmp #1
    bne error
    lda reply+6
    cmp #5
    bcs error
    lda desc+10
    cmp #1
    beq ok
    lda gen
    beq ok                         ; initial READY polls
    cmp reply+11
    bne error
    lda reply+6
    cmp #2
    bcc error
ok:
    clc
    rts
error:
    sec
    rts

print:
    sta $344
    sty $345
    ldx #0
    stx $349
    lda #120
    sta $348
    lda #9
    sta $342
    jsr $e456
    cld
    rts
desc: .byte $6d,1,PICO_CLIP,PICO_READ
    .word reply,2,16,0
signature: .byte "MUS1",1
magic: .byte "RXM!",1
reply: .res 16,0
rx: .res 64,0
budget: .byte 0
save: .byte 0
column: .byte 0
pos: .byte 0
bad: .byte 0
gen: .byte 0
page:
 .byte 4,0
 .word 1100
 .byte 1,0,0,0
 .word 0
 .byte $90,60,88
 .word 400
 .byte $80,60,0
 .word 540
 .byte $90,67,96
 .word 970
 .byte $80,67,0
 .res 100,0
expect: .byte $90,60,88,$80,60,0,$90,67,96,$80,67,0
header: .byte 125,"DINCHECK   PICO OUT 1 TO PICO IN",$9b
finished: .byte "PICO COMPLETED 4 EVENTS ON CH 1",$9b
line: .byte "RX "
digits: .byte "00 00 00",$9b
silent: .byte "NO RETURN - CHECK CABLE AND LINKS",$9b
wrong: .byte "PARTIAL OR DIFFERENT NOTES",$9b
success: .byte "PASS - BOTH NOTES AND RELEASES",$9b
listen: .byte "LISTENING FOR NOTES     ESC QUITS",$9b
rxerr: .byte "PICO RX OR SIO ERROR",$9b
txerr: .byte "PICO PLAYBACK OR SIO ERROR",$9b
finish:
.word $2e0,$2e1,start
