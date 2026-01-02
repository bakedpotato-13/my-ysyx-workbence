// main_ui_print.cpp
// Real-time UI printer: continuously prints raw/sync button states, preview, ui_state,
// func_out, A/B, seg0..seg7, led and prints result when ui_state enters the result page.
//
// NOTE: Adjust the included Verilator header below to match the generated top module name
// in your build (e.g. Vtop_alu, Vtop_alu_instant, Vtop_alu_ui_fsm, ...).
#include <nvboard.h>
#include <Vtop_alu.h> // <-- change this to your actual generated header if different
#include <stdio.h>
#include <unistd.h>
#include <stdint.h>
#include <string.h>

static Vtop_alu dut;
void nvboard_bind_all_pins(Vtop_alu* top);

// helpers
static void single_cycle() { dut.clk = 0; dut.eval(); dut.clk = 1; dut.eval(); }
static void reset_cycles(int n) { dut.rst = 1; while (n-- > 0) single_cycle(); dut.rst = 0; }
static int sign_extend4(uint8_t v) { v &= 0xF; return (v & 0x8) ? (int)((int8_t)(v | 0xF0)) : (int)v; }
static const char* func_name(int f) {
  switch (f & 0x7) {
    case 0: return "ADD (A+B)";
    case 1: return "SUB (A-B)";
    case 2: return "NOT A";
    case 3: return "AND";
    case 4: return "OR";
    case 5: return "XOR";
    case 6: return "A<B?";
    case 7: return "A==B?";
    default: return "UNK";
  }
}

int main(int argc, char** argv) {
  nvboard_bind_all_pins(&dut);
  nvboard_init();

  // reset DUT
  reset_cycles(8);

  // prime one cycle to make sure outputs valid
  nvboard_update();
  single_cycle();
  nvboard_update();

  // last-seen values for change detection
  int last_raw_f0 = -1, last_raw_f1 = -1, last_raw_f2 = -1, last_raw_conf = -1;
  int last_db_f0 = -1, last_db_f1 = -1, last_db_f2 = -1, last_db_conf = -1;
  int last_preview = -1, last_ui = -1, last_func = -1;
  uint8_t lastA = 0xFF, lastB = 0xFF, last_out = 0xFF;
  uint8_t last_led = 0xFF;
  uint32_t last_seg[8]; for (int k=0;k<8;k++) last_seg[k] = 0xFFFFFFFF;
  int last_print_loop = 0;

  printf("Realtime UI printer started. Printing changes and periodic snapshot.\n");

  while (1) {
    // propagate GUI -> DUT inputs
    nvboard_update();

    // step one clock so registered outputs update
    single_cycle();

    // read raw and synchronized button signals
    int raw_f0 = (int)(dut.btn_f0 & 1);
    int raw_f1 = (int)(dut.btn_f1 & 1);
    int raw_f2 = (int)(dut.btn_f2 & 1);
    int raw_conf = (int)(dut.btn_confirm & 1);

    int db_f0 = (int)(dut.btn_f0_db & 1);
    int db_f1 = (int)(dut.btn_f1_db & 1);
    int db_f2 = (int)(dut.btn_f2_db & 1);
    int db_conf = (int)(dut.btn_confirm_db & 1);

    // UI state and func info
    int ui_state = (int)(dut.ui_state & 0x3);
    int func_out = (int)(dut.func_out & 0x7);
    int preview = 0;
    // preview_func_out may not exist on every top; check and read if present via name; if not, preview remains 0
    // If your top exports preview_func_out, uncomment the following line:
    // preview = (int)(dut.preview_func_out & 0x7);

    // ALU inputs/outputs and leds
    uint8_t A = (uint8_t)(dut.A & 0xF);
    uint8_t B = (uint8_t)(dut.B & 0xF);
    uint8_t out = (uint8_t)(dut.out & 0xF);
    uint8_t leds = (uint8_t)(dut.led & 0xFF);

    // segments (active-low: 0 = ON). Print raw hex so you can cross-check.
    uint32_t segs[8];
    segs[0] = (uint32_t)(dut.seg0 & 0x7F);
    segs[1] = (uint32_t)(dut.seg1 & 0x7F);
    segs[2] = (uint32_t)(dut.seg2 & 0x7F);
    segs[3] = (uint32_t)(dut.seg3 & 0x7F);
    segs[4] = (uint32_t)(dut.seg4 & 0x7F);
    segs[5] = (uint32_t)(dut.seg5 & 0x7F);
    segs[6] = (uint32_t)(dut.seg6 & 0x7F);
    segs[7] = (uint32_t)(dut.seg7 & 0x7F);

    // change detection
    int changed = 0;
    if (raw_f0 != last_raw_f0 || raw_f1 != last_raw_f1 || raw_f2 != last_raw_f2 || raw_conf != last_raw_conf) changed = 1;
    if (db_f0 != last_db_f0 || db_f1 != last_db_f1 || db_f2 != last_db_f2 || db_conf != last_db_conf) changed = 1;
    if (ui_state != last_ui || func_out != last_func || preview != last_preview) changed = 1;
    if (A != lastA || B != lastB || out != last_out || leds != last_led) changed = 1;
    for (int k=0;k<8;k++) if (segs[k] != last_seg[k]) { changed = 1; break; }

    // periodic print even if no change (every ~200 loops)
    if (changed || (last_print_loop++ % 200 == 0)) {
      printf("RAW: f0=%d f1=%d f2=%d conf=%d | SYNC: f0=%d f1=%d f2=%d conf=%d\n",
             raw_f0, raw_f1, raw_f2, raw_conf, db_f0, db_f1, db_f2, db_conf);
      printf("UI: state=%d func=%d preview=%d | A=0x%X(%d) B=0x%X(%d) OUT=0x%X(%d)\n",
             ui_state, func_out, preview, A, sign_extend4(A), B, sign_extend4(B), out, sign_extend4(out));
      printf("LEDs=0x%02X (led3:0=out, led4=zero, led5=carry, led6=overflow)\n", leds);
      printf("SEGS: ");
      for (int k=0;k<8;k++) printf("SEG%d=0x%02X ", k, (unsigned)segs[k]);
      printf("\n");
      fflush(stdout);
    }

    // If UI just entered result state, print the textual result lines (match previous format)
    static int last_ui_state = -1;
    if (last_ui_state != 2 && ui_state == 2) {
      // compute host-side result according to func_out and signed interpretation of A/B
      int As = sign_extend4(A);
      int Bs = sign_extend4(B);
      int result = 0;
      switch (func_out & 0x7) {
        case 0: result = As + Bs; break;
        case 1: result = As - Bs; break;
        case 2: result = ~As; break;
        case 3: result = As & Bs; break;
        case 4: result = As | Bs; break;
        case 5: result = As ^ Bs; break;
        case 6: result = (As < Bs) ? 1 : 0; break;
        case 7: result = (As == Bs) ? 1 : 0; break;
        default: result = 0; break;
      }
      int result_trunc = result & 0xF;
      printf("=== RESULT (UI->2) ===\n");
      printf("A = 0x%X (signed %d)\n", A, As);
      printf("B = 0x%X (signed %d)\n", B, Bs);
      printf("操作: %s\n", func_name(func_out));
      printf("结果: 0x%X (signed approx %d)\n", result_trunc, sign_extend4(result_trunc));
      fflush(stdout);
    }
    last_ui_state = ui_state;

    // update last seen values
    last_raw_f0 = raw_f0; last_raw_f1 = raw_f1; last_raw_f2 = raw_f2; last_raw_conf = raw_conf;
    last_db_f0 = db_f0; last_db_f1 = db_f1; last_db_f2 = db_f2; last_db_conf = db_conf;
    last_preview = preview; last_ui = ui_state; last_func = func_out;
    lastA = A; lastB = B; last_out = out; last_led = leds;
    for (int k=0;k<8;k++) last_seg[k] = segs[k];

    // small sleep to reduce CPU usage (repeat rate ~500 Hz)
    usleep(2000);
  }

  return 0;
}