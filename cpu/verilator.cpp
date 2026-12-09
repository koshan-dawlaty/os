#include "Vtest123.h"
#include "verilated.h"

double sc_time_stamp() {
	return 0;
}

int main(int argc, char** argv) {
      Vtest123* top = new Vtest123();
	  
	  while(1) {
		  top->eval();
		  top->test123__DOT__clk = 1;
		  top->eval();
		  top->test123__DOT__clk = 0;
	  }
      /* while (!context->gotFinish()) { top->eval(); } */
      delete top;
      return 0;
}
