#include <nvboard.h>
#include <Vtop.h>
#include <cstdio>
#include <cstdint>
#include <unistd.h>
#include <termios.h>
#include <sys/select.h>

static Vtop dut;

void nvboard_bind_all_pins(Vtop* top);

static void single_cycle() {
  dut.clk = 0; dut.eval();
  dut.clk = 1; dut.eval();
}

static void reset(int n) {
  dut.rst = 1;
  while (n -- > 0) single_cycle();
  dut.rst = 0;
}

// set terminal to non-canonical mode so a single keypress is available without Enter
static struct termios saved_term;
static bool term_saved = false;
static void set_terminal_raw(bool enable) {
  if (enable) {
    if (!term_saved) {
      if (tcgetattr(STDIN_FILENO, &saved_term) == 0) {
        struct termios t = saved_term;
        t.c_lflag &= ~(ICANON | ECHO); // disable canonical mode & echo
        t.c_cc[VMIN] = 0; // return immediately with <= requested bytes
        t.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSANOW, &t);
        term_saved = true;
      }
    }
  } else {
    if (term_saved) {
      tcsetattr(STDIN_FILENO, TCSANOW, &saved_term);
      term_saved = false;
    }
  }
}

// check if stdin has any data waiting
static bool stdin_has_input() {
  fd_set fds;
  FD_ZERO(&fds);
  FD_SET(STDIN_FILENO, &fds);
  struct timeval tv;
  tv.tv_sec = 0;
  tv.tv_usec = 0;
  int r = select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv);
  return (r > 0) && FD_ISSET(STDIN_FILENO, &fds);
}

int main() {
  nvboard_bind_all_pins(&dut);
  nvboard_init();

  reset(10);

  int cycle = 0;
  while (1) {
    // print current PC (instruction index) each cycle
    uint32_t cur_pc = dut.pc;
    printf("cycle %d: PC = %u (inst addr 0x%x)\n", cycle, cur_pc, cur_pc * 4);

    nvboard_update();
    single_cycle();

    cycle++;

    if (dut.halt) {
      // read displayed 7-seg outputs (raw bits)
      printf("CPU halted at cycle %d, final PC=%u, seg1=0x%02x seg0=0x%02x\n",
             cycle, dut.pc, (unsigned)dut.seg1, (unsigned)dut.seg0);

      // keep updating NVBoard so the display stays visible, and wait for a single keypress to exit
      printf("Press any key to exit (press once)...\n");
      set_terminal_raw(true);
      while (1) {
        nvboard_update();
        single_cycle();
        if (stdin_has_input()) {
          char c;
          if (read(STDIN_FILENO, &c, 1) > 0) {
            break;
          }
        }
        // small sleep to avoid busy loop (10ms)
        usleep(10000);
      }
      set_terminal_raw(false);
      break;
    }

    if (cycle > 2000) {
      printf("Max cycles reached, abort\n");
      break;
    }
  }

  return 0;
}