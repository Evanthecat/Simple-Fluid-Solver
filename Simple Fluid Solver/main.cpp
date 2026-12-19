#include "application.h"

int main(void)
{
	Application application{};
	application.init();
	application.runUpdateLoop();
	application.destroyApplication();
}