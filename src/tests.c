#include "tests.h"
#include "allocator.h"
#include "kernel_panic.h"
#include "pic8259.h"

static volatile int global = 0;

extern void sti(void);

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

#define MANUAL_EOI 0
#define AUTO_EOI 1
#define NESTING_LIMIT 15
#define KEYBOARD_PORT 0x60

static void start_test(u8 gate, int auto_eoi, handler timer, handler keyboard) {
  init_printer();
  init_interrupts(gate);
  init_pic8259(auto_eoi);
  global = 0;
  if (timer) {
    pic8259_enable_device(TIMER, timer);
  }
  if (keyboard) {
    pic8259_enable_device(KEYBOARD, keyboard);
  }
  sti();
}

static void count_ticks(context* ctx) {
  printf("%d ", global++);
}

static void reset_counter(context* ctx) {
  global = 0;
}

static void count_forever(void) {
  while (1) {
    printf("%d ", global++);
  }
}

static void count_and_ack(context* ctx) {
  count_ticks(ctx);
  pic8259_send_EOI(TIMER);
}

// Test 9 deliberately keeps every interrupted stack frame.
static void nest_forever(context* ctx) {
  count_and_ack(ctx);
  sti();
  infloop();
}

static void nest_manual(context* ctx) {
  count_ticks(ctx);
  if (global < NESTING_LIMIT) {
    pic8259_send_EOI(TIMER);
    sti();
  }
  infloop();
}

static void nest_trap(context* ctx) {
  count_ticks(ctx);
  if (global < NESTING_LIMIT) {
    pic8259_send_EOI(TIMER);
  }
  infloop();
}

static void nest_auto(context* ctx) {
  count_ticks(ctx);
  if (global < NESTING_LIMIT) {
    sti();
  }
  infloop();
}

static void print_key(context* ctx) {
  printf("key=%x ", (unsigned int)in_byte(KEYBOARD_PORT));
}

static void print_key_and_ack(context* ctx) {
  print_key(ctx);
  pic8259_send_EOI(KEYBOARD);
}

static void stop_on_timer(context* ctx) {
  printf("%d ", global);
  infloop();
}

static void stop_on_key(context* ctx) {
  print_key(ctx);
  infloop();
}

static void nest_on_key(context* ctx) {
  print_key(ctx);
  sti();
  infloop();
}

static u8 rtc_seconds(void) {
  out_byte(0x70, 0x00);
  return in_byte(0x71);
}

// The timer is masked, so wait for three changes of the RTC seconds field.
static void delay(void) {
  u8 previous = rtc_seconds();
  for (int i = 0; i < 3; ++i) {
    u8 current;
    do {
      current = rtc_seconds();
    } while (current == previous);
    previous = current;
  }
}

static void mask_timer_and_wait(context* ctx) {
  out_byte(data_master, in_byte(data_master) | (1 << TIMER));
  printf("Delay 1 (IF=0)\n");
  delay();
  printf("Delay 1 ended\n");
  sti();
  printf("Delay 2 (IF=1)\n");
  delay();
  printf("Delay 2 ended\n");
  printf("Done\n");
}

void lab5_test_1(void) {
  start_test(INTERRUPT_GATE, MANUAL_EOI, NULL, NULL);
  infloop();
}

void lab5_test_2(void) {
  start_test(INTERRUPT_GATE, MANUAL_EOI, print_context, NULL);
  infloop();
}

void lab5_test_3(void) {
  start_test(INTERRUPT_GATE, MANUAL_EOI, NULL, print_context);
  infloop();
}

void lab5_test_4(void) {
  start_test(INTERRUPT_GATE, AUTO_EOI, count_ticks, NULL);
  infloop();
}

void lab5_test_5(void) {
  start_test(INTERRUPT_GATE, AUTO_EOI, reset_counter, NULL);
  count_forever();
}

void lab5_test_6(void) {
  start_test(INTERRUPT_GATE, AUTO_EOI, count_ticks, NULL);
  count_forever();
}

void lab5_test_7(void) {
  start_test(INTERRUPT_GATE, MANUAL_EOI, count_ticks, NULL);
  infloop();
}

void lab5_test_8(void) {
  start_test(INTERRUPT_GATE, MANUAL_EOI, count_and_ack, NULL);
  infloop();
}

void lab5_test_9(void) {
  start_test(INTERRUPT_GATE, MANUAL_EOI, nest_forever, NULL);
  infloop();
}

void lab5_test_10(void) {
  start_test(INTERRUPT_GATE, MANUAL_EOI, nest_manual, NULL);
  infloop();
}

void lab5_test_11(void) {
  start_test(TRAP_GATE, MANUAL_EOI, nest_trap, NULL);
  infloop();
}

void lab5_test_12(void) {
  start_test(INTERRUPT_GATE, AUTO_EOI, nest_auto, NULL);
  infloop();
}

void lab5_test_13(void) {
  start_test(INTERRUPT_GATE, AUTO_EOI, NULL, print_key);
  infloop();
}

void lab5_test_14(void) {
  start_test(INTERRUPT_GATE, AUTO_EOI, count_ticks, print_key);
  infloop();
}

void lab5_test_15(void) {
  start_test(INTERRUPT_GATE, AUTO_EOI, stop_on_timer, print_key);
  infloop();
}

void lab5_test_16(void) {
  start_test(INTERRUPT_GATE, AUTO_EOI, count_ticks, stop_on_key);
  infloop();
}

void lab5_test_17(void) {
  start_test(INTERRUPT_GATE, AUTO_EOI, count_ticks, nest_on_key);
  infloop();
}

void lab5_test_18(void) {
  start_test(TRAP_GATE, MANUAL_EOI, stop_on_timer, print_key_and_ack);
  infloop();
}

void lab5_test_19(void) {
  start_test(TRAP_GATE, MANUAL_EOI, count_and_ack, stop_on_key);
  infloop();
}

void lab5_test_20(void) {
  start_test(INTERRUPT_GATE, AUTO_EOI, mask_timer_and_wait, stop_on_key);
  infloop();
}
