; VGAGM for BW-DOS. Try configuration plus activity before legacy
; meters and the original browser. VGA retains both cached pages.
.include "../sdk/pico.inc"
.segment "CODE"
.word $ffff,$4800,finish-1
.org $4800
start:
    jsr pd_run
    bcs old_vu
    rts
old_vu:
    lda #125                ; clear the text screen via the OS
    jsr put
    lda #'?'                ; initialise the solo player once
    sta command
    jmp poll
loop:
    lda #0
    sta command
    lda $02fc               ; CH = $ff while no key is waiting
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
    PICO_TRANSFER dcb
    bmi error
    lda command
    cmp #27
    bne check
    lda buf                 ; keep polling ESC until the MIDI core stops
    bne poll
    lda #125
    jmp put
check:
    lda buf
    cmp #'V'
    bne error
    lda buf+1
    cmp #'U'
    bne error
    lda #0
    sta probing
    jsr paint
    jmp loop
error:
    ; Only retry during startup. Reinitialising mid-song would reset routes.
    lda probing
    beq failed
    jmp fallback
failed:
    lda #'?'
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

; Four groups of four channels, with one blank column between groups.
; Patch the absolute indexed store operand from SAVMSC, avoiding OS
; zero-page scratch. Draw 22 rows top down followed by channel numbers.
paint:
    lda $58
    sta bar+1
    lda $59
    sta bar+2
    lda #22
    sta height
row:
    ldx #15
channel:
    ldy columns,x
    lda buf+2,x
    cmp height
    lda #0
    bcc bar
    lda #128                ; inverse space = filled meter
bar:
    sta $ffff,y
    dex
    bpl channel
    clc
    lda bar+1
    adc #40
    sta bar+1
    sta label+1
    lda bar+2
    adc #0
    sta bar+2
    sta label+2
    dec height
    bne row
    ldx #15
digits:
    ldy columns,x
    lda tens,x
    jsr label
    iny
    txa
    clc
    adc #17                 ; screen code for '1' + channel index
    cmp #26
    bcc units
    sbc #10
units:
    jsr label
    dex
    bpl digits
    rts
label:
    sta $ffff,y
    rts
columns: .byte 2,4,6,8,11,13,15,17,20,22,24,26,29,31,33,35
tens: .byte 16,16,16,16,16,16,16,16,16,17,17,17,17,17,17,17
height: .byte 0
dcb:
    .byte $6d,1,$78,$40
    .word buf,5,40
command: .byte 0
    .byte $e0
buf: .res 40,0
probing: .byte 1
; Firmware 0.9.6 rejects $E0. Retry with the original $C0..$D7 browser.
; Both paths share one BW-DOS load segment and one RUN address.
EMBED_ROWS = 1
fallback:
.scope old_client
.include "PICOMIDI.s"
.endscope
PD_SERVICE = PD_GM
.include "../sdk/panel.inc"
finish:
.word $2e0,$2e1,start
