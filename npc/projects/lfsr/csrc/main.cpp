#include <nvboard.h>
#include <Vlfsr_top.h>
#include <stdio.h>
#include <unistd.h>
#include <stdint.h>

static Vlfsr_top dut;
void nvboard_bind_all_pins(Vlfsr_top* top);

static void single_cycle() {
  dut.clk = 0; dut.eval();
  dut.clk = 1; dut.eval();
}

static void reset_cycles(int n) {
  dut.rstn = 0;
  while (n-- > 0) single_cycle();
  dut.rstn = 1;
}

int main(int argc, char** argv) {
  nvboard_bind_all_pins(&dut);
  nvboard_init();

  // init signals
  dut.clk = 0;
  dut.rstn = 1;
  dut.btn_raw = 0; // assume released (active-low)
  single_cycle();
  reset_cycles(10);

  printf("LFSR demo (internal debouncer). Press button to step LFSR.\n");

  int print_ctr = 0;
  while (1) {
    nvboard_update(); // update dut.btn etc from GUI/external
    single_cycle();

    // print more frequently for debugging
    if ((++print_ctr & 31) == 0) {
      uint8_t raw_btn = (uint8_t)dut.btn_raw;
      uint8_t deb = (uint8_t)dut.btn_sync_out;
      uint8_t step = (uint8_t)dut.step_pulse_out;
      uint8_t rawedge = (uint8_t)dut.raw_edge_out;
      uint8_t leds = (uint8_t)dut.led;
      uint8_t s0 = (uint8_t)dut.seg0;
      uint8_t s1 = (uint8_t)dut.seg1;
      printf("raw_btn=%d deb=%d step=%d raw_edge=%d LFSR=0x%02X LEDs=0x%02X SEG0=0x%02X SEG1=0x%02X\n",
             raw_btn, deb, step, rawedge, leds, leds, s0, s1);
      fflush(stdout);
    }

    // if step occurred, print event immediately
    if (dut.step_pulse_out) {
      printf("[EVENT] step pulse -> LFSR advanced to 0x%02X\n", (uint8_t)dut.led);
      fflush(stdout);
    }

    usleep(2000);
  }

  nvboard_quit();
  return 0;
}