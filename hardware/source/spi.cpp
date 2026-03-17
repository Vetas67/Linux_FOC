#include "spi.h"

spi_device::spi_device(const std::string& path) 
	: device_path(path) ,device_fd(-1) {
	init();
}

spi_device::~spi_device() {
	deinit();
}

int spi_device::init() {
	device_fd = open(device_path, O_RDWR);
	if (device_fd < 0) {
        perror("open");
        return -1;
    }
	ioctl(device_fd, SPI_IOC_WR_MODE, &mode);
    ioctl(device_fd, SPI_IOC_WR_BITS_PER_WORD, &bits);
    ioctl(device_fd, SPI_IOC_WR_MAX_SPEED_HZ, &speed);
	std::cout << "spi init finished" << std::endl;
}

void spi_device::deinit() {
	if(device_fd >= 0) {
		close(device_fd);
		device_fd = -1;
	}
	std::cout << "spi deinit finished" << std::endl;
}

vector<uint8_t> spi_device::write_read(vector<uint8_t> tx_data) {
	vector<uint8_t> rx_data(tx_data.size());
	struct spi_ioc_transfer tr = {
        .tx_buf = (unsigned long)tx_data.data(),
        .rx_buf = (unsigned long)rx_data.data(),
        .len = tx_data.size(),
        .speed_hz = speed,
        .bits_per_word = bits,
    };
	int ret = ioctl(device_fd, SPI_IOC_MESSAGE(1), &tr);
    if (ret < 1) {
        perror("can't send spi message");
    } 
	
	std::string str_tx(tx_data.begin(), tx_data.end());
	std::string str_rx(rx_data.begin(), rx_data.end());
	std::cout << "spi write " << str_tx << std::endl;
	std::cout << "spi read " << str_rx << std::endl;
	return rx_data;
}
