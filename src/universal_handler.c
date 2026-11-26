#include "universal_handler.h"
#include "allocator.h"
#include "kernel_panic.h"
interrupt_descriptor* IDT;
extern u32 interrupt_descriptors_table[256];
handler interrupt_handlers[256] = {0};

void idt_set_gate(u8 vector, u32 handler, u8 type) {
  IDT[vector].offset1 = handler & 0xFFFF;
  IDT[vector].segment_selector = 0x08;
  IDT[vector].reserved = 0;
  IDT[vector].type= type; // present 1 dpl 00 fixed 0 D 1 Type 
  IDT[vector].offset2 = (handler >> 16) & 0xFFFF;
}

void init_interrupts(u8 gate_type) {
  IDT = calloc_undead(256 * sizeof(interrupt_descriptor), 8);
  for (u32 i = 0; i < 256; ++i) {
    idt_set_gate(i, interrupt_descriptors_table[i], gate_type);
  }
  idtr descriptor;
  descriptor.base = (u32)IDT;
  descriptor.limit = sizeof(interrupt_descriptor) * 256 - 1;
  idt_load(&descriptor);
}

void print_context(context* ctx) {
  kernel_panic(
      "Kernel panic: unhandled interrupt #%d at %x:%x\n\
  Registers:\n\
      EAX: %x, ECX: %x, EDX: %x, EBX: %x\n\
      ESP: %x, EBP: %x, ESI: %x, EDI: %x\n\
      DS : %x, ES : %x, FS : %x, GS : %x \n\
  Error code:\n\
      common_error_code, value: %x\n\
  EFLAGS:\n\
      value: %x",
      ctx->vector, ctx->cs, ctx->eip, ctx->eax, ctx->ecx, ctx->edx, ctx->ebx,
      ctx->esp_at_pusha, ctx->ebp, ctx->esi, ctx->edi, ctx->ds, ctx->es,
      ctx->fs, ctx->gs, ctx->error_code, ctx->eflags);
}

void universal_handler(context* ctx) {
  u8 vec = ctx->vector;
  if (interrupt_handlers[vec] != 0) {
    interrupt_handlers[vec](ctx);
    return;
  } 
  print_context(ctx);
}