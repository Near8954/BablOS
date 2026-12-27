#include "types.h"

#define INTERRUPT_GATE 0x8E
#define TRAP_GATE 0x8F

#pragma pack(push, 1)
typedef struct {
  u32 edi;
  u32 esi;
  u32 ebp;
  u32 esp_at_pusha;
  u32 ebx;
  u32 edx;
  u32 ecx;
  u32 eax;

  u32 gs;
  u32 fs;
  u32 es;
  u32 ds;

  u32 vector;
  u32 error_code;
  u32 eip;
  u32 cs;
  u32 eflags;

  u32 user_esp;
  u32 user_ss;
} context;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct {
  u16 limit;
  u32 base;
} idtr;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct {
  u16 offset1;
  u16 segment_selector;
  u8 reserved;
  u8 type;
  u16 offset2;
} interrupt_descriptor;
#pragma pack(pop)

_Static_assert(sizeof(context) == 76, "context size mismatch");

_Static_assert(sizeof(idtr) == 6, "idtr size mismatch");

_Static_assert(sizeof(interrupt_descriptor) == 8, "interrupt_descriptor size mismatch");

extern u32 interrupt_descriptors_table[256];

typedef void (*handler)(context* ctx);
extern handler interrupt_handlers[256];

void idt_set_gate(u8 vector, u32 handler, u8 type);

void init_interrupts(u8 gate_type);

void print_context(context* ctx);

void universal_handler(context* ctx);

extern void idt_load(idtr* desc);

extern void exp1();

extern void exp2();

extern void exp3();
