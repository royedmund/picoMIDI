; The SDK restores ANTIC before starting another BW-DOS program.
; Tail-call CIO so the new binary may safely overwrite this client.
.include "pico.inc"
.segment "CODE"
.word $ffff,$4800,finish-1
.org $4800
PD_SERVICE = PD_DESK
STUDIO = 1
DESKTOP = 1
start:
    lda $703
    cmp #'B'
    bne done
    lda $704
    cmp #'W'
    bne done
    jsr pd_run
    lda launch
    beq done
    tax
    lda pathlo-1,x
    sta $354
    lda pathhi-1,x
    sta $355
    lda #40                  ; BW-DOS XIO LOAD with INIT and RUN
    sta $352
    lda #28
    sta $358
    lda #0
    sta $359
    sta $35b
    lda #4                   ; read only. BW-DOS opens the executable with AUX1
    sta $35a
    ldx #$10
    jmp $e456
done:
    rts
launch: .byte 0
.include "paths.inc"
.include "panel.inc"
finish:
.word $02e0,$02e1,start
