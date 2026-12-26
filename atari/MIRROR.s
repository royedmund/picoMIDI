; Install a private E: table without patching ROM. No interrupt-time SIO.
; Load above the resident area and check MEMLO before copying anything there.
.segment "CODE"
.word $ffff,$4800,$4800+(endcode-resident)+ (source-start)-1
.org $4800
start:
    lda $2e8
    cmp #$28
    bcs quit
    ldx #0
find:
    lda $31a,x
    cmp #'E'
    beq install
    inx
    inx
    inx
    cpx #33
    bcc find
quit:
    rts
install:
    ldy #0
move:
    lda source,y
    sta $2800,y
    lda source+256,y
    sta $2900,y
    iny
    bne move
    lda $31b,x
    sta read+1
    lda $31c,x
    sta read+2
    ldy #15
read:
    lda $ffff,y
    sta table,y
    dey
    bpl read
    lda table+4
    sta original
    lda table+5
    sta original+1
    clc
    lda original
    adc #1
    sta trampoline+1
    lda original+1
    adc #0
    sta trampoline+2
    lda #<(get-1)
    sta table+4
    lda #>(get-1)
    sta table+5
    lda #<table
    sta $31b,x
    lda #>table
    sta $31c,x
    lda #$2a
    sta $2e8
    lda #0
    sta $2e7
    rts
source:
.org $2800
resident:
table: .res 16,0
original: .word 0
get:
    php
    pha
    txa
    pha
    tya
    pha
    lda $57
    beq textmode
    jmp restore
textmode:
    ldx #11
preserve:
    lda $300,x
    sta saved,x
    dex
    bpl preserve
    inc pass
    lda $58
    sta dcb+4
    lda $59
    sta dcb+5
    lda #0
    sta dcb+10
row:
    ; Two rolling sums per row keep repeated E: reads off the SIO bus.
    lda dcb+4
    sta scan+1
    lda dcb+5
    sta scan+2
    lda #0
    sta sum
    ldy #39
    clc
scan:
    adc $ffff,y
    pha
    clc
    adc sum
    sta sum
    pla
    clc
    dey
    bpl scan
    ldx dcb+10
    cmp cache,x
    bne changed
    pha
    lda sum
    cmp cache+24,x
    bne different
    pla
    lda pass
    and #31
    cmp #1
    bne advance
    lda cache,x
    jmp changed
different:
    pla
changed:
    sta cache,x
    lda sum
    sta cache+24,x
    ldx #11
copy:
    lda dcb,x
    sta $300,x
    dex
    bpl copy
    jsr $e459
    bpl advance
    lda #0
    sta pass
    jmp cleanup
advance:
    clc
    lda dcb+4
    adc #40
    sta dcb+4
    bcc next
    inc dcb+5
next:
    inc dcb+10
    lda dcb+10
    cmp #24
    bcs cleanup
    jmp row
cleanup:
    ldx #11
recover:
    lda saved,x
    sta $300,x
    dex
    bpl recover
restore:
    pla
    tay
    pla
    tax
    pla
    plp
trampoline: jmp $ffff
sum: .byte 0
pass: .byte 0
cache: .res 48,0
saved: .res 12,0
dcb: .byte $6d,1,$79,$80
    .word 0,2,40,0
endcode:
.assert endcode-resident <= 512,error,"Resident overflow"
.word $2e0,$2e1,start
