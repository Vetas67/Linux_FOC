#pragma once

#include <iostream>
#include <vector>
#include <cstdint>
#include <string>
#include <memory>
#include <stdexcept>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>

class iic_device{
public:
	iic_device(const std::string& bus, uint8_t addr);
	~iic_device();
	int init();
	void deinit();
	uint8_t read_register(uint8_t reg_addr);
	bool write_register(uint8_t reg_addr, const std::vector<uint8_t>& data);
private:
	bool write_data(const std::vector<uint8_t>& data);
	std::string iic_bus;
	int device_addr;
	int device_fd;
};