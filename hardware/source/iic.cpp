#include "iic.h"

iic_device::iic_device(const std::string& bus, uint8_t addr) 
	: device_fd(-1), iic_bus(bus), device_addr(addr){
	init();
}

iic_device::~iic_device() {
	deinit();
}

int iic_device::init() {
	if((device_fd = open(iic_bus.c_str(), O_RDWR)) < 0) {
		perror("Failed to open i2c bus");
		device_fd = -1;
        return -1;
	}
	if (ioctl(device_fd, I2C_SLAVE, device_addr) < 0) 
	{
        perror("Failed to acquire iic bus access");
		close(device_fd);
		device_fd = -1;
        return -1;
    }
	std::cout << "iic init finished" << std::endl;
	return 1;
}

void iic_device::deinit() {
	if(device_fd >= 0) {
		close(device_fd);
		device_fd = -1;
	}
	std::cout << "iic deinit finished" << std::endl;
}

// 读寄存器（先写寄存器地址，再读数据（使用I2C_RDWR））
uint8_t iic_device::read_register(uint8_t reg_addr) {
    if (device_fd < 0) {
        std::cerr << "Device not initialized" << std::endl;
    }
	
	uint8_t rx_data;
    struct i2c_rdwr_ioctl_data i2c_data;
    struct i2c_msg messages[2];
    
    // 写消息：发送寄存器地址
    messages[0].addr = device_addr;
    messages[0].flags = 0;  // 写
    messages[0].len = 1;
    messages[0].buf = &reg_addr;
    
    // 读消息：读取数据
    messages[1].addr = device_addr;
    messages[1].flags = I2C_M_RD;  // 读
    messages[1].len = 1;
    messages[1].buf = &rx_data;
    
    i2c_data.msgs = messages;
    i2c_data.nmsgs = 2;
    
    if (ioctl(device_fd, I2C_RDWR, &i2c_data) < 0) {
        perror("Failed to read register via ioctl");
    }
	
    std::cout << "iic read finished" << std::endl;
    return rx_data;
}

// 单纯写数据（如只发送命令）
bool iic_device::write_data(const std::vector<uint8_t>& data) {
    if (device_fd < 0) {
        std::cerr << "Device not initialized" << std::endl;
        return false;
    }
    ssize_t ret = write(device_fd, data.data(), data.size());
    if (ret != static_cast<ssize_t>(data.size())) {
        perror("Failed to write to the i2c bus");
        return false;
    }
	
	std::string str(data.begin(), data.end());
	std::cout << "iic write " << str << std::endl;
    return true;
}

// 写寄存器（先写寄存器地址，再写数据）
bool iic_device::write_register(uint8_t reg_addr, const std::vector<uint8_t>& data) {
    std::vector<uint8_t> _data;
    _data.push_back(reg_addr);
    _data.insert(_data.end(), data.begin(), data.end());
    
    return write_data(_data);
}
