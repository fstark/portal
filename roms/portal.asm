; The Micral Portal's boot ROM (portal.bin), disassembled and annotated.
; Assembled with asl (cpu 8085), it gives portal.bin byte for byte: make
; check verifies it. What the ROM does: README.md.
;
; 2048 bytes. The bootstrap (0000H-0016H) copies 1052 bytes (ROM
; 0017H-0432H: the monitor, 0017H-0431H, and one zero) to RAM at F800H
; and jumps there; the rest of the ROM is zeros. The monitor is assembled for F800H (phase) and
; placed at 0017H.
;
; From micral-p2's portal/disasm (May 2026: z80dasm, Z80 syntax),
; translated to 8085 mnemonics. Every comment checked against the code
; (2026-12-08); hardware facts from ../docs/ports.md and the emulator
; (../emulator), which boots the disks with this ROM.
;
; Execution flow:
;   F800H  init         hardware init (SIM, stack, IR6 vector, PIC)
;   F824H  main_loop    command loop: B (boot), G (go), & (set base),
;                       * (terminal), CR (default boot)
;   F879H  boot_floppy  spin up drive, read MOS records, execute
;
; Hardware:
;   D8085AC          CPU (Intel 8085A; a 3 MHz part: ports.md)
;   KR3600-017       Keyboard encoder (ports 10h/11h)
;   D765AC (µPD765)  Floppy disk controller (ports 50h/51h)
;   M5L8257P-5       DMA controller (ports 40h-48h)
;   D8259C-5         Programmable Interrupt Controller (ports 60h/61h)
;   8x DL1416T       32-character LED display (ports 80h-9Fh)
;
; Memory map:
;   0000H-07FFH   the ROM, while the 8085's SOD is low (at reset);
;                 init's SIM sets SOD, and RAM is there from then on
;   F800H-FC1AH   the monitor (copied from the ROM)
;   FC1BH-FC3EH   RAM variables (FDC state, geometry, flags)
;   FC3FH-FD3EH   sector buffer (256 bytes, DMA target)
;   FD3FH-FD5CH   stack (grows downward)
;   FD5DH-FD5EH   display cursor pointer
;   FD5FH-FD7EH   display buffer (32 characters)

	cpu	8085

; ============================================================
; The bootstrap, at 0000H while the ROM is mapped there
; ============================================================

	org 00000h

MAIN_CODE_SRC:  equ	00017h          ; ROM offset of main monitor code
MAIN_CODE_LEN:  equ	1052            ; Bytes to copy (the monitor's 1051 and one zero)
MAIN_CODE_DST:  equ	0f800h          ; RAM destination / entry point

; ============================================================
; reset @ 0x0000 — Copy main code to RAM and jump to it
; ============================================================
reset:
	di                           ; disable interrupts during copy
	lxi	h,MAIN_CODE_SRC      ; source: ROM offset 0x17
	lxi	b,MAIN_CODE_LEN      ; byte count: 1052 bytes
	lxi	d,MAIN_CODE_DST      ; destination: RAM at F800h
copy_loop:
	mov	a,m                  ; read byte from ROM
	stax	d                    ; write to RAM
	inx	h                    ; advance source
	inx	d                    ; advance destination
	dcx	b                    ; decrement count
	mov	a,b                  ; test BC == 0
	ora	c                    ;   (OR high and low bytes)
	jnz	copy_loop            ; loop until all bytes copied
	jmp	MAIN_CODE_DST        ; jump to main code in RAM
; ============================================================
; The monitor: at 0017H in the ROM, run at F800H in RAM
; ============================================================

	phase	0f800h

	; --- RAM Variables (FC1Bh..FD7Eh) ---
fdc_cur_trk_0:      equ	0fc1bh          ; Current track, drive 0
fdc_cur_trk_1:      equ	0fc1ch          ; Current track, drive 1
fdc_cur_trk_2:      equ	0fc1dh          ; Current track, drive 2
fdc_cur_trk_3:      equ	0fc1eh          ; Current track, drive 3
fdc_cmd_buf:        equ	0fc1fh          ; FDC short command buffer (Specify/Seek/Recal/SenseInt, ≤3 bytes)
fdc_seek_drv:       equ	0fc20h          ; Seek cmd: drive+head byte
fdc_seek_cyl:       equ	0fc21h          ; Seek cmd: cylinder byte
fdc_cmd_byte:       equ	0fc22h          ; FDC command byte (46h = MFM Read Data)
fdc_cmd_drv:        equ	0fc23h          ; FDC drive + head select byte
fdc_cmd_cyl:        equ	0fc24h          ; FDC cylinder/track number
fdc_cmd_head:       equ	0fc25h          ; FDC head number (0 or 1)
fdc_cmd_sector:     equ	0fc26h          ; FDC sector number (1-based)
fdc_cmd_n:          equ	0fc27h          ; FDC N (bytes/sector code: 01=256)
fdc_cmd_eot:        equ	0fc28h          ; FDC EOT (end of track sector)
fdc_cmd_gpl:        equ	0fc29h          ; FDC GPL (gap 3 length)
fdc_cmd_dtl:        equ	0fc2ah          ; FDC DTL (data length, 0 when N≠0)
fdc_result_buf:     equ	0fc2ah          ; FDC result buffer - 1 (= DTL; results stored from FC2Bh)
fdc_result_st0:     equ	0fc2bh          ; FDC ST0 result byte
fdc_result_st1:     equ	0fc2ch          ; FDC ST1 result byte
irq_status:         equ	0fc33h          ; Interrupt completion flag (0=waiting, nonzero=done)
boot_flag:          equ	0fc34h          ; 1 during spin-up wait (IRQ handler only acks), else 0
disk_lba:           equ	0fc35h          ; Current LBA for sequential reads (word)
disk_geom:          equ	0fc37h          ; Disk geometry (word: low=SPT, high=total_tracks)
buf_rd_ptr:         equ	0fc39h          ; Current read pointer into sector buffer (word)
buf_remain:         equ	0fc3bh          ; Bytes remaining in sector buffer (word)
reloc_base:         equ	0fc3dh          ; Relocation base address for MOS records (word)
sector_buf:         equ	0fc3fh          ; 256-byte sector buffer (DMA target)
stack_top:          equ	0fd5dh          ; Top of stack (SP initial value)
disp_cursor:        equ	0fd5dh          ; Display cursor pointer (word)
disp_buf:           equ	0fd5fh          ; Display buffer (32 bytes)

	; --- I/O Ports ---
PORT_KBD_STATUS:    equ	010h            ; KR3600 keyboard status (bit 0 = data ready)
PORT_KBD_DATA:      equ	011h            ; KR3600 keyboard data in; out: probably motor (ports.md)
PORT_DMA_CH0_ADDR:  equ	040h            ; 8257 DMA channel 0 address (low/high)
PORT_DMA_CH0_CNT:   equ	041h            ; 8257 DMA channel 0 terminal count (low/high)
PORT_DMA_MODE:      equ	048h            ; 8257 DMA mode register
PORT_FDC_MSR:       equ	050h            ; µPD765 Main Status Register
PORT_FDC_DATA:      equ	051h            ; µPD765 Data Register
PORT_PIC_ICW1:      equ	060h            ; 8259 PIC ICW1 / OCW2
PORT_PIC_ICW2:      equ	061h            ; 8259 PIC ICW2–4 / OCW1
PORT_DISP_LAST:     equ	09fh            ; DL1416T display, leftmost character
PORT_DISP_FIRST:    equ	080h            ; DL1416T display, rightmost character

	; --- µPD765 FDC Commands ---
FDC_CMD_SPECIFY:    equ	003h            ; Specify: set step rate, head times
FDC_CMD_SENSE_DRV:  equ	004h            ; Sense Drive Status → ST3
FDC_CMD_READ_MFM:   equ	046h            ; Read Data (MFM mode)
FDC_CMD_RECAL:      equ	007h            ; Recalibrate (seek to track 0)
FDC_CMD_SENSE_INT:  equ	008h            ; Sense Interrupt Status
FDC_CMD_SEEK:       equ	00fh            ; Seek to cylinder

	; --- µPD765 MSR Bit Masks ---
FDC_MSR_RQM:        equ	080h            ; Bit 7: Request for Master (ready)
FDC_MSR_DIO:        equ	040h            ; Bit 6: Data direction (1=FDC→CPU)
FDC_MSR_CB:         equ	010h            ; Bit 4: Command Busy

	; --- 8257 DMA Configuration ---
DMA_MODE_VAL:       equ	0e5h            ; Auto-load, TC stop, ext write, ch0+ch2 enable

	; --- MOS Record Types ---
REC_DATA:           equ	0c2h            ; Data record: load bytes to memory
REC_EXEC:           equ	0c6h            ; Execute: jump to loaded code
REC_RELOC:          equ	0d2h            ; Relocation fixup record
REC_TYPE_MIN:       equ	0c1h            ; Minimum valid record type
REC_TYPE_MAX:       equ	0dbh            ; Maximum valid record type (+1)

	; --- Floppy Geometry ---
SECTORS_PER_TRACK:  equ	16              ; 16 sectors per track
TOTAL_TRACKS:       equ	40              ; 40 tracks (single-sided)
BYTES_PER_SECTOR:   equ	256             ; 256 bytes per sector
DEFAULT_START_LBA:  equ	00080h          ; Default boot start: LBA 128 (track 8, sector 1)
DEFAULT_RELOC:      equ	00110h          ; Default relocation base address

	; --- Display ---
DISP_WIDTH:         equ	32              ; 32-character LED display
CURSOR_CHAR:        equ	05fh            ; '_' used as cursor indicator

	; --- Keyboard ---
KBD_DATA_MASK:      equ	07fh            ; 7-bit ASCII mask

	; --- ASCII Control Characters ---
CHAR_CR:            equ	00dh            ; Carriage return
CHAR_LF:            equ	00ah            ; Line feed
CHAR_ESC:           equ	01bh            ; Escape

; ============================================================
; init @ 0xF800 — Hardware initialization
; Sets SOD (SIM), which banks the ROM out of 0000H-07FFH,
; initializes the stack, writes 0 to port 11H, sets up
; the PIC interrupt vector for the µPD765, configures the
; 8259 PIC, clears boot_flag, and falls into main loop.
; ============================================================
init:
	mvi	a,0c0h               ; SIM value: SOD=1, SOE=1
	sim                          ; SOD high: the ROM leaves 0000H-07FFH
	lxi	sp,stack_top         ; initialize stack pointer
		; Port 11H out = 0 (bits 4-5 probably the motor: ports.md)
	xra	a                    ; A = 0
	out	PORT_KBD_DATA        ; port 11H = 0 (motor off, probably)
		; Install interrupt vector at F7F8h for PIC IR6
		; (PIC vectors to F7F8h for IR6 based on ICW1/ICW2 config)
	lxi	h,0f7f8h             ; vector location for IR6
	mvi	m,0c3h               ; write JMP opcode (C3H)
	inx	h                    ; F7F9h
	mvi	m,07ah               ; low byte of handler (FA7Ah)
	inx	h                    ; F7FAh
	mvi	m,0fah               ; high byte → JMP FA7Ah (irq_fdc_handler)
		; Initialize 8259 PIC
	mvi	a,0f6h               ; ICW1: A7-A5=111, interval 4, edge-trig, single, no ICW4
	out	PORT_PIC_ICW1        ; program PIC
	mvi	a,0f7h               ; ICW2: vector base high byte = F7h
	out	PORT_PIC_ICW2        ; set vector page
	mvi	a,0bfh               ; OCW1: mask = BFh (only IR6 unmasked)
	out	PORT_PIC_ICW2        ; enable FDC interrupt only
		; Clear boot mode flag
	xra	a                    ; A = 0
	sta	boot_flag            ; not in boot mode

; ============================================================
; main_loop @ 0xF824 — Main monitor command loop
; Resets stack, clears display, prints " PORTAL.." prompt,
; then reads a command character and dispatches.
;
; Commands:
;   CR  → boot from drive 0, LBA 128 (default)
;   B   → boot: B<drive>:<start_lba>
;   G   → execute: G<address>
;   &   → set relocation base: &<address>
;   *   → transparent terminal mode (keyboard echo)
; ============================================================
main_loop:
	lxi	sp,stack_top         ; reset stack
	call	clear_line           ; blank the 32-char display
	lxi	h,str_portal         ; " PORTAL.." prompt string
	call	print_str            ; display prompt
		; Set default relocation base and start LBA
	lxi	h,DEFAULT_RELOC      ; 0110h default relocation base
	shld	reloc_base           ; store for MOS record loader
	lxi	d,DEFAULT_START_LBA  ; 0080h = default boot LBA (track 8, sector 1)
		; Command input loop
cmd_input:
	mvi	b,000h               ; B = drive 0 for the CR boot
	call	get_key_echo         ; read key → C, echo to display
	mov	a,c                  ; A = typed character
		; Check for '&' (set relocation base)
	cpi	'&'                  ; '&'?
	jz	cmd_ampersand        ; → set base address
		; Check for CR (default boot)
	cpi	CHAR_CR              ; carriage return?
	xchg                         ; HL = start LBA (swap for boot path)
	jz	boot_floppy          ; CR → boot with defaults (drive 0, LBA 80h)
		; Check for '*' (terminal mode)
	cpi	'*'                  ; '*'?
	jz	cmd_terminal         ; → keyboard echo mode
		; Not a single-char command — echo ':' separator
	mov	b,a                  ; save command letter in B
	mvi	c,':'                ; ':' separator
	call	putchar              ; echo ':'
		; Match remaining commands
	mvi	a,'G'                ; 'G'
	cmp	b                    ; command = G?
	jz	cmd_go               ; → execute at address
	mvi	a,'B'                ; 'B'
	cmp	b                    ; command = B?
	jnz	cmd_error            ; not B either → error
		; Parse 'B' command: B<drive>:<start_lba>
	call	parse_hex            ; parse drive number → HL
	jnc	cmd_error            ; ESC → error
	mov	a,h                  ; drive high byte
	ora	a                    ; must be zero
	jnz	cmd_error            ; drive > 255 → error
	mov	a,l                  ; drive low byte
	cpi	4                    ; must be < 4
	jnc	cmd_error            ; invalid drive
	mov	b,l                  ; B = drive number
	call	parse_hex            ; parse start LBA → HL
	jnc	cmd_error            ; ESC → error

; ============================================================
; boot_floppy @ 0xF879 — Floppy disk boot sequence
; Entry: B = drive number (0–3), HL = starting LBA
; Spins up drive, sends Specify + Sense Drive Status to the
; µPD765, determines geometry, marks the tracks unknown (the
; first seek recalibrates), then enters the MOS record
; loading loop to load and execute code.
; ============================================================
boot_floppy:
	mvi	a,1                  ; set boot mode
	sta	boot_flag            ; flag for IRQ handler behavior
	mvi	a,030h               ; bits 4-5: the motor on, probably (ports.md)
	out	PORT_KBD_DATA        ; port 11H
		; Motor spin-up delay (with interrupts enabled for FDC)
	lxi	d,084c6h             ; delay counter (~34K iterations)
	ei                           ; enable interrupts
spinup_delay:
	xthl                         ; waste cycles
	xthl                         ; (swapped back: HL unchanged)
	dcx	d                    ; decrement counter
	mov	a,e                  ; test DE == 0
	ora	d                    ;
	jnz	spinup_delay         ; loop until delay complete
	di                           ; disable interrupts
		; Save boot parameters
	xra	a                    ; A = 0
	sta	boot_flag            ; clear boot flag (normal IRQ handling)
	shld	disk_lba             ; save starting LBA
	mov	a,b                  ; drive number
	sta	fdc_cmd_drv          ; store in FDC command buffer
		; Send µPD765 Specify command (set step rate / head load times)
	lxi	h,floppy_params      ; Specify parameters 53h, 30h
	lxi	d,fdc_cmd_buf        ; command buffer
	mvi	a,FDC_CMD_SPECIFY    ; 03h = Specify
	stax	d                    ; command byte
	inx	d                    ; → parameter area
	mvi	c,2                  ; 2 parameter bytes to copy
	call	memcpy               ; copy params to buffer
		; Send 3-byte Specify command to FDC
	mvi	c,3                  ; 3 bytes: cmd + 2 params
	lxi	h,fdc_cmd_buf        ; point to command
	call	fdc_send_bytes       ; send to µPD765
		; Invalidate cached track positions (FFh = unknown)
	lxi	h,0ffffh             ; FFFFh marker
	shld	fdc_cur_trk_0        ; drives 0,1 unknown
	shld	fdc_cur_trk_2        ; drives 2,3 unknown
		; Send Sense Drive Status to detect double-sided drive
	lxi	h,fdc_cmd_byte       ; command buffer at FC22h
	mvi	m,FDC_CMD_SENSE_DRV  ; 04h = Sense Drive Status
	mvi	c,2                  ; 2 bytes: command + drive
	call	fdc_send_bytes       ; send (polled, interrupts off)
	call	fdc_read_result      ; read ST3 result
		; Check ST3 bit 3 (Two Side flag) — NOTE: result is discarded
		; because the unconditional MVI A,40H / ORI 06H below always
		; builds 046h. Every drive is read as single-sided,
		; whatever it answers.
	mov	a,m                  ; ST3 result byte
	ani	008h                 ; test Two Side bit (bit 3)
	rlc                          ; shift toward bit 7
	rlc                          ;   (4 rotations total)
	rlc                          ;
	rlc                          ; bit 3 now in bit 7
		; Build Read Data command byte (always 046h for single-sided)
	mvi	a,040h               ; MFM bit (bit 6)
	ori	006h                 ; Read Data command (06h) → 46h
	sta	fdc_cmd_byte         ; store command byte
		; Determine disk geometry
	lxi	h,floppy_geom_rom    ; geometry data table
	rlc                          ; test bit 7 of command (always 0 → carry=0)
	mov	a,m                  ; A = 40 (28h): total tracks
	jnc	single_sided         ; carry=0 → single-sided path (always taken)
	rlc                          ; (dead code: would double for two-sided)
single_sided:
	inx	h                    ; skip to second geometry entry
	inx	h                    ; → FB01h (EOT value = 10h = 16)
	mov	l,m                  ; L = 16 (sectors per track)
	mov	h,a                  ; H = 40 (total tracks)
	shld	disk_geom            ; geometry: SPT=16, tracks=40
		; Set up sector buffer and relocation base
	lhld	reloc_base           ; load relocation base (0110h default)
	xchg                         ; DE = reloc base (used in record loader)
	lxi	h,0                  ; zero
	shld	buf_remain           ; buffer empty → force first sector read

; ============================================================
; parse_record @ 0xF8EF — MOS record parsing loop
; Reads records from floppy via sector buffer. Each record:
;   byte 0: length (# of following bytes including type)
;   byte 1: record type
;   bytes 2+: optional address (H, L, flags) then data
;
; Record types:
;   C2h = Data: load bytes sequentially to memory
;   C6h = Execute: jump to address in record
;   D2h = Relocation: apply fixups to loaded code
;   C1h–DAh = other (skipped); below C1h, above DAh: error
; ============================================================
parse_record:
	call	get_stream_byte      ; read record length
	ana	a                    ; zero length?
	jz	cmd_error            ; bad record → error
	mov	c,a                  ; C = byte count for this record
	call	get_stream_byte      ; read record type
	mov	b,a                  ; B = record type
		; If length >= 3, record contains address fields
	mov	a,c                  ; record length
	cpi	3                    ; at least 3 bytes?
	jc	dispatch_record      ; short record → dispatch without address
		; Read address: high byte, low byte, flags
	call	get_stream_byte      ; address high byte
	mov	h,a                  ; H = addr high
	call	get_stream_byte      ; address low byte
	mov	l,a                  ; L = addr low
	call	get_stream_byte      ; flags byte
	ani	001h                 ; test bit 0: relative addressing?
	jz	dispatch_record      ; if clear → absolute address
	dad	d                    ; if set → address += relocation base
		; Dispatch on record type
dispatch_record:
	mov	a,b                  ; A = record type
	cpi	REC_DATA             ; data record (C2h)?
	jz	load_data            ; → load bytes to memory
	cpi	REC_RELOC            ; relocation record (D2h)?
	jz	apply_reloc          ; → apply fixups
	cpi	REC_EXEC             ; execute record (C6h)?
	jz	exec_code            ; → jump to loaded code
		; Unknown type — validate range
	cpi	REC_TYPE_MIN         ; below C1h?
	jc	cmd_error            ; invalid → error
	cpi	REC_TYPE_MAX         ; above DAh?
	jnc	cmd_error            ; invalid → error
		; Valid but unhandled type — consume remaining bytes
skip_record:
	call	get_stream_byte      ; consume byte (C auto-decrements)
	jmp	skip_record          ; at C=0 get_stream_byte goes to parse_record

; ============================================================
; load_data @ 0xF932 — Load data record bytes into RAM
; Writes bytes from the record to sequential memory at (HL).
; Verifies each write and aborts on memory error.
; ============================================================
load_data:
	call	get_stream_byte      ; read next data byte
	mov	m,a                  ; store at load address
	cmp	m                    ; verify write (read back)
	jnz	cmd_error            ; memory error!
	inx	h                    ; advance load address
	jmp	load_data            ; loop until C=0

; ============================================================
; apply_reloc @ 0xF93E — Apply relocation fixup record
; Each byte holds four 2-bit codes (high pair first), one per
; byte address from HL: 1x=error, 01=add base to the word
; there, 00=nothing. HL advances one byte per code.
; ============================================================
apply_reloc:
	call	get_stream_byte      ; read relocation mask byte
	mvi	b,4                  ; 4 codes per mask byte, one per byte address
reloc_word:
	rlc                          ; the code's high bit → carry
	jc	cmd_error            ; bit=1 → invalid relocation type
	rlc                          ; its low bit → carry
	jnc	reloc_skip           ; 00 = nothing at this address
		; 01: add DE (reloc base) to the word at (HL)
	push	psw                  ; save remaining mask bits
	mov	a,m                  ; load low byte of word
	add	e                    ; add reloc base low
	mov	m,a                  ; store back
	inx	h                    ; → high byte
	mov	a,m                  ; load high byte of word
	adc	d                    ; add reloc base high + carry
	mov	m,a                  ; store back
	dcx	h                    ; point back to word start
	pop	psw                  ; restore mask bits
reloc_skip:
	inx	h                    ; the next byte address (one byte on)
	dcr	b                    ; next code
	jnz	reloc_word           ; process remaining pairs
	jmp	apply_reloc          ; next mask byte

; ============================================================
; exec_code @ 0xF95D — Jump to loaded code
; Entry: HL = entry point address from MOS record
; ============================================================
exec_code:
	pchl                         ; transfer control to loaded program

; ============================================================
; get_stream_byte @ 0xF95E — Read next byte from disk stream
; Manages the sector buffer with lazy refill. When buffer
; is exhausted, reads next sector from disk. Tracks record
; byte count in C: when C reaches 0, pops return and goes
; back to parse_record for the next record.
; Returns: A = next byte, C decremented
; ============================================================
get_stream_byte:
	inr	c                    ; test C: inr, then
	dcr	c                    ; dcr restores C, Z set if C=0
	jnz	stream_has_bytes     ; bytes remaining → read from buffer
		; Record complete — return to record loop
	pop	psw                  ; discard caller's return address
	inr	c                    ; C = 1 (so next call reads length)
	jmp	parse_record         ; back to record parsing
stream_has_bytes:
	push	h                    ; save caller's HL
	lhld	buf_remain           ; remaining bytes in buffer
	mov	a,h                  ; test if zero
	ora	l                    ;
	jnz	buf_has_data         ; still have data → read from buffer
		; Buffer empty — read next sector from disk
	push	h                    ; save (0)
	push	d                    ; save reloc base
	push	b                    ; save record state
	lhld	disk_geom            ; L=SPT(16), H=tracks(40)
	xchg                         ; DE = geometry
	lhld	disk_lba             ; HL = current LBA
	call	read_sector_lba      ; read sector, HL = LBA+1 on return
	shld	disk_lba             ; save updated LBA
	pop	b                    ; restore record state
	pop	d                    ; restore reloc base
	pop	h                    ; restore
		; Reset buffer: 255 bytes available, pointer = sector_buf
	lxi	h,255                ; 255 bytes available
	shld	buf_remain           ; set buffer count
	lxi	h,sector_buf         ; start of sector buffer
	jmp	read_from_buf        ; go read first byte
		; Buffer has data — decrement count and read
buf_has_data:
	dcx	h                    ; one fewer byte remaining
	shld	buf_remain           ; update count
	lhld	buf_rd_ptr           ; current read position
		; Read byte from buffer and advance pointer
read_from_buf:
	mov	a,m                  ; read byte
	inx	h                    ; advance pointer
	shld	buf_rd_ptr           ; save updated pointer
	pop	h                    ; restore caller's HL
	dcr	c                    ; decrement record byte counter
	ret                          ; return byte in A

; ============================================================
; read_sector_lba @ 0xF99F — Convert LBA to CHS and read
; Entry: HL = logical block address
;        DE = geometry (E=sectors/track, D=total tracks)
; Divides LBA by sectors/track to get track and sector,
; issues Seek + Read Data via µPD765 / DMA.
; Returns: HL = LBA + 1
; ============================================================
read_sector_lba:
	push	h                    ; save LBA for return
	push	d                    ; save geometry
		; Divide HL by E (sectors per track)
		; Result: HL = quotient (track; only L used), A = remainder (sector-1)
	xra	a                    ; clear remainder
	mvi	d,16                 ; 16-bit division (16 iterations)
div_loop:
	dad	h                    ; shift dividend left
	ral                          ; shift remainder left
	jc	div_sub              ; overflow → must subtract
	cmp	e                    ; remainder >= divisor?
	jc	div_next             ; no → skip subtraction
div_sub:
	inr	l                    ; set quotient bit
	sub	e                    ; subtract divisor
div_next:
	dcr	d                    ; next bit
	jnz	div_loop             ; loop 16 times
		; A = sector offset (0-based), L = logical track
	inr	a                    ; sector is 1-based
	sta	fdc_cmd_sector       ; save sector number
		; Check track within bounds
	mov	a,l                  ; logical track number
	pop	d                    ; restore DE (D = total tracks)
	cmp	d                    ; track >= max tracks?
	jnc	cmd_error            ; past end of disk
		; Determine head/side from track (single-sided: no division)
	lda	fdc_cmd_byte         ; Read Data command byte (046h)
	rlc                          ; bit 7 → carry (double-sided flag, always 0)
	mvi	b,000h               ; B = head 0 (default)
	mov	a,l                  ; logical track
	jnc	set_cyl              ; single-sided → track = cylinder (always taken)
		; (Dead code for double-sided: divide track by 2, odd = head 1)
	ora	a                    ; clear carry
	rar                          ; track / 2
	jnc	set_cyl              ; even → head 0
	mvi	b,004h               ; odd → head 1 (bit 2 in FDC head select)
set_cyl:
	sta	fdc_cmd_cyl          ; save physical cylinder
		; Merge head select with drive number
	lxi	h,fdc_cmd_drv        ; drive byte
	mov	a,b                  ; head select bits
	ora	m                    ; combine with drive
	mov	m,a                  ; update command
	mov	a,b                  ; head bits
	rrc                          ; shift bit 2 → bit 1
	rrc                          ; shift bit 1 → bit 0 → head number
	sta	fdc_cmd_head         ; save head number
		; Copy Read Data parameters (N=01, EOT=10, GPL=20, DTL=00)
	lxi	h,fdc_read_params    ; source: ROM parameter table
	mvi	c,4                  ; 4 bytes
	lxi	d,fdc_cmd_n          ; destination in command buffer
	call	memcpy               ; copy N, EOT, GPL, DTL
		; Setup DMA channel 0 for 256-byte transfer to sector_buf
dma_setup:
	mvi	a,03fh               ; DMA addr low: FC3Fh low byte
	out	PORT_DMA_CH0_ADDR    ; send low byte of sector_buf address
	mvi	a,0fch               ; DMA addr high: FC3Fh high byte
	out	PORT_DMA_CH0_ADDR    ; send high byte of sector_buf address
	mvi	a,0ffh               ; Terminal count low: FFh (256-1 = 255)
	out	PORT_DMA_CH0_CNT     ; send low byte of transfer count
	mvi	a,040h               ; Terminal count high: 01=write to memory, count=0
	out	PORT_DMA_CH0_CNT     ; send high byte (write mode + count)
	mvi	a,DMA_MODE_VAL       ; E5h: auto-load, TC stop, ch0+ch2 enable
	out	PORT_DMA_MODE        ; configure DMA controller
		; Seek to correct track (if not already there)
	call	fdc_seek_track       ; seek to cylinder in fdc_cmd_cyl
		; Send 9-byte Read Data command to µPD765
	mvi	c,9                  ; 9 command bytes
	lxi	h,fdc_cmd_byte       ; full Read Data command
	call	fdc_send_cmd_wait    ; send + wait for interrupt completion
		; Check result: irq_status 1 = ST0 normal termination
	dcr	a                    ; A was irq_status: 1=success
	jnz	read_error           ; non-zero after DEC → error
		; Success — increment LBA and return
	pop	h                    ; restore original LBA
	inx	h                    ; LBA + 1
	ret                          ; return with HL = next LBA

; ============================================================
; read_error @ 0xFA0E — Handle FDC read error
; If ST1 shows End of Cylinder or No Data, marks the drive's
; track unknown, so the retry recalibrates and seeks again.
; Either way retries the read (DMA setup on), without limit.
; ============================================================
read_error:
	lda	fdc_result_st1       ; ST1 result byte
	ani	084h                 ; test End of Cylinder (bit 7) + No Data (bit 2)
	jz	dma_setup            ; neither set → retry read
	call	get_cur_trk_ptr      ; get pointer to current track for this drive
	mvi	m,0ffh               ; invalidate cached track → force recalibrate
	jmp	dma_setup            ; retry (will recalibrate on next seek)

; ============================================================
; memcpy @ 0xFA1E — Copy C bytes from (HL) to (DE)
; ============================================================
memcpy:
	mov	a,m                  ; read source byte
	stax	d                    ; write to destination
	inx	h                    ; advance source
	inx	d                    ; advance destination
	dcr	c                    ; decrement count
	jnz	memcpy               ; loop until done
	ret

; ============================================================
; get_cur_trk_ptr @ 0xFA27 — Get pointer to cached track
; Returns HL pointing to fdc_cur_trk_N for current drive.
; ============================================================
get_cur_trk_ptr:
	lda	fdc_cmd_drv          ; current drive (0–3)
	ani	003h                 ; mask to drive number only
	lxi	h,fdc_cur_trk_0      ; base of track cache array
	add	l                    ; offset by drive number
	mov	l,a                  ; update pointer
	rnc                          ; no carry (usual case)
	inr	h                    ; handle page crossing
	ret

; ============================================================
; fdc_seek_track @ 0xFA34 — Seek to target cylinder
; Compares target (fdc_cmd_cyl) with cached position.
; If different, issues Seek command. If track unknown (FFh),
; does Recalibrate first.
; ============================================================
fdc_seek_track:
	call	get_cur_trk_ptr      ; HL → cached track for this drive
	mov	a,m                  ; cached track value
	inr	a                    ; test for FFh (unknown)
	jz	seek_after_recal     ; FFh → must recalibrate first
check_track:
	lda	fdc_cmd_cyl          ; target cylinder
	cmp	m                    ; same as current?
	rz                           ; already there → done
		; Need to seek — issue Seek command
	ora	a                    ; Z if target is cylinder 0
	xchg                         ; DE = track cache pointer
	jz	do_recalibrate       ; target is track 0 → use Recalibrate
		; Build Seek command: 0Fh, drive+head, cylinder
	lxi	h,fdc_seek_cyl       ; seek command cylinder slot (FC21h)
	mov	m,a                  ; store target cylinder there
	mvi	b,00fh               ; 0Fh = Seek command
	mvi	c,3                  ; 3 bytes total
fdc_issue_cmd:
	lxi	h,fdc_seek_drv       ; seek command drive slot (FC20h)
	lda	fdc_cmd_drv          ; drive + head select byte
	mov	m,a                  ; byte 2: drive+head
	dcx	h                    ; → FC1Fh
	mov	m,b                  ; byte 1: command
	call	fdc_send_cmd_wait    ; send + wait for interrupt
		; Update cached track position
	lda	fdc_cmd_cyl          ; target cylinder
	stax	d                    ; update cache
	ret

; ============================================================
; seek_after_recal @ 0xFA5F — Recalibrate then seek
; ============================================================
seek_after_recal:
	xchg                         ; DE = track cache pointer
	call	do_recalibrate       ; recalibrate (seek to track 0)
	xchg                         ; HL = track cache pointer
	mvi	m,000h               ; current track = 0
	jmp	check_track          ; now seek to target if needed

; ============================================================
; do_recalibrate @ 0xFA69 — Issue Recalibrate command
; Sends Recalibrate (07h) + drive byte. Retries, without
; limit, until the IRQ reports success (any error retries,
; e.g. 77 steps without finding track 0).
; ============================================================
do_recalibrate:
	mvi	b,007h               ; 07h = Recalibrate command
	mvi	c,2                  ; 2 bytes: command + drive
	call	fdc_issue_cmd        ; send recalibrate
		; Check if recalibrate completed (track 0 found)
	lda	irq_status           ; completion status
	dcr	a                    ; 1 → 0 = success
	mvi	a,000h               ; (don't affect flags)
	rz                           ; success → return
	jmp	do_recalibrate       ; error (e.g. 77-step limit hit) → retry

; ============================================================
; irq_fdc_handler @ 0xFA7A — Interrupt handler for µPD765
; Called via PIC IR6 → vector at F7F8h → JMP here.
; During the spin-up wait (boot_flag=1): just acknowledges
; the PIC and returns. Otherwise: reads FDC result, issues Sense
; Interrupt Status if needed, sets completion flag.
; ============================================================
irq_fdc_handler:
	push	psw                  ; save registers
	push	b                    ;
	push	h                    ;
		; Check if we're in boot mode (motor spin-up)
	lda	boot_flag            ; boot mode flag
	ana	a                    ; test
	jnz	irq_ack              ; during boot → just acknowledge
		; Normal mode: read FDC result bytes
irq_read_result:
	call	fdc_read_result      ; read result phase from µPD765
	mov	a,b                  ; B = number of result bytes received
	ana	a                    ; any results?
	jz	irq_sense_int        ; no results → need Sense Interrupt Status
		; Check ST0 for errors
	lxi	h,fdc_result_st0     ; first result byte
	mov	a,m                  ; ST0
	rlc                          ; bit 7 → carry (interrupt code bit 1)
	jc	irq_error            ; IC 1x (invalid cmd, ready changed) → error
	rlc                          ; bit 6 → carry (interrupt code bit 0)
	jc	irq_error            ; IC 01 (abnormal termination) → error
		; Success — set completion flag = 1
	mvi	a,1                  ; success
irq_set_flag:
	sta	irq_status           ; set completion flag
irq_ack:
		; Send EOI to 8259 PIC
	mvi	a,066h               ; OCW2: specific EOI, IR6
	out	PORT_PIC_ICW1        ; acknowledge interrupt
	pop	h                    ; restore registers
	pop	b                    ;
	pop	psw                  ;
	ret                          ; return from interrupt

irq_error:
		; Error — set completion flag = 7Fh (error marker)
	mvi	a,07fh               ; error status
	jmp	irq_set_flag         ; set flag and return

; ============================================================
; irq_sense_int @ 0xFAAA — Issue Sense Interrupt Status
; When FDC has no result ready (e.g. after Seek/Recalibrate
; completion), we must send Sense Interrupt Status (08h)
; to read ST0 and acknowledge the interrupt.
; ============================================================
irq_sense_int:
	lxi	h,fdc_cmd_buf        ; command buffer
	mvi	m,FDC_CMD_SENSE_INT  ; 08h = Sense Interrupt Status
	mvi	c,1                  ; 1 byte command
	call	fdc_wait_send        ; wait not-busy, send command
	jmp	irq_read_result      ; read the result

; ============================================================
; fdc_read_result @ 0xFAB7 — Read µPD765 result phase
; Reads bytes from FDC data register while Command Busy.
; Returns: B = number of result bytes read,
;          results stored at fdc_result_buf+1..
; ============================================================
fdc_read_result:
	lxi	h,fdc_result_buf     ; result buffer start
	mvi	b,0                  ; byte counter
fdc_result_loop:
	in	PORT_FDC_MSR         ; read Main Status Register
	rlc                          ; bit 7 (RQM) → carry
	jnc	fdc_result_loop      ; wait for RQM=1
	mov	c,a                  ; save shifted MSR
	ani	020h                 ; MSR bit 4 (CB) is now bit 5 after rlc; mask 20h tests it
	rz                           ; CB=0 → command complete, return
	mov	a,c                  ; restore shifted MSR
	rlc                          ; bit 6 (DIO) → carry
	jnc	fdc_result_loop      ; wait for DIO=1 (FDC→CPU)
	in	PORT_FDC_DATA        ; read result byte
	inx	h                    ; advance buffer pointer
	inr	b                    ; count byte
	mov	m,a                  ; store result
	jmp	fdc_result_loop      ; continue reading

; ============================================================
; fdc_wait_send @ 0xFAD3 — Wait not-busy then send bytes
; Waits for CB=0, then sends C bytes from (HL) to FDC.
; ============================================================
fdc_wait_send:
	in	PORT_FDC_MSR         ; read MSR
	ani	FDC_MSR_CB           ; test Command Busy (bit 4)
	jnz	fdc_wait_send        ; wait until not busy
		; Fall through to fdc_send_bytes

; ============================================================
; fdc_send_bytes @ 0xFADA — Send C bytes from (HL) to µPD765
; Waits for RQM=1 and DIO=0 (CPU→FDC) before each byte.
; ============================================================
fdc_send_bytes:
	in	PORT_FDC_MSR         ; read MSR
	rlc                          ; bit 7 (RQM) → carry
	jnc	fdc_send_bytes       ; wait for RQM=1
	rlc                          ; bit 6 (DIO) → carry
	jc	fdc_send_bytes       ; wait for DIO=0 (CPU→FDC direction)
	mov	a,m                  ; load command byte
	out	PORT_FDC_DATA        ; send to FDC
	inx	h                    ; advance pointer
	dcr	c                    ; decrement count
	jnz	fdc_send_bytes       ; loop until all bytes sent
	ret

; ============================================================
; fdc_send_cmd_wait @ 0xFAED — Send command + wait for IRQ
; Sends the FDC command, then waits for the interrupt handler
; to set the completion flag (irq_status).
; Returns: A = completion status (1=OK, 7Fh=error)
; ============================================================
fdc_send_cmd_wait:
	call	fdc_wait_send        ; wait not-busy, send command bytes
	xra	a                    ; clear completion flag
	sta	irq_status           ; reset to "waiting"
	ei                           ; enable interrupts
wait_for_irq:
	lda	irq_status           ; check completion flag
	ora	a                    ; set?
	jz	wait_for_irq         ; spin until interrupt handler sets it
	ret                          ; return with A = status

; ============================================================
; Data Tables
; ============================================================

; --- Floppy Parameters (for Specify command) ---
; Byte 1 (SRT|HUT): SRT=5 (11ms step), HUT=3 (48ms unload)
; Byte 2 (HLT|ND):  HLT=24 (48ms load), ND=0 (DMA mode)
; (times for an 8 MHz FDC clock; double them at 4 MHz)

floppy_params:
	db	053h                 ; Specify param 1: SRT=5, HUT=3
	db	030h                 ; Specify param 2: HLT=24, ND=0 (DMA)
floppy_geom_rom:
	db	40                   ; total tracks (single-sided)
fdc_read_params:
	db	1                    ; N: bytes/sector code (1 = 256 bytes)
	db	16                   ; EOT: last sector number (16)
	db	32                   ; GPL: gap 3 length (32)
	db	0                    ; DTL: don't care (N ≠ 0)

; ============================================================
; parse_hex @ 0xFB05 — Parse hex number from keyboard
; Takes up to 8 hex digits, building result in HL.
; Terminates on non-hex character or ESC.
; Returns: HL = parsed value (0 if no digit)
;          BC preserved
;          Carry set = ended by a non-hex key other than ESC
;          Carry clear = ESC
; A 9th digit jumps to hex_max_digits with the caller's BC
; still pushed: its ret goes to the address in BC.
; ============================================================
	db	032h                 ; (orphan byte — nothing reads it)
parse_hex:
	push	b                    ; save caller's BC
	lxi	h,0                  ; initialize result = 0
	mvi	b,9                  ; max 9 hex digits
hex_digit_loop:
	call	get_key_echo         ; read key → C (echoed to display)
	mov	a,c                  ; A = typed character
		; Convert ASCII to hex digit value
	sui	'0'                  ; subtract '0'
	jc	hex_end_char         ; < '0' → not a digit
	adi	0e9h                 ; A = char - 'G': carry from 'G' up
	jc	hex_end_char         ; 'G' and above (lowercase too) → end
	adi	6                    ; A = char - 'A'
	jp	hex_valid_digit      ; 'A'-'F': 0-5, positive
	adi	7                    ; A = char - ':': carry for ':' to '@'
	jc	hex_end_char         ; ':' to '@' → end
hex_valid_digit:
	adi	00ah                 ; 'A'-'F' → 10-15; '0'-'9' (F6H-FFH) → 0-9
	ora	a                    ; clear carry (valid digit)
	dcr	b                    ; decrement max digit counter
	jz	hex_max_digits       ; 9th digit → ret pops the pushed BC
		; Shift HL left 4 bits and insert new digit
	dad	h                    ; HL × 2
	dad	h                    ; HL × 4
	dad	h                    ; HL × 8
	dad	h                    ; HL × 16
	ora	l                    ; merge digit into low nibble
	mov	l,a                  ; L = shifted | new digit
	jmp	hex_digit_loop       ; next digit

hex_end_char:
		; Non-hex terminator — check for ESC
	mov	a,c                  ; terminating character
	cpi	CHAR_ESC             ; ESC?
	pop	b                    ; restore caller's BC
	jz	hex_max_digits       ; ESC → return carry=0 (abort)
	stc                          ; set carry (valid number parsed)
	ret                          ; return: HL=number, BC restored, CF=1

hex_max_digits:
	ora	a                    ; clear carry (ESC, or the 9th digit)
	ret                          ; return: CF=0 (9th digit: to BC's address)

; ============================================================
; cmd_terminal @ 0xFB3E — Transparent terminal mode (*)
; Infinite keyboard echo loop. Displays typed characters on
; the 32-char LED display. Wraps on line full, CR resets to
; start. No exit — only hardware reset returns to monitor.
; B counts one ahead after a CR, so a line holds 31 characters
; after a CR and 32 after a wrap (seen in the emulator).
; ============================================================
cmd_terminal:
	mvi	b,9                  ; initial column position (after prompt)
terminal_loop:
	call	get_key              ; wait for keypress → A
	mov	c,a                  ; C = character
	cpi	CHAR_CR              ; CR?
	jz	terminal_newline     ; → reset to line start
	cpi	CHAR_LF              ; LF?
	jz	terminal_newline     ; → same path as CR
	inr	b                    ; advance column counter
	mov	a,b                  ; current column
	cpi	DISP_WIDTH           ; reached 32 (display full)?
	jnz	terminal_echo        ; not full → just echo
	call	clear_line           ; display full → clear line
terminal_newline:
	mvi	b,0                  ; reset column to 0
	call	putchar              ; CR/LF resets cursor; full line: the key
	jmp	terminal_loop        ; continue
terminal_echo:
	call	putchar              ; echo character to display
	jmp	terminal_loop        ; continue

; ============================================================
; cmd_go @ 0xFB66 — Execute at address (G command)
; Parses hex address and jumps to it.
; ============================================================
cmd_go:
	call	parse_hex            ; parse hex address → HL
	jnc	cmd_error            ; ESC → error
	pchl                         ; jump to address

; ============================================================
; cmd_ampersand @ 0xFB6D — Set relocation base (& command)
; Parses hex address and stores as relocation base.
; ============================================================
cmd_ampersand:
	call	parse_hex            ; parse hex address → HL
	jnc	cmd_error            ; ESC → error
	shld	reloc_base           ; store as new relocation base
	jmp	cmd_input            ; back to command input

; ============================================================
; cmd_error @ 0xFB79 — Display error and restart
; Shows '#' error indicator, then returns to main loop.
; ============================================================
cmd_error:
	mvi	c,'#'                ; '#' error character
	call	putchar              ; display it
	jmp	main_loop            ; restart monitor

; ============================================================
; get_key @ 0xFB81 — Wait for keypress from KR3600
; Polls keyboard status port until data available.
; Returns: A = 7-bit ASCII key code
; ============================================================
get_key:
	in	PORT_KBD_STATUS      ; read keyboard status
	rrc                          ; bit 0 (data ready) → carry
	jnc	get_key              ; wait until key available
	in	PORT_KBD_DATA        ; read key data
	ani	KBD_DATA_MASK        ; mask to 7-bit ASCII
	ret

; ============================================================
; Prompt String
; ============================================================

str_portal:
	db	9                    ; length: 9 characters
	db	" PORTAL.."          ; prompt text
	db	000h                 ; (null terminator — not used by print_str)

; ============================================================
; get_key_echo @ 0xFB97 — Read key and echo to display
; Calls get_key then falls through to putchar.
; Returns: C = key code
; ============================================================
get_key_echo:
	call	get_key              ; wait for key → A
	mov	c,a                  ; C = key code
		; Fall through to putchar

; ============================================================
; putchar @ 0xFB9B — Output character to LED display
; Entry: C = character to display
; Handles CR (reset cursor) and LF (clear line).
; Normal characters are placed at cursor position.
; ============================================================
putchar:
	mov	a,c                  ; A = character
	cpi	CHAR_CR              ; CR?
	jz	do_cr                ; → carriage return
	cpi	CHAR_LF              ; LF?
	jz	clear_line           ; → clear line (acts as CR+LF)
		; Normal character — store at cursor position
	push	h                    ; save HL
	lhld	disp_cursor          ; get cursor pointer
	mov	m,c                  ; write character at cursor
	inx	h                    ; advance cursor
	shld	disp_cursor          ; save new position
	mvi	a,CURSOR_CHAR        ; '_' cursor marker
	mov	m,a                  ; place cursor at next position
	call	refresh_display      ; update LED display
	pop	h                    ; restore HL
	ret

; ============================================================
; do_cr @ 0xFBB7 — Handle carriage return
; Clears cursor from current position and resets to column 0.
; ============================================================
do_cr:
	push	h                    ; save HL
	lhld	disp_cursor          ; current cursor position
	mvi	a,' '                ; space (clear cursor mark)
	mov	m,a                  ; erase cursor character
	lxi	h,disp_buf           ; reset to start of display buffer
	shld	disp_cursor          ; cursor = column 0
	mvi	a,CURSOR_CHAR        ; '_' cursor
	mov	m,a                  ; place cursor at start
	call	refresh_display      ; update LED display
	pop	h                    ; restore HL
	ret

; ============================================================
; refresh_display @ 0xFBCC — Update DL1416T LED displays
; Writes all 32 characters from disp_buf to the display
; via I/O ports 9Fh (leftmost) down to 80h (rightmost).
; Uses self-modifying code to patch the OUT port address.
; ============================================================
refresh_display:
	push	h                    ; save registers
	push	b                    ;
	lxi	h,disp_buf           ; display buffer start
	mvi	b,PORT_DISP_LAST     ; starting port = 9Fh (leftmost char)
disp_loop:
	push	h                    ; save buffer pointer
	lxi	h,disp_out_instr+1   ; address of port byte in OUT instruction
	mov	m,b                  ; patch port number (self-modifying!)
	pop	h                    ; restore buffer pointer
	mov	a,m                  ; get character from buffer
disp_out_instr:
	out	PORT_DISP_LAST       ; output to display (port is self-modified)
	inx	h                    ; next buffer position
	dcr	b                    ; next port (decrementing)
	mov	a,b                  ; current port
	cpi	07fh                 ; reached below port 80h?
	jnz	disp_loop            ; continue until all 32 done
	pop	b                    ; restore registers
	pop	h                    ;
	ret

; ============================================================
; clear_line @ 0xFBE7 — Clear display and reset cursor
; Fills display buffer with spaces, places cursor at start,
; and refreshes the LED display.
; ============================================================
clear_line:
	push	psw                  ; save all registers
	push	b                    ;
	push	d                    ;
	push	h                    ;
	mvi	a,' '                ; space character
	lxi	h,disp_buf           ; display buffer
	mvi	c,DISP_WIDTH         ; 32 characters
clear_loop:
	mov	m,a                  ; fill with space
	inx	h                    ; next position
	dcr	c                    ; decrement count
	jnz	clear_loop           ; loop until all 32 cleared
		; Reset cursor to start
	lxi	h,disp_buf           ; buffer start
	mvi	a,CURSOR_CHAR        ; '_' cursor
	mov	m,a                  ; place cursor
	call	refresh_display      ; update LED display
	lxi	h,disp_buf           ; reset cursor pointer
	shld	disp_cursor          ; cursor = column 0
	pop	h                    ; restore all registers
	pop	d                    ;
	pop	b                    ;
	pop	psw                  ;
	ret

; ============================================================
; print_str @ 0xFC0C — Print length-prefixed string
; Entry: HL points to string (first byte = length, then chars)
; ============================================================
print_str:
	push	b                    ; save BC
	push	h                    ; save string pointer
	mov	b,m                  ; B = string length
print_str_loop:
	inx	h                    ; advance to next char
	mov	c,m                  ; C = character
	call	putchar              ; output to display
	dcr	b                    ; decrement count
	jnz	print_str_loop       ; loop until all chars printed
	pop	h                    ; restore HL
	pop	b                    ; restore BC
	ret

; ============================================================
; Padding (ROM 0432H–07FFH)
; The remainder of the ROM image is all zeros. The bootstrap
; copies only the first of them (to FC1Bh); the RAM from
; FC1Bh on is not set by the copy. FC1Bh–FC3Eh hold the
; variables; the sector buffer (FC3Fh–FD3Eh), stack area,
; cursor pointer, and display buffer live beyond.
; ============================================================
	dephase
	db	974 dup (0)          ; pad to match 2048-byte ROM image
