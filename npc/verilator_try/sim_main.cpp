#include<stdio.h>
#include<stdlib.h>
#include<assert.h>
#include "Vtop.h"
#include "verilated.h"
//#include "verilated_vcd_c.h"
#include "verilated_fst_c.h"


int main()
{
  Verilated::traceEverOn(true);
	Vtop* top = new Vtop;

	//VerilatedVcdC* tfp = new VerilatedVcdC;
	VerilatedFstC* tfp = new VerilatedFstC;

	top->trace(tfp, 99);
	tfp->open("wave.fst");

  for(int i = 0; i < 100; ++i) {
	  int a = rand() & 1;
	  int b = rand() & 1;
	  top->a = a;
	  top->b = b;
	  top->eval();

		tfp->dump(i);
	  printf("a = %d, b = %d, f = %d\n", a, b, top->f);
	  assert(top->f == (a^b));
  }
	tfp->close();
	delete top;
	return 0;
}
