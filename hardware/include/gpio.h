#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <string>
#include <vector>
#include <iostream>

#define GPIO_PATH "/sys/class/gpio"

class gpio_device{
public:
	gpio_device(int gpio, const std::string dir) : port(gpio), direction(dir) {};
	~gpio_device();
	void init();
	void deinit();
	void write_value(int value);
	int read_value();
private:
	int device_fd;
	int port;
	std::string direction;
};