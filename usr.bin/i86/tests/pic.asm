; Copyright (c) 2026 GizmoBSD
;
; Redistribution and use in source and binary forms, with or without
; modification, are permitted provided that the following conditions are met:
; 1. Redistributions of source code must retain the above copyright notice,
;    this list of conditions and the following disclaimer.
; 2. Redistributions in binary form must reproduce the above copyright notice,
;    this list of conditions and the following disclaimer in the documentation
;    and/or other materials provided with the distribution.
; 3. Neither the name of the copyright holder nor the names of its contributors
;    may be used to endorse or promote products derived from this software
;    without specific prior written permission.
;
; THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
; AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
; IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
; ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
; LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
; CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
; SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
; INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
; CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
; ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
; POSSIBILITY OF SUCH DAMAGE.
;
; The guest of the interrupt controller and keyboard latch test
; (tests/check.py): a boot sector that drives the 8259 at ports 20h and 21h,
; COM1's receive interrupt in loopback as the request on line 4, and the keyboard's
; ports 60h and 64h. Assemble with
;
;	nasm -f bin -o pic.bin pic.asm
;
; pic.hexdump is the assembled program, 32 bytes a line. It prints three
; bytes in hexadecimal: how many spurious interrupts (vector 0Fh) a masked
; pending request raised (SPUR, 00); the in-service register the line 4
; handler read, after a first initialization selected automatic end of
; interrupt and a second one without a fourth word left it off (ISR, 10);
; and the byte port 60h holds four ticks after a key arrived with line 1
; masked (KEY, 1E, the press of "a" and not its release).

	bits 16
	cpu 8086
	org 0x7c00

start:	cli
	xor ax, ax
	mov ds, ax
	mov ss, ax
	mov sp, 0x7c00
	cld
	mov word [0x0c * 4], line4
	mov [0x0c * 4 + 2], ax
	mov word [0x0f * 4], spur
	mov [0x0f * 4 + 2], ax
	mov al, 0x13		; one controller, a fourth word follows
	out 0x20, al
	mov al, 0x08		; vectors from 08h
	out 0x21, al
	mov al, 0x03		; 8086 mode, automatic end of interrupt
	out 0x21, al
	mov al, 0x12		; one controller, no fourth word
	out 0x20, al
	mov al, 0x08
	out 0x21, al
	mov al, 0xff		; every line masked
	out 0x21, al
	mov dx, 0x3fc		; COM1: loopback and OUT2, the receive
	mov al, 0x18		; interrupt, then a byte sent to itself
	out dx, al
	mov dx, 0x3f9
	mov al, 0x01
	out dx, al
	mov dx, 0x3f8
	out dx, al
	sti
	nop
	nop
	cli
	mov al, 0xef		; line 4 alone
	out 0x21, al
	sti
	nop
	nop
	cli
	mov dx, 0x3f9
	xor al, al
	out dx, al
	mov al, 0x02		; every line but the keyboard's
	out 0x21, al
	sti
.wait:	mov ah, 0x01		; asking for a key is what types one
	int 0x16
	in al, 0x64
	test al, 1
	jz .wait
	mov bx, [0x046c]
.ticks:	mov ax, [0x046c]
	sub ax, bx
	cmp ax, 4
	jb .ticks
	in al, 0x60
	mov [key], al
	mov si, m_spur
	mov al, [nspur]
	call line
	mov si, m_isr
	mov al, [isr]
	call line
	mov si, m_key
	mov al, [key]
	call line
	cli
	hlt

line4:	push ax
	mov al, 0x0b		; the next read of port 20h: in service
	out 0x20, al
	in al, 0x20
	mov [cs:isr], al
	mov al, 0x20		; end of interrupt
	out 0x20, al
	pop ax
	iret

spur:	inc byte [cs:nspur]
	iret

; The label at si, al in two hexadecimal digits and a new line.
line:	push ax
.label:	lodsb
	test al, al
	jz .value
	call putc
	jmp .label
.value:	pop ax
	push ax
	mov cl, 4
	shr al, cl
	call digit
	pop ax
	call digit
	mov al, 13
	call putc
	mov al, 10
putc:	mov ah, 0x0e
	mov bx, 7
	int 0x10
	ret
digit:	and al, 0x0f
	add al, '0'
	cmp al, '9'
	jbe putc
	add al, 'A' - '0' - 10
	jmp putc

nspur:	db 0
isr:	db 0xff
key:	db 0
m_spur:	db "SPUR ", 0
m_isr:	db "ISR ", 0
m_key:	db "KEY ", 0

	times 510 - ($ - $$) db 0
	dw 0xaa55
