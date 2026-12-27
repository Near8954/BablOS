[BITS 32]


%macro TR_NOERR 1
[GLOBAL tr_%1]

tr_%1:
    push dword 0       ; default error_code
    push dword %1      ; vector number
    jmp save_context
%endmacro

%macro TR_ERR 1
[GLOBAL tr_%1]

tr_%1:
    push dword %1      ; vector number
    jmp save_context
%endmacro


%assign i 0

%rep 256

    %if i = 8 || i = 10 || i = 11 || i = 12 || i = 13 || i = 14 || i = 17
        TR_ERR i
    %else
        TR_NOERR i
    %endif

    %assign i i + 1

%endrep

[GLOBAL interrupt_descriptors_table]
interrupt_descriptors_table:
%assign i 0
%rep 256
    dd tr_%+ i
    %assign i i + 1
%endrep

[global idt_load]
idt_load:
  mov eax, [esp + 4]
  lidt [eax]
  ret

[EXTERN universal_handler]

[GLOBAL out_byte] ; void out_byte(port, value)
out_byte:
    mov dx, [esp + 4]
    mov al, [esp+8]
    out dx, al
    ret

[GLOBAL in_byte] ; u8 (value) in_byte(port)
in_byte:
    mov dx, [esp+4]
    in al, dx
    movzx eax, al
    ret


[GLOBAL save_context]
save_context:
  push ds
  push es
  push fs
  push gs
  pusha

  cld

  mov ax, 0x10
  mov ds, ax
  mov es, ax
  mov fs, ax
  mov gs, ax

  mov ebx, esp

  and esp, -16
  sub esp, 12
  push ebx

  call universal_handler

  mov esp, ebx
  popa
  pop gs
  pop fs
  pop es
  pop ds
  add esp, 8

  iret

[GLOBAL restore_context]
restore_context:
  mov esp, [esp + 4]

  popa

  pop gs
  pop fs
  pop es
  pop ds

  add esp, 8  ; skip vector and error_code

  iret


[GLOBAL exp1]
exp1:
    mov eax, 0x11111111
    mov ebx, 0x22222222
    mov ecx, 0x33333333
    mov edx, 0x44444444
    mov esi, 0x55555555
    mov edi, 0x66666666
    mov ebp, 0x77777777
  mov eax, 1
  xor edx, edx
  mov ebx, 0
  div ebx
  ret

[GLOBAL exp2]
exp2:
    mov eax, 0x11111111
    mov ebx, 0x22222222
    mov ecx, 0x33333333
    mov edx, 0x44444444
    mov esi, 0x55555555
    mov edi, 0x66666666
    mov ebp, 0x77777777

    int 0x30
    ret

[GLOBAL exp3]
exp3:
    mov eax, 0x11111111
    mov ebx, 0x22222222
    mov ecx, 0x33333333
    mov edx, 0x44444444
    mov esi, 0x55555555
    mov edi, 0x66666666
    mov ebp, 0x77777777

    sti
    .loop:
        jmp .loop

[GLOBAL print]
print:
  mov eax, [esp + 4]
  int 0x30
  ret