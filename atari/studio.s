.include "pico.inc"
.segment "CODE"
.word $ffff,$4800,finish-1
.org $4800
start:
    jsr pd_run
    rts
STUDIO = 1
.include "panel.inc"
finish:
.word $02e0,$02e1,start
