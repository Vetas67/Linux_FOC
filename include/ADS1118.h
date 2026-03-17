#include "spi.h"
#include "config.h"

class ads1118 {
public:
	ads1118();
	~ads1118();
	void init();
	void deinit();
	float read_voltage(int road);
private:
	spi_device* spiDev;
}