#include "types.h"
#include "printf.h"
#include "universal_handler.h"
#define command_master 0x20
#define data_master 0x21
#define command_slave 0xA0
#define data_slave 0xA1

// D4=1 starts init, D3=0 selects edge triggering.
// D1=0 enables cascading, D0=1 requires ICW4.
#define ICW1 0b00010001

#define ICW2_master 0x20  // IRQ0-7  -> vectors 0x20-0x27
#define ICW2_slave 0x28   // IRQ8-15 -> vectors 0x28-0x2F

#define ICW3_master 0b00000100  // Slave mask (1 << 2)
#define ICW3_slave 2            // Slave ID (IR2 on master)

#define ICW4_auto 0b00000011      // 8086 mode, automatic EOI
#define ICW4_not_auto 0b00000001  // 8086 mode, manual EOI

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
