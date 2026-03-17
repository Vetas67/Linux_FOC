#include "AS5600.h"

as5600::as5600() {
	init();
}

as5600::~as5600() {
	deinit();
}

void as5600::init() {
	iicDev = new iic_device(i2c3_path, ads5600_addr);
}

void as5600::deinit() {
	delete iicDev;
}

float as5600::read_angle() {
	uint8_t h_d = iicDev->read_register(as5600_angleRegs[0]);
	uint8_t l_d = iicDev->read_register(as5600_angleRegs[1]);
	uint16_t angle = ((h_d << 8) | l_d) & 0x0FFF;
	return (float)angle * 2.0f * PI / 4096.0f;
}