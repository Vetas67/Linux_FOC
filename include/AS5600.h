#include "iic.h"
#include "config.h"

class as5600 {
public:
	as5600();
	~as5600();
	void init();
	void deinit();
	float read_angle();
private:
	iic_device* iicDev;
};