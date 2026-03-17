#include "gpio.h"

gpio_device::gpio_device(int gpio, const std::string dir) : port(gpio), direction(dir){
	init();
}
	
gpio_device::~gpio_device() {
	deinit();
}

void gpio_device::init() {
	char export_path[64];
    int len;
    int export_fd = open(GPIO_PATH "/export", O_WRONLY);
    if (export_fd < 0) {
        perror("export");
        return;
    }
    len = snprintf(export_path, sizeof(export_path), "%d", port);
    write(export_fd, export_path, len);
    close(export_fd);
	
	char direction_path[64];
    snprintf(direction_path, sizeof(direction_path), GPIO_PATH "/gpio%d/direction", port);
    int direction_fd = open(direction_path, O_WRONLY);
    if (direction_fd < 0) {
        perror("direction");
        return;
    }
    write(direction_fd, direction.c_str(), strlen(direction.c_str()));
    close(direction_fd);
	
	char device_path[64];
	snprintf(device_path, sizeof(device_path), GPIO_PATH "/gpio%d/value", port);
	device_fd = open(device_path, O_WRONLY);
	if (device_fd < 0) {
		perror("open value");
		return;
	}
	std::cout << "gpio init finished" << std::endl;
}

void gpio_device::deinit() {
	close(device_fd);
	
	char export_path[64];
    int len;
    int export_fd = open(GPIO_PATH "/unexport", O_WRONLY);
    if (export_fd < 0) {
        perror("export");
        return;
    }
    len = snprintf(export_path, sizeof(export_path), "%d", port);
    write(export_fd, export_path, len);
    close(export_fd);
	std::cout << "gpio deinit finished" << std::endl;
}

void gpio_device::write_value(int value) {
    if (value)
        write(device_fd, "1", 1);
    else
        write(device_fd, "0", 1);
	// 文件指针复位，因为read可能会读取到旧数据
    lseek(device_fd, 0, SEEK_SET);
	std::cout << "gpio " << port << " write " << value << std::endl;
}

int gpio_device::read_value() {
    char value_str[3];
    read(device_fd, value_str, 3);
	int res = atoi(value_str);
	std::cout << "gpio read " << res << std::endl;
    return res;
}
