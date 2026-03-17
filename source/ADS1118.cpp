#include "ADS1118.h"

ads1118::ads1118() {
	init();
}

ads1118::~ads1118() {
	deinit();
}

void ads1118::init() {
	spiDev = new spi_device(spi1_1_path);	
	uint16_t config = ADS1118_CONFIG_SS_START_OFF  |
					  ADS1118_ROAD_01              |
					  ADS1118_CONFIG_PGA_6_144V    |
					  ADS1118_CONFIG_MODE_CONTINUS |
					  ADS1118_CONFIG_DR_128SPS     |
					  ADS1118_CONFIG_TS_ADC_MODE   |
					  ADS1118_CONFIG_PULL_UP_ON    |
					  ADS1118_CONFIG_NOP_VALID     |
					  ADS1118_CONFIG_RESV; 
	uint8_t h_conf = (config >> 8) & 0xFF;
	uint8_t l_conf = config & 0xFF;
	vector<uint8_t> tx_data = {h_conf, l_conf};
	spiDev->write_read(tx_data);
}

void ads1118::deinit() {
	delete spiDev;
}

float ads1118::read_voltage(int road) {
	uint16_t config = ADS1118_CONFIG_SS_START_OFF  |
					  ADS1118_CONFIG_PGA_6_144V    |
					  ADS1118_CONFIG_MODE_CONTINUS |
					  ADS1118_CONFIG_DR_128SPS     |
					  ADS1118_CONFIG_TS_ADC_MODE   |
					  ADS1118_CONFIG_PULL_UP_ON    |
					  ADS1118_CONFIG_NOP_VALID     |
					  ADS1118_CONFIG_RESV; 
	switch(road) {
		case ROAD_01:
			config |= ADS1118_ROAD_01;
			break;
		case ROAD_23:
			config |= ADS1118_ROAD_23;
			break;
		default:
			config |= ADS1118_ROAD_01;
			break;
	}
	// 第一次发送当前配置，然后会返回用上一次配置转换的结果
	uint8_t h_conf = (config >> 8) & 0xFF;
	uint8_t l_conf = config & 0xFF;
	vector<uint8_t> tx_data1 = {h_conf, l_conf};
	vector<uint8_t> rx_data1  = spiDev->write_read(tx_data1);
	
	// 需要第二次传输才能读到当前配置的结果
    usleep(10000);  // 等待ADC转换
    vector<uint8_t> tx_data2 = {0x00, 0x00};  // 发送NOP
    vector<uint8_t> rx_data2 = spiDev->write_read(tx_data2);
	
	uint16_t raw_data = ((uint16_t)rx_data2[0] << 8) | (uint16_t)rx_data2[1];
	float voltage = (raw_data >> 4) * ADS1118_6_114_LSB / 1000.0f;
	return voltage;
}

