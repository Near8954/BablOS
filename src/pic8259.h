#include "types.h"
#include "printf.h"
#include "universal_handler.h"
#define command_master 0x20
#define data_master 0x21
#define command_slave 0xA0
#define data_slave 0xA1
#define ICW1 0b00010001
#define ICW2_master 0x20
#define ICW3_master 0b00000100
#define ICW4_auto 0b00000011 // 000000 auto EOI 1
#define ICW4_not_auto 0b00000001
#define ICW2_slave 0x28
#define ICW3_slave 2

#define interrupt_mask 0xFF

extern void infloop();

typedef enum {
  TIMER = 0,
  KEYBOARD = 1
} device;


#define wait(cycles) \
  for (int i = 0; i < cycles; ++i) { \
    out_byte(0x80, 1);\
  }\

extern void out_byte(u16 port, u8 value);
extern u8 in_byte(u16 port);

void init_pic8259(int auto_eoi);

void pic8259_send_EOI(device d);

void pic8259_enable_device(device d, void(*handler)(context* ctx));
