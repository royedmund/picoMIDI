; FBTEST.COM - plain Atari console and the existing MUS1 DIN clip service.
; No SysEx, device discovery, input echo, bank writes or VGA ownership.
.include "pico.inc"
.segment "CODE"
.word $ffff,$4800,finish-1
.org $4800
CH = $02fc
.macro show line
    lda #<line
    ldy #>line
    jsr print
.endmacro
start:
    cld
    lda #255
    sta CH
    show opening
    lda #1
    jsr command
    bcc :+
    jmp openfail
:
    ldx #70
    stx budget
waitready:
    lda reply+7
    cmp #1
    beq prepare
    cmp #3
    beq prepare
    dec budget
    beq openabort
    lda #0
    jsr command
    bcc waitready
openabort:
    jsr release
openfail:
    show noopen
    rts
; Mode 0 = single note, 1 = voice loop, 2 = all-channel note scan.
prepare:
    inc gen
    bne :+
    inc gen
:
    ldx #42
copy:
    lda phrase,x
    ldy mode
    cpy #1
    beq :+
    lda tone,x
:
    sta page,x
    dex
    bpl copy
    lda gen
    sta page+4
    ldx #10
route:
    lda page,x
    beq ready
    ora channel
    sta page,x
    txa
    clc
    adc #5
    tax
    cpx #43
    bcc route
ready:
    lda mode
    cmp #1
    bne :+
    lda voice
    sta page+11
:
    jsr display
    PICO_LOAD page,0
    beq :+
    jsr release
    show noload
    rts
:
    lda #2
    jsr command
    bcs bad
    lda #180
    sta budget
poll:
    lda CH
    ldx #255
    stx CH
    cmp #28
    beq quit
    cmp #62                       ; S begins the channel scan
    beq scan
    cmp #33                       ; SPACE repeats or selects a channel
    bne status
    lda mode
    cmp #2
    beq select
    lda repeat
    eor #1
    sta repeat
    jsr display
status:
    lda #0
    jsr command
    bcs bad
    lda reply+6
    cmp #4
    beq done
    dec budget
    bne poll
bad:
    jsr release
    show noplay
    rts
quit:
    jsr release
    bcs closefail
    show stopped
    rts
closefail:
    show noclose
    rts
scan:
    lda #2
    sta mode
    lda #0
    sta channel
    sta repeat
    sta voice
    beq cancel
select:
    lda #1
    sta mode
cancel:
    lda #3
    jsr command
    bcs bad
    lda #80
    sta budget
drain:
    lda #0
    jsr command
    bcs bad
    lda reply+6
    cmp #4
    beq restart
    dec budget
    bne drain
    beq bad
done:
    lda repeat
    bne restart
    lda mode
    beq first
    cmp #2
    beq advance
    inc voice
    lda voice
    cmp #48
    bcc restart
    lda #0
    sta voice
    beq restart
advance:
    inc channel
    lda channel
    and #15
    sta channel
    jmp restart
first:
    inc mode
restart:
    jmp prepare

release:
    lda #4
; Check that an SIO success is also a matching service reply.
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

display:
    lda channel
    ldx #0
    jsr digits
    lda voice
    ldx #1
    jsr digits
    show heading
    lda mode
    beq plain
    cmp #2
    beq scanning
    show slot
    jmp hints
plain:
    show current
hints:
    lda repeat
    beq auto
    show holding
    rts
auto:
    show cycling
    rts
scanning:
    show choose
    rts
digits:
    clc
    adc #1
    ldy #'0'
tens:
    cmp #10
    bcc units
    sbc #10
    iny
    bne tens
units:
    ora #'0'
    cpx #0
    bne voicenum
    sty chtext
    sta chtext+1
    rts
voicenum:
    sty voicetext
    sta voicetext+1
    rts
; CIO put record on the standard Atari E: device.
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
mode: .byte 0
channel: .byte 0
voice: .byte 0
repeat: .byte 0
gen: .byte 0
budget: .byte 0
reply: .res 16,0
; Five bytes per event. Absolute milliseconds, status, data1, data2.
tone:
    .byte 2,0
    .word 1450
    .byte 0,0,0,0
    .word 0
    .byte $90,60,88
    .word 980
    .byte $80,60,0
    .res 25,0
phrase:
    .byte 7,0
    .word 2300
    .byte 0,0,0,0
    .word 0
    .byte $c0,0,0
    .word 180
    .byte $90,60,88
    .word 590
    .byte $80,60,0
    .word 710
    .byte $90,64,88
    .word 1120
    .byte $80,64,0
    .word 1240
    .byte $90,67,88
    .word 1940
    .byte $80,67,0
page: .res 128,0
opening: .byte 125,"FB-01 / OPENING PICO MIDI OUT 1",$9b
heading: .byte 125,"FB-01   /   MIDI OUT 1   /   CH "
chtext: .byte "01",$9b
current: .byte "MIDDLE C ON THE CURRENT VOICE",$9b
slot: .byte "VOICE "
voicetext: .byte "01 / 48    CURRENT BANK    C E G",$9b
cycling: .byte "SPACE REPEAT    S SCAN    ESC EXIT",$9b
holding: .byte "SPACE RESUME    S SCAN    ESC EXIT",$9b
choose: .byte "SCAN   SPACE USE THIS CH   ESC EXIT",$9b
stopped: .byte "MIDI TEST STOPPED",$9b
noopen: .byte "PICO NOT READY - CLOSE WIFI / PLAYERS",$9b
noload: .byte "CLIP UPLOAD FAILED - CHECK SIO",$9b
noplay: .byte "PLAY OR STATUS FAILED - CHECK PICO",$9b
noclose: .byte "CLOSE FAILED - CHECK PICO",$9b
finish:
.word $2e0,$2e1,start
