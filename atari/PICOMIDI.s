; Use PD1 first. Only the legacy fallback requests rows by number.
.ifndef EMBED_ROWS
.include "../sdk/pico.inc"
.segment "CODE"
.word $ffff,$4800,finish-1
.org $4800
.endif
start:
.ifndef EMBED_ROWS
    jsr pd_run
    bcs old_din
    rts
old_din:
.endif
    lda #125
    jsr put
    lda #0
    sta row
.ifdef VGAGM
    sta page
    sta pending
    sta urgent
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
.ifdef VGAGM
    jsr schedule
.endif
poll:
.ifdef VGAGM
    lda row
    ora #192 ; GM row with native ANTIC codes from firmware 0.9.5
    sta auxrow
.endif
    PICO_TRANSFER dcb
.ifdef VGAGM
    bpl success
    jmp error
success:
.else
    bmi error
.endif
    lda command
    cmp #27
.ifdef VGAGM
    bne normal
    lda buf
    bne retryexit
    jmp done
retryexit:
    jmp poll
normal:
.else
    beq done
.endif
.ifdef VGAGM
    jsr address
    jmp ready
address:
.endif
    lda $58
    sta store+1
    lda $59
    sta store+2
    ldx row
    beq located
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
located:
.ifdef VGAGM
    rts
.endif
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
.ifdef VGAGM
    lda urgent
    beq regular
    jsr selection
    lda #0
    sta urgent
    jmp loop
regular:
    lda pending
    beq background
    lda #0
    sta pending
    lda follow
    sta row
    jmp loop
background:
    lda row
    cmp #2
    bne advancing
    lda #3
    sta resume
    jsr selection
    jmp loop
advancing:
.endif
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
.ifdef VGAGM
; Send each key just once. Read the authoritative item number in that
; same transaction. Continue the background sweep between keypresses.
schedule:
    ldx #9
match:
    cmp moves,x
    beq priority
    dex
    bpl match
    cmp #155
    beq folder
    cmp #13
    beq folder
    cmp #126
    beq folder
    cmp #8
    beq folder
    cmp #'L'
    beq folder
    cmp #127
    beq redraw
    cmp #'V'
    beq redraw
    cmp #'A'
    beq redraw
    rts
redraw:
    lda #0
    sta pending
    sta page
    sta row
    rts
folder:
    lda #0
    sta page
priority:
    lda row
    sta resume
    lda #1
    sta urgent
    lda #2
    sta row
    rts
moves: .byte 'B','F','+','-','<','>',28,29,30,31

; Native ANTIC row 2 contains " DIR ... ITEM 001/..." in file mode.
; On other views or an unfamiliar layout just resume normal polling.
selection:
    lda resume
    sta row
    lda buf+1
    cmp #36
    beq browser
    rts
browser:
    lda buf+29
    cmp #15
    bne fallback
    lda #0
    sta number
    ldx #26
digit:
    lda buf,x
    sec
    sbc #16
    cmp #10
    bcs fallback
    sta value
    lda number
    cmp #13
    bcs fallback
    asl a
    sta twice
    asl a
    asl a
    clc
    adc twice
    adc value
    sta number
    inx
    cpx #29
    bne digit
    lda number
    beq empty
    sec
    sbc #1
    ldx #1
divide:
    cmp #14
    bcc remainder
    sbc #14
    inx
    bne divide
remainder:
    clc
    adc #3
    sta target
    cpx page
    beq cached
    stx page
    lda urgent
    bne focus
    jmp clearlist
focus:
    lda #1
    sta pending
    sta follow
    lda target
    sta resume
    jmp clearlist
empty:
    lda urgent
    beq fallback
    lda #0
    sta page
    sta pending
    lda #3
    sta resume
    jmp clearlist
fallback:
    rts

; Reuse the displayed filenames. Flip bit 7 only on the old and new
; rows, and replace the first cell with an inverse arrow or a space.
cached:
    lda urgent
    beq fallback
    lda #3
    sta row
scan:
    jsr pointer
    ldx #0
    jsr getcell
    ldy row
    cpy target
    beq selected
    cmp #158
    bne skip
    lda #0
    beq change
selected:
    cmp #158
    beq skip
    ; A row not yet fetched after a page change has no name.
    ldx #8
    jsr getcell
    beq missing
    lda #158
    bne change
missing:
    lda pending
    bne scheduled
    lda resume
    sta follow
    lda #1
    sta pending
scheduled:
    sty resume
    jmp skip
change:
    ldx #0
    jsr putcell
    ldx #39
flip:
    jsr getcell
    eor #128
    jsr putcell
    dex
    bne flip
skip:
    inc row
    lda row
    cmp #17
    bcc scan
restore:
    lda resume
    sta row
    rts
clearlist:
    lda #3
    sta row
clearrow:
    jsr pointer
    ldx #39
    lda #0
wipe:
    jsr putcell
    dex
    bpl wipe
    inc row
    lda row
    cmp #17
    bcc clearrow
    bcs restore
pointer:
    jsr address
    lda store+1
    sta getcell+1
    sta putcell+1
    lda store+2
    sta getcell+2
    sta putcell+2
    rts
getcell:
    lda $ffff,x
    rts
putcell:
    sta $ffff,x
    rts
pending: .byte 0
follow: .byte 0
page: .byte 0
urgent: .byte 0
resume: .byte 0
target: .byte 0
number: .byte 0
twice: .byte 0
value: .byte 0
.endif
dcb:
    .byte $6d,1,$78,$40
    .word buf,5,40
command: .byte 0
.ifdef VGAGM
auxrow: .byte 0
.endif
row: .byte 0
buf: .res 40,0
.ifndef EMBED_ROWS
PD_SERVICE = PD_DIN
.include "../sdk/panel.inc"
.endif
finish:
.ifndef EMBED_ROWS
.word $2e0,$2e1,start
.endif
