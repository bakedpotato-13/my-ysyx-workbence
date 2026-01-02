#include <nvboard.h>
#include <Vtop_priority_encoder.h>
#include <time.h>
#include <stdio.h>
#include <unistd.h>

static Vtop_priority_encoder dut;
void nvboard_bind_all_pins(Vtop_priority_encoder* top);

static inline double now_ms() {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

static void single_cycle() {
  dut.clk = 0; dut.eval();
  dut.clk = 1; dut.eval();
}

static void reset(int n) {
  dut.rst = 1;
  while (n-- > 0) single_cycle();
  dut.rst = 0;
}

int main() {
  nvboard_bind_all_pins(&dut);
  nvboard_init();
  reset(5);

  const double report_interval_s = 1.0; // 每秒报告一次统计
  double window_start = now_ms();
  double last_report = window_start;
  long loops = 0;

  // stats accumulators (ms)
  double acc_update1 = 0.0, acc_cycle = 0.0, acc_update2 = 0.0;
  long long max_update1 = 0, max_cycle = 0, max_update2 = 0;

  printf("Profiler start. Press Ctrl-C to stop.\n");

  while (1) {
    double t0 = now_ms();
    double u1_start = now_ms();
    nvboard_update(); // read inputs
    double u1_end = now_ms();

    double c_start = now_ms();
    single_cycle(); // eval
    double c_end = now_ms();

    double u2_start = now_ms();
    nvboard_update(); // write outputs
    double u2_end = now_ms();

    double d_update1 = u1_end - u1_start;
    double d_cycle   = c_end - c_start;
    double d_update2 = u2_end - u2_start;

    acc_update1 += d_update1;
    acc_cycle   += d_cycle;
    acc_update2 += d_update2;

    if (d_update1 > max_update1) max_update1 = (long long)d_update1;
    if (d_cycle   > max_cycle)   max_cycle   = (long long)d_cycle;
    if (d_update2 > max_update2) max_update2 = (long long)d_update2;

    loops++;

    double now = now_ms();
    if ((now - last_report) >= (report_interval_s * 1000.0)) {
      double s = (now - last_report) / 1000.0;
      double avg_update1 = acc_update1 / (double)loops;
      double avg_cycle   = acc_cycle   / (double)loops;
      double avg_update2 = acc_update2 / (double)loops;
      double loops_per_s = loops / s;

      printf("[%.1fs] loops/s=%.1f, avg(ms): nvboard_update(read)=%.3f, single_cycle(eval)=%.3f, nvboard_update(write)=%.3f, max(ms) u1=%lld c=%lld u2=%lld\n",
             (now - window_start)/1000.0, loops_per_s, avg_update1, avg_cycle, avg_update2, max_update1, max_cycle, max_update2);

      // reset accumulators for next interval
      last_report = now;
      loops = 0;
      acc_update1 = acc_cycle = acc_update2 = 0.0;
      max_update1 = max_cycle = max_update2 = 0;
    }

    // small sleep to avoid 100% CPU if you want — but for best measurement leave it 0
    // usleep(1000);
  }

  return 0;
}