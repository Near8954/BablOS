#include "pic8259.h"

static int pic_auto_eoi = 0;

void init_pic8259(int auto_eoi) {
  pic_auto_eoi = auto_eoi;
  out_byte(command_master, ICW1);
  wait(5);
  out_byte(data_master, ICW2_master);
  wait(5);
  out_byte(data_master, ICW3_master);
  wait(5);
  if (auto_eoi) {
    out_byte(data_master, ICW4_auto);
  } else {
    out_byte(data_master, ICW4_not_auto);
  }
  wait(5);
  out_byte(command_slave, ICW1);
  wait(5);
  out_byte(data_slave, ICW2_slave);
  wait(5);
  out_byte(data_slave, ICW3_slave);
  wait(5);
  if (auto_eoi) {
    out_byte(data_slave, ICW4_auto);
  } else {
    out_byte(data_slave, ICW4_not_auto);
  }
  wait(5);
  out_byte(data_master, interrupt_mask);
  wait(5);
  out_byte(data_slave, interrupt_mask);
}

void pic8259_send_EOI(device d) {
  if (pic_auto_eoi) {
    return;
  }
  if (d >= 8) {
    out_byte(command_slave, 0x20);
    wait(5);
  } 
  out_byte(command_master, 0x20);
}

void pic8259_enable_device(device d, void (*handler)(context* ctx)) {
  u8 vec;

  if (d < 8) {
    vec = ICW2_master + d;
  } else {
    vec = ICW2_slave + (d - 8);
  }

  interrupt_handlers[vec] = handler;

  if (d < 8) {
    u8 mask = in_byte(data_master);
    mask &= ~(1 << d);
    out_byte(data_master, mask);
  } else {
    u8 mask = in_byte(data_slave);
    mask &= ~(1 << (d - 8));
    out_byte(data_slave, mask);

    u8 master_mask = in_byte(data_master);
    master_mask &= ~(1 << 2);
    out_byte(data_master, master_mask);
  }
}



