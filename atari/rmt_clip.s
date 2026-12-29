; Foreground extension to the pinned editor. Return auditions the visible
; 16 rows on DIN channels 1..4. No zero page, interrupts or direct UART.
.include "pico.inc"
.segment "CODE"
.org $5000
pattern = $43ea
row = $43eb
ch = $02fc
pages = $5800
readkey:
    jsr $3800               ; SDK keyboard / OPTION panel
    cmp #12
    beq preview
    rts
preview:
    lda #255
    sta ch
    jsr compile
    bcc :+
    jmp dense
:
    lda count
    bne :+
    jmp empty
:
    lda #1
    jsr control
    bcs failed
    lda #0
    sta upload+10
    sta upload+4
    lda #>pages
    sta upload+5
next:
    PICO_TRANSFER upload
    bmi failed
    lda $303
    cmp #1
    bne failed
    inc upload+10
    lda upload+10
    cmp blocks
    beq play
    lda upload+4
    eor #128
    sta upload+4
    bne next
    inc upload+5
    jmp next
play:
    lda #2
    jsr control
    bcs failed
    ldx #0
    stx polls
poll:
    lda ch
    cmp #28
    beq finish
    inc polls
    beq failed
    lda #0
    jsr control
    bcs failed
    lda reply+6
    cmp #4
    beq finish
    cmp #2
    beq poll
    cmp #3
    beq poll
failed:
    jsr release
error:
    ldx #8
    bne display
finish:
    jsr release
    bcs error
    ldx #0
    beq display
dense:
    ldx #16
    bne display
empty:
    ldx #24
display:
    ldy #0
print:
    lda messages,x
    sec
    sbc #32
    sta $8042,y
    inx
    iny
    cpy #8
    bne print
    lda #255
    sta ch
    rts
release:
    lda #4
control:
    sta request+10
    ldx #0
    cmp #2
    bne setgen
    ldx generation
setgen:
    stx request+11
    PICO_TRANSFER request
    bmi bad
    lda $303
    cmp #1
    bne bad
    ldx #4
check:
    lda reply,x
    cmp magic,x
    bne bad
    dex
    bpl check
    lda request+10
    cmp #4
    beq closed
    lda reply+5
    cmp #1
    bne bad
    lda request+10
    cmp #1
    beq ok
    lda reply+11
    cmp generation
    bne bad
ok: clc
    rts
closed:
    lda reply+5
    beq ok
bad:sec
    rts
magic: .byte "MUS1",1
messages: .byte "RET PLAY","DIN ERR ","TOO FULL","NO NOTES"
request: .byte $6d,1,PICO_CLIP,PICO_READ
    .word reply,2,16,0
upload: .byte $6d,1,PICO_EVENTS,PICO_WRITE
    .word pages,2,128,0
reply: .res 16,0
polls: .byte 0
generation: .byte 0
count: .byte 0
blocks: .byte 0
program: .res 4,0
tick: .word 0
status: .byte 0
pitch: .byte 0
velocity: .byte 0

; Each pattern spans four aligned pages. Each row has four 4-byte cells.
compile:
    lda pattern
    asl
    asl
    ora #$60
    sta notes+2
    lda row
    lsr
    lsr
    lsr
    lsr
    ora notes+2
    sta notes+2
    sta programs+2
    sta velocities+2
    sta releases+2
    lda #255
    ldx #3
reset:
    sta program,x
    dex
    bpl reset
    inc generation
    lda #0
    tax
zero:
    sta pages,x
    sta pages+256,x
    sta pages+512,x
    inx
    bne zero
    sta tick
    sta tick+1
    sta count
    sta velocity
    lda #1
    sta blocks
    lda #<(pages+8)
    sta store+1
    lda #>pages
    sta store+2
    ldy #0
line:
    ldx #0
attack:
notes:
    lda $6000,y
    bmi skip
    sta pitch
programs:
    lda $6001,y
    cmp program,x
    beq sound
    sta program,x
    pha
    txa
    ora #$c0
    sta status
    pla
    jsr event
    bcs overflow
sound:
velocities:
    lda $6002,y
    sta velocity
    txa
    ora #$90
    sta status
    lda pitch
    jsr event
    bcs overflow
skip:
    jsr advance
    bne attack
    tya
    sec
    sbc #16
    tay
    lda #100
    jsr waitms
    ldx #0
off:
releases:
    lda $6000,y
    bmi silent
    sta pitch
    txa
    ora #$80
    sta status
    lda pitch
    jsr event
    bcs overflow
silent:
    jsr advance
    bne off
    lda #25
    jsr waitms
    cpy #0
    beq headers
    jmp line
overflow:
    sec
    rts
headers:
    ldx #0
header:
    lda count
    sta pages,x
    lda #<2000
    sta pages+2,x
    lda #>2000
    sta pages+3,x
    lda generation
    sta pages+4,x
    txa
    eor #128
    tax
    bne header
    ; Replicate both headers without changing the event payload.
    ldx #7
copy:
    lda pages,x
    sta pages+256,x
    sta pages+384,x
    sta pages+512,x
    sta pages+640,x
    dex
    bpl copy
    clc
    rts
advance:
    iny
    iny
    iny
    iny
    inx
    cpx #4
    rts
waitms:
    clc
    adc tick
    sta tick
    bcc done
    inc tick+1
done:
    rts
event:
    pha
    lda count
    cmp #144
    bcc room
    pla
    sec
    rts
room:
    lda store+1
    and #127
    bne ready
    lda #8
    clc
    adc store+1
    sta store+1
    inc blocks
ready:
    lda tick
    jsr put
    lda tick+1
    jsr put
    lda status
    jsr put
    pla
    jsr put
    lda velocity
    jsr put
    lda #0
    sta velocity
    inc count
    clc
    rts
put:
store:
    sta pages+8
    inc store+1
    bne done
    inc store+2
    rts
.assert * <= pages, error, "clip overlaps playback pages"
