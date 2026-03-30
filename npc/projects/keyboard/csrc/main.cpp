#include <nvboard.h>
#include <Vtop_keyboard.h> // 改为生成的顶层名
#include <stdio.h>
#include <unistd.h>
#include <stdint.h>
#include <inttypes.h>
#include <string>

// forward binder (provided by your nvboard binding)
void nvboard_bind_all_pins(Vtop_keyboard* top);

static Vtop_keyboard dut;

static void single_cycle() { dut.clk = 0; dut.eval(); dut.clk = 1; dut.eval(); }
static void reset_cycles(int n) { dut.rst = 1; while (n-- > 0) single_cycle(); dut.rst = 0; }

// map active-low 7-bit pattern to nibble (returns -1 if unknown)
static int seg_to_nibble(uint8_t seg) {
  // bit order a..g left->right, active-low pattern as in Verilog
  const uint8_t map[16] = {
    0x01, // 0 -> 0b0000001
    0x4F, // 1 -> 0b1001111
    0x12, // 2 -> 0b0010010
    0x06, // 3 -> 0b0000110
    0x4C, // 4 -> 0b1001100
    0x24, // 5 -> 0b0100100
    0x20, // 6 -> 0b0100000
    0x0F, // 7 -> 0b0001111
    0x00, // 8 -> 0b0000000
    0x0C, // 9 -> 0b0001100
    0x08, // A -> 0b0001000
    0xC0, // b -> 0b1100000
    0x31, // C -> 0b0110001
    0x42, // d -> 0b1000010
    0x30, // E -> 0b0110000
    0x38  // F -> 0b0111000
  };
  for (int i=0;i<16;i++) if (map[i] == seg) return i;
  return -1;
}

int main(int argc, char** argv) {
  nvboard_bind_all_pins(&dut);
  nvboard_init();

  // reset
  reset_cycles(8);

  // prime one cycle
  nvboard_update();
  single_cycle();
  nvboard_update();

  uint8_t last_seg[8];
  for (int i=0;i<8;i++) last_seg[i]=0xFF;
  uint16_t last_press = 0xFFFF;
  uint8_t last_ascii = 0xFF, last_sc = 0xFF;
  uint8_t last_key_down = 0xFF;
  int loop = 0;

  printf("Realtime PS/2 printer (debug). seg0 rightmost. Press keys in NVBoard PS/2 keyboard.\n");

  while (1) {
    nvboard_update();
    single_cycle();

    uint8_t seg[8];
    seg[0] = dut.seg0 & 0x7F;
    seg[1] = dut.seg1 & 0x7F;
    seg[2] = dut.seg2 & 0x7F;
    seg[3] = dut.seg3 & 0x7F;
    seg[4] = dut.seg4 & 0x7F;
    seg[5] = dut.seg5 & 0x7F;
    seg[6] = dut.seg6 & 0x7F;
    seg[7] = dut.seg7 & 0x7F;

    uint16_t press = dut.press_count & 0xFFFF;
    uint8_t ascii = dut.disp_ascii & 0xFF;
    uint8_t sc = dut.disp_scancode & 0xFF;
    uint8_t kd = dut.key_down & 0x1;
    uint8_t leds = dut.led & 0xFF;

    int changed = 0;
    if (press != last_press) changed = 1;
    if (ascii != last_ascii) changed = 1;
    if (sc != last_sc) changed = 1;
    if (kd != last_key_down) changed = 1;
    for (int i=0;i<8;i++) if (seg[i] != last_seg[i]) { changed = 1; break; }

    if (changed || (loop++ % 200 == 0)) {
      printf("PRESS=%5u ASCII=0x%02X SC=0x%02X KEYDOWN=%d LED=0x%02X\n", press, ascii, sc, kd, leds);
      printf("SEGS: ");
      for (int i=7;i>=0;i--) printf("SEG%d=0x%02X ", i, seg[i]); // print leftmost first for humans
      printf("  DISPLAY_HEX: ");
      // decode segs to hex nibbles
      for (int d=5; d>=0; d--) {
        int nv = seg_to_nibble(seg[d]);
        if (nv>=0 && nv<=0xF) printf("%X", nv); else printf(".");
      }
      printf("\n");
      fflush(stdout);
    }

    last_press = press; last_ascii = ascii; last_sc = sc; last_key_down = kd;
    for (int i=0;i<8;i++) last_seg[i] = seg[i];

    //usleep(2000);
  }

  
  return 0;
}