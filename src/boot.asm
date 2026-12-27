[BITS 16]

%assign SECTORS (N + 511) / 512

cli
xor ax, ax ; ax = 0
mov ss, ax ; stack segment = 0
mov ds, ax
mov sp, 0x7C00 ; stack grows down from 0000:7C00

mov si, SECTORS
; first read destination ES:BX = 0000:7E00
mov es, ax
mov bx, 0x7E00

mov ch, 0 ; cylinder 0..79
mov dh, 0 ; head 0..1
mov cl, 1 ; skip boot sector 1 on the first track

; advance sector, then head, then cylinder

.loop:
  cmp cl, 18 ; BIOS sectors are numbered 1..18
  jge .change_head ; switch heads after sector 18
  inc cl     ; start each new track at sector 1

  mov ah, 0x2
  mov al, 1

  int 0x13
  jc .disk_error ; BIOS sets CF on read failure

  ; advance ES:BX by one sector while keeping BX fixed
  mov ax, es
  add ax, 0x0020 ; 32 paragraphs = 512 bytes
  mov es, ax


  dec si
  jz setup_pm
  jmp .loop

.change_cylinder:
  inc ch
  mov dh, 0
  mov cl, 0
  jmp .loop


.change_head:
  cmp dh, 1
  jge .change_cylinder
  inc dh
  mov cl, 0
  jmp .loop

; repeatedly print 'E' on disk error
.disk_error:
  mov ah, 0x0E
  mov al, 'E'
  int 0x10
  jmp .disk_error


setup_pm:
  lgdt [gdt_descriptor]
  cld

  mov eax, cr0
  or eax, 0x1
  mov cr0, eax

  jmp 0x8:next


[BITS 32]
next:

mov ax, 0x10
mov ds, ax
mov ss, ax
mov es, ax
mov fs, ax
mov gs, ax

; fill in the three TSS base fields before loading TR
mov eax, tss

mov [tss_descriptor + 2], ax  ; base[15:0]
shr eax, 16
mov [tss_descriptor + 4], al  ; base[23:16]
mov [tss_descriptor + 7], ah  ; base[31:24]

mov ax, 0x28 ; TSS selector (GDT index 5, RPL 0)
ltr ax       ; load the task register and mark the TSS busy

[EXTERN kernel_entry]
call kernel_entry

[GLOBAL cli]
cli:
  cli
  ret

[GLOBAL sti]
sti:
  sti
  ret

[GLOBAL get_esp]
get_esp:
  mov eax, esp
  ret

[GLOBAL infloop]
infloop:
  jmp infloop

align 8

gdt_start:
null_descriptor:
  dq 0x0        ; reserved null descriptor
[GLOBAL code_kernel_descriptor]
code_kernel_descriptor:
  dw 0xFFFF     ; limit[15:0]
  dw 0x0        ; base[15:0]
  db 0x0        ; base[23:16]
  db 10011010b  ; access: present, DPL 0, readable code
  db 11001111b  ; flags: 4 KiB granularity, 32-bit default operand size | limit[19:16]
  db 0x0        ; base[31:24]

data_kernel_descriptor:
  dw 0xFFFF     ; limit[15:0]
  dw 0x0        ; base[15:0]
  db 0x0        ; base[23:16]
  db 10010010b  ; access: present, DPL 0, writable data
  db 11001111b  ; flags: 4 KiB granularity, 32-bit stack pointer when loaded into SS | limit[19:16]
  db 0x0        ; base[31:24]

code_user_descriptor:
  dw 0xFFFF     ; limit[15:0]
  dw 0x0        ; base[15:0]
  db 0x0        ; base[23:16]
  db 11111010b  ; access: present, DPL 3, readable code
  db 11001111b  ; flags: 4 KiB granularity, 32-bit default operand size | limit[19:16]
  db 0x0        ; base[31:24]

data_user_descriptor:
  dw 0xFFFF     ; limit[15:0]
  dw 0x0        ; base[15:0]
  db 0x0        ; base[23:16]
  db 11110010b  ; access: present, DPL 3, writable data
  db 11001111b  ; flags: 4 KiB granularity, 32-bit stack pointer when loaded into SS | limit[19:16]
  db 0x0        ; base[31:24]

[GLOBAL tss_descriptor]
tss_descriptor:
  dw tss_end - tss - 1  ; limit[15:0]
  dw 0x0                ; base[15:0]
  db 0x0                ; base[23:16]
  db 10001001b          ; access: present, DPL 0, available 32-bit TSS
  db 00000000b          ; flags: byte granularity | limit[19:16]
  db 0x0                ; base[31:24]

gdt_end:

tss:
  dd 0x0        ; previous TSS selector and reserved word
  dd 0x7C00     ; ESP0 for entry into ring 0
  dw 0x10       ; SS0 selects the kernel data segment

  times 102-($-tss) db 0 ; zero bytes 10..101, including the reserved word after SS0
  dw tss_end - tss        ; I/O map offset = TSS size (no bitmap)
tss_end:

gdt_descriptor:
  dw gdt_end - gdt_start - 1  ; GDT size in bytes minus one
  dd gdt_start                ; GDT linear address

times 510-($-$$) db 0
dw 0xAA55
