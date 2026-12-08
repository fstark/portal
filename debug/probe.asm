; A probe of the real Portal: cursors drawn by software, the codes the
; DL1416T leaves undefined, and the keys' codes.
; disks/mkboot.py OUT.img debug/probe.asm puts it on a disk the boot ROM
; loads.
;
; Esc goes to the next step:
;
; IN  insertion cursors, each after its number. The DL1416T flips
;     characters fast enough that the eye sees their segments together:
;     O and * flipped every tick (10 ms) look like all 16 segments lit
;     (the block cursor, half a second with the character under it).
;       1  ^ (on the DL1416T, low: the proofreader's caret)
;       2  I (top, bottom and the middle bar: an I-beam)
;       3  I and Z flipped every tick (top and bottom full, inside half)
;       4  I Z C 3 in turn (top and bottom full, inside a quarter)
;       5  _ and ^ flipped every tick
;       6  < and > flipped every tick (the four diagonals: an X)
; 00  the 32 cells show codes 00H-1FH, the leftmost 00H
; 60  the 32 cells show codes 60H-7FH: the datasheet says these codes
;     show a blank; anything lit is a character it does not list
; --  cells 3-4 port 10H (the keyboard status, read without stop), 8-31
;     the codes of the last 8 keys, the newest on the right ("--" none)
;
; Found with this probe before (docs/ports.md): the keys give the codes of
; the keyboard ROM's dump; port 10H reads 42H at rest, 40H while a key
; is down; CU, the DL1416T's cursor input, is not on A5, A6 or D7.

        cpu     8085undoc
STACK   equ     0F000h
RAM     equ     2000h
CODES   equ     RAM                     ; the last 8 codes, FFH none
STEP    equ     RAM + 8
STATUS  equ     RAM + 9                 ; port 10H as last shown
TK      equ     RAM + 10                ; the ticks, 10 ms each
LASTTK  equ     RAM + 11                ; TK as last drawn
VECTORS equ     0FE0h                   ; the 8259's CALLs, 4 bytes apart

P_KST   equ     10h
P_KEY   equ     11h
P_DISP  equ     9Fh                     ; the leftmost cell; the rightmost 80H
P_PIC0  equ     60h
P_PIC1  equ     61h
P_PITC  equ     73h                     ; 8253 control
P_PIT0  equ     70h
P_PIT1  equ     71h
NSTEPS  equ     4
S_KEYS  equ     3                       ; the step of the keys

        org     1000h
ENTRY:  di
        lxi     sp,STACK
        xra     a
        out     P_KEY
        sta     STEP
        sta     TK
        mvi     a,0FFh
        sta     STATUS
        lxi     h,CODES
        mvi     b,8
fill:   mvi     m,0FFh
        inx     h
        dcr     b
        jnz     fill
        lxi     h,VECTORS + 7*4         ; IR7: the tick
        mvi     m,0C3h
        inx     h
        mvi     m,TICK & 0FFh
        inx     h
        mvi     m,TICK >> 8
        mvi     a,0F6h                  ; ICW1: A7-A5 111, interval 4, single, edge
        out     P_PIC0
        mvi     a,VECTORS >> 8          ; ICW2
        out     P_PIC1
        mvi     a,7Fh                   ; IR7 only
        out     P_PIC1
        mvi     a,34h                   ; counters 0 and 1: rate generators /100,
        out     P_PITC                  ; as pc1211.asm sets them
        mvi     a,100
        out     P_PIT0
        xra     a
        out     P_PIT0
        mvi     a,74h
        out     P_PITC
        mvi     a,100
        out     P_PIT1
        xra     a
        out     P_PIT1
        ei
        call    redraw

loop:   lda     STEP
        ora     a
        cz      intick                  ; IN: the cursors, at each tick
        in      P_KST
        mov     e,a
        lxi     h,STATUS
        cmp     m
        jz      lp1
        mov     m,a
        lda     STEP
        cpi     S_KEYS
        jnz     lp1
        mov     a,e
        mvi     b,3
        call    hex                     ; the status, as it changes
lp1:    mov     a,e
        rrc
        jnc     loop
        in      P_KEY                   ; all 8 bits, as read
        lxi     h,CODES                 ; shift the codes left
        mvi     b,7
lp2:    inx     h
        mov     c,m
        dcx     h
        mov     m,c
        inx     h
        dcr     b
        jnz     lp2
        mov     m,a
        ani     7Fh
        cpi     1Bh
        jnz     lp3
        lda     STEP                    ; Esc: the next step
        inr     a
        cpi     NSTEPS
        jc      lp4
        xra     a
lp4:    sta     STEP
        call    redraw
        jmp     loop
lp3:    lda     STEP
        cpi     S_KEYS
        cz      redraw
        jmp     loop

; IR7, 100 times a second.
TICK:   push    psw
        push    h
        lxi     h,TK
        inr     m
        mvi     a,20h                   ; non-specific EOI
        out     P_PIC0
        pop     h
        pop     psw
        ei
        ret

; All 32 cells, as the step says.
redraw: mvi     b,0
        lda     STEP
        cpi     1
        mvi     a,00h
        jz      showc
        lda     STEP
        cpi     2
        mvi     a,60h
        jz      showc
        lda     STEP
        ora     a
        lxi     h,LABIN
        jz      rd0
        lxi     h,LABKEY
rd0:    mvi     d,3
rd1:    mov     a,m
        call    cell
        inr     b
        inx     h
        dcr     d
        jnz     rd1
        lda     STEP
        ora     a
        jz      inall
        lda     STATUS
        call    hex
        mvi     a,' '
        call    cell
        inr     b
        call    cell
        inr     b
        call    cell
        inr     b
        lxi     h,CODES
        mvi     d,8
rd2:    mov     a,m
        cpi     0FFh
        jnz     rd3
        mvi     a,'-'
        call    cell
        inr     b
        call    cell
        inr     b
        jmp     rd4
rd3:    call    hex
rd4:    mvi     a,' '
        call    cell
        inr     b
        inx     h
        dcr     d
        jnz     rd2
        ret

; Codes A on: the 32 cells from column 0.
showc:  call    cell
        inr     a
        inr     b
        mov     c,a
        mov     a,b
        cpi     32
        mov     a,c
        jc      showc
        ret

LABIN:  db      "IN "
LABKEY: db      "-- "

; IN: the cursors again if a tick went by.
intick: lda     TK
        lxi     h,LASTTK
        cmp     m
        rz
        mvi     b,3
; The cursors from column B (3), then blanks to the end.
inall:  lda     TK
        sta     LASTTK
        mov     e,a
        mvi     c,'1'
        mvi     a,'^'                   ; 1
        call    cand
        mvi     a,'I'                   ; 2
        call    cand
        lxi     h,T_IZ                  ; 3
        mvi     a,1
        call    turn
        call    cand
        lxi     h,T_IZC3                ; 4
        mvi     a,3
        call    turn
        call    cand
        lxi     h,T_UC                  ; 5
        mvi     a,1
        call    turn
        call    cand
        lxi     h,T_LG                  ; 6
        mvi     a,1
        call    turn
        call    cand
in1:    mov     a,b
        cpi     32
        rnc
        mvi     a,' '
        call    cell
        inr     b
        jmp     in1

T_IZ:   db      "IZ"
T_IZC3: db      "IZC3"
T_UC:   db      "_^"
T_LG:   db      "<>"

; The character of table HL for the ticks E masked by A.
turn:   ana     e
        call    index
        mov     a,m
        ret

; Number C, the cursor A, a blank, from column B; C the next number.
cand:   push    psw
        mov     a,c
        call    cell
        inr     b
        pop     psw
        call    cell
        inr     b
        mvi     a,' '
        call    cell
        inr     b
        inr     c
        ret

; A in hex at column B; B += 2.
hex:    push    psw
        rrc
        rrc
        rrc
        rrc
        call    digit
        pop     psw
digit:  ani     0Fh
        adi     '0'
        cpi     '9' + 1
        jc      dg1
        adi     'A' - '9' - 1
dg1:    call    cell
        inr     b
        ret

; HL += A.
index:  add     l
        mov     l,a
        rnc
        inr     h
        ret

; Character A in column B (0 the leftmost).
cell:   push    psw
        mvi     a,P_DISP
        sub     b
        sta     cl1 + 1
        pop     psw
cl1:    out     P_DISP                  ; the port is set above
        ret
