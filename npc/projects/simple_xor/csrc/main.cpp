#include <nvboard.h>
#include <Vtop.h>

static Vtop dut;      //为什么用static

void nvboard_bind_all_pins(Vtop* top);

static void single_cycle() {       //实现仿真的一个完整时间周期
  dut.clk = 0; dut.eval();         //eval()类似于运行一个时间步
  dut.clk = 1; dut.eval();
}

static void reset(int n) {
  dut.rst = 1;
  while (n -- > 0) single_cycle(); //这种做法是为了保证RTL电路有足够的时间周期完成所有复位逻辑
  dut.rst = 0;
}

int main() {
  nvboard_bind_all_pins(&dut);     //调用引角绑定函数
  nvboard_init();                  //初始化NVBoard图形界面和内部状态

  reset(10);

  while(1) {
    nvboard_update();              //让NVBoaed刷新所有组件的状态
    single_cycle();                //执行一个完整的仿真时钟周期
    nvboard_update();
  }
}