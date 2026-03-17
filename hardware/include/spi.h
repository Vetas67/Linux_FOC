#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <stdint.h>
#include <sys/ioctl.h>
#include <linux/spi/spidev.h>
#include <vector>

class spi_device {
public:
	spi_device(const std::string& path);
	~spi_device();
	int init();
	void deinit();
	std::vector<uint8_t> write_read(vector<uint8_t> tx_data);
private:
	std::string device_path;
	int device_fd;
	uint8_t mode = SPI_MODE_0;
    uint8_t bits = 8;
    uint32_t speed = 500000;
};