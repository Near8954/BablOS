#include "tests.h"
#include "kernel.h"
#include "allocator.h"
#include "kernel_panic.h"
#include "pic8259.h"

#define TEST_10_GATE 0xEE

static volatile int global = 0;

extern void sti(void);

extern u32 get_esp(void);

extern u8 code_kernel_descriptor[8];

extern void print(int x);

void test(void) {
  const size_t sizes[] = {13, 128, 47, 512, 1024, 7};
  const size_t aligns[] = {4, 16, 8, 64, 32, 16};
  const size_t test_cases_count = sizeof(sizes) / sizeof(sizes[0]);
  size_t i = 0;
  while (1) {
    size_t sz = sizes[i % test_cases_count];
    size_t al = aligns[i % test_cases_count];
    void* ptr = malloc_undead(sz, al);
    if (ptr == NULL) {
      kernel_panic("Out of memory in undead arena! Req: %d bytes, align %d\n", sz, al);
    }
    printf("Allocated %d bytes (align %d) at %x\n", sz, al, (unsigned int)ptr);
    ++i;
  }
}

static void timer_handler(context* ctx) {

  printf("%d ", global++);
  //print_context(ctx);
  pic8259_send_EOI(TIMER);
  //infloop();
}

static void keyboard_handler(context* ctx) {
  print_context(ctx);
  pic8259_send_EOI(KEYBOARD);
}

void test_4(void) {
  init_printer();
  init_interrupts(INTERRUPT_GATE);
  init_pic8259(1);
  pic8259_enable_device(TIMER, timer_handler);
  //pic8259_enable_device(KEYBOARD, keyboard_handler);
  sti();
  infloop();
}


static void init_test(void) {
  init_printer();
  init_interrupts(INTERRUPT_GATE);
  init_pic8259(1);
}

static void user_process_1(void) {
  infloop();
}

static void user_process_2(void) {
  printf("2286661337");
  infloop();
}

static void user_process_3(void) {
  while (1) {
    printf("%d ", global);
    global += 1;
  }
}

static void user_process_4(void) {
  printf("%x", get_esp());
  infloop();
}

static void user_process_5(void) {
  cli();
  infloop();
}

static void user_process_8(void) {
  global = 1;
  while (1) {
    printf("%d ", global);
    global += 1;
    //for (volatile int i = 0; i < 1000000; ++i) {}
  }
}

static void user_process_9(void) {
  code_kernel_descriptor[5] &= ~(1 << 7);
}

static void user_process_10(void) {
  while (1) {
    print(global);
    global += 1;
  }
}

static void lab6_test_6_timer_handler(context* ctx) {
  printf("%x", ctx->user_esp);
  infloop();
}

static void lab6_test_7_timer_handler(context* ctx) {
  global = 0;
}

static void lab6_test_9_timer_handler(context* ctx) {

}

static void lab6_test_10_0x30_handler(context* ctx) {
  printf("%d ", ctx->eax);
}

void lab6_test_1(void) {
  init_test();
  jump_to_userspace(user_process_1);
}

void lab6_test_2(void) {
  init_test();
  jump_to_userspace(user_process_2);
}

void lab6_test_3(void) {
  init_test();
  jump_to_userspace(user_process_3);
}

void lab6_test_4(void) {
  init_test();
  jump_to_userspace(user_process_4);
}

void lab6_test_5(void) {
  init_test();
  jump_to_userspace(user_process_5);
}

void lab6_test_6(void) {
  init_test();
  pic8259_enable_device(TIMER, lab6_test_6_timer_handler);
  jump_to_userspace(user_process_3);
}

void lab6_test_7(void) {
  init_test();
  pic8259_enable_device(TIMER, lab6_test_7_timer_handler);
  jump_to_userspace(user_process_3);
}

void lab6_test_8(void) {
  init_test();
  pic8259_enable_device(TIMER, lab6_test_7_timer_handler);
  jump_to_userspace(user_process_8);
}

void lab6_test_9(void) {
  init_test();
  pic8259_enable_device(TIMER, lab6_test_9_timer_handler);
  jump_to_userspace(user_process_9);
}

void lab6_test_10(void) {
  init_test();
  idt_set_gate(0x30, interrupt_descriptors_table[0x30], TEST_10_GATE);
  interrupt_handlers[0x30] = lab6_test_10_0x30_handler;
  pic8259_enable_device(TIMER, lab6_test_7_timer_handler);
  jump_to_userspace(user_process_10);
}
