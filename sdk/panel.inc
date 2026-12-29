; PD1: shared 40 x 24 ANTIC 2 client. Include once after pico.inc.
; Call pd_run with PD_SERVICE defined. Carry set = unsupported startup.
; Uses writable code for two absolute indexed stores, no private zero page.
; Reserve one 1 KiB aligned window. The list lives just after the last row.
.ifndef PD_SCREEN
PD_SCREEN = $6000
.endif
PD_LIST = PD_SCREEN+960
.assert (PD_SCREEN & $3ff) = 0, error, "PD_SCREEN needs 1 KiB alignment"
.assert * < PD_SCREEN, error, "panel overlaps executable"
pd_run:
    lda #'?'                   ; start / reset the selected service
    sta pd_key
    jsr pd_fetch
    bcc pd_supported
    sec                         ; no display changes before negotiation
    rts
pd_supported:
    jsr pd_attach
pd_show:
    jsr pd_paint
    lda #0
    sta pd_key
    lda $02fc                   ; do not block waiting for a keystroke
    cmp #255
    beq pd_poll
    jsr pd_read
    cmp #'a'
    bcc pd_save
    cmp #'z'+1
    bcs pd_save
    and #$df
pd_save:
    sta pd_key
pd_poll:
    jsr pd_fetch
    bcs pd_leave                ; never replay a key on a failed transfer
    lda pd_packet+5
    and #6
    beq pd_show
    cmp #2
    bne pd_leave
    lda #27                     ; stop still pending, no other input
    sta pd_key
    jmp pd_poll
pd_leave:
    jsr pd_restore
    clc
    rts
pd_read:
    lda $e425                   ; K: GET vector stores entry minus one
    pha
    lda $e424
    pha
    rts
pd_fetch:
.ifdef STUDIO
    lda pd_key+1   ; distinguish OS retransmission from a repeated key
    eor #8
    sta pd_key+1
.endif
    PICO_TRANSFER pd_dcb
    bmi pd_bad
    lda pd_packet
    cmp #'P'
    bne pd_bad
    lda pd_packet+1
    cmp #'D'
    bne pd_bad
    lda pd_packet+2
    cmp #1
    bne pd_bad
    lda pd_packet+3
    cmp #PD_SERVICE
    bne pd_bad
    lda pd_packet+4
    cmp #24                     ; invalid row must never reach address table
    bcs pd_bad
    lda pd_packet+5
    cmp #2
    bcc pd_data
    beq pd_ack
    cmp #4
    bne pd_bad
pd_ack:
.ifdef DESKTOP
    cmp #4
    bne pd_bad
    lda pd_packet+6
    beq pd_cancel
    cmp #APP_COUNT+1
    bcs pd_bad
    eor pd_packet+7
    cmp #255
    bne pd_bad
    lda pd_packet+6
    sta launch
    bne pd_ok
pd_cancel:
.endif
    lda pd_key
    cmp #27
    bne pd_bad
    beq pd_ok
pd_data:
.ifndef STUDIO
    lda pd_key
    cmp #27
    beq pd_bad
.endif
pd_ok:
    clc
    rts
pd_bad:
    sec
    rts

; OS VBI owns the hardware registers. Change pointers while playfield
; DMA is disabled. Never change SAVMSC, OS text RAM or interrupt vectors.
pd_frame:
    lda $14
pd_wait:
    cmp $14
    beq pd_wait
    rts
pd_blank:
    lda #0
    sta $022f
    jmp pd_frame
pd_attach:
    ldx #8
pd_capture:
    lda pd_regs,x
    tay
    lda $0200,y
    sta pd_old,x
    dex
    bpl pd_capture
    jsr pd_blank
    lda #0
    tax
pd_clear:
    sta PD_SCREEN,x
    sta PD_SCREEN+$100,x
    sta PD_SCREEN+$200,x
    sta PD_SCREEN+$300,x
    inx
    bne pd_clear
    ldx #pd_endlist-pd_listdata-1
pd_install:
    lda pd_listdata,x
    sta PD_LIST,x
    dex
    bpl pd_install
    ldx #8
pd_set:
    ldy pd_regs,x
    lda pd_new,x
    sta $0200,y
    dex
    bpl pd_set
    jmp pd_frame
pd_restore:
    jsr pd_blank
    ldx #8
pd_putback:
    ldy pd_regs,x
    lda pd_old,x
    sta $0200,y
    dex
    bpl pd_putback
    jmp pd_frame
; Low bytes in OS page 2: SDMCTL, SDLSTL/H, CHBAS, CHACT,
; GPRIOR, COLOR1 (text brightness), COLOR2 (paper), COLOR4 (border).
pd_regs: .byte $2f,$30,$31,$f4,$f3,$6f,$c5,$c6,$c8
pd_old: .res 9,0
pd_new: .byte $22,<PD_LIST,>PD_LIST,$e0,2,0,$0e,$82,$80
pd_listdata:
    .byte $70,$70,$70,$42       ; 24 blank lines, mode 2 with LMS
    .word PD_SCREEN
    .repeat 23
        .byte 2
    .endrepeat
    .byte $41                    ; JVB back to list on vertical blank
    .word PD_LIST
pd_endlist:

; Compare one native row. Skip unchanged stores and paint all meters
; locally, independent of which text row the Pico sent on this poll.
pd_paint:
    ldx pd_packet+4
    lda pd_lo,x
    sta pd_store+1
    sta pd_cmp+1
    lda pd_hi,x
    sta pd_store+2
    sta pd_cmp+2
    ldy #39
    lda pd_packet+5
    and #1
    beq pd_cell
    cpx #4
    bcc pd_cell
    cpx #20
    bcs pd_cell
    ldy #31                     ; keep the previous bars until overlay
pd_cell:
    lda pd_packet+8,y
pd_cmp:
    cmp $ffff,y
    beq pd_next
pd_store:
    sta $ffff,y
pd_next:
    dey
    bpl pd_cell
    lda pd_packet+5
    and #1
    beq pd_done
    ldx #15
pd_meter:
    lda pd_lo+4,x
    sta pd_bar+1
    sta pd_test+1
    lda pd_hi+4,x
    sta pd_bar+2
    sta pd_test+2
    ldy #39
pd_pixel:
    tya
    sec
    sbc #32
    cmp pd_packet+48,x
    lda #0
    bcs pd_test
    lda #128
pd_test:
    cmp $ffff,y
    beq pd_skip
pd_bar:
    sta $ffff,y
pd_skip:
    dey
    cpy #31
    bne pd_pixel
    dex
    bpl pd_meter
pd_done:
    rts
pd_lo:
    .repeat 24,n
        .byte <(PD_SCREEN+40*n)
    .endrepeat
pd_hi:
    .repeat 24,n
        .byte >(PD_SCREEN+40*n)
    .endrepeat
pd_dcb:
    .byte $6d,1,PICO_PANEL,PICO_READ
    .word pd_packet,5,64
pd_key: .byte 0,PD_SERVICE
pd_packet: .res 64,0
.assert * <= PD_SCREEN, error, "panel code exceeds reserved memory"
