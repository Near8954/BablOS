#include "kernel.h"
#include "tests.h"
#include "allocator.h"
#include "universal_handler.h"

extern void restore_context(context* ctx);

void jump_to_userspace(void* user_process) {
  void* stack = calloc_undead(4096, 16);
  context ctx = {0};

  ctx.cs = 0x18 | 3;  // stone 1

  ctx.ds = 0x20 | 3;
  ctx.es = 0x20 | 3;  // stone 2
  ctx.fs = 0x20 | 3;
  ctx.gs = 0x20 | 3;

  ctx.eip = (u32)user_process;
  ctx.eflags = (1 << 1)  // reserved = 1
             | (1 << 9); // IF = 1
                         // IOPL = 0

  ctx.user_esp = (u32)stack + 4096 - 4; // stone 3
  ctx.user_ss = 0x20 | 3; // stone 1

  restore_context(&ctx);
}

void kernel_entry() {
  lab6_test_10();
}
