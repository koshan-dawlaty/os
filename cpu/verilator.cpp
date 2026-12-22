#include "Vtest123.h"
#include "verilated.h"

double sc_time_stamp()
{
	return 0;
}

int main(int argc, char **argv)
{

	VerilatedContext *context = new VerilatedContext();
	context->commandArgs(argc, argv);
	Vtest123 *top = new Vtest123(context);

	while (!context->gotFinish())
	{
		top->clk = 0;
		top->eval();
		top->clk = 1;
		top->eval();
	}
	delete top;
	return 0;
}
