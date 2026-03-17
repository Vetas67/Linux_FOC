#include "string"

/* 常量定义 */
constexpr float PI = 3.14159265359f;                         // pi常量
constexpr float SQRT3 = 1.73205080757f;                      // 根号3常量 
constexpr float TWO_PI = 6.28318530718f;                     // 2pi常量

/* as5600 config */
uint8_t ads5600_addr = 0x36;                                 // as5600地址
uint8_t as5600_angleRegs[2] = {0x0C, 0x0D};                  // as5600角度寄存器
const std::string i2c3_path = "/dev/i2c-3";                  // as5600所占用的i2c设备

/* ads1118 config */
const std::string spi1_1_path = "/dev/spidev1.1";            // ads1118所占用的spi设备

#define ADS1118_CONFIG_SS_START_OFF 	0B0000000000000000
#define ADS1118_ROAD_01 				0B0000000000000000
#define ADS1118_ROAD_23					0B0011000000000000
#define ADS1118_CONFIG_PGA_6_144V  		0B0000000000000000
#define ADS1118_CONFIG_MODE_CONTINUS  	0B0000000000000000
#define ADS1118_CONFIG_DR_128SPS   		0B0000000010000000
#define ADS1118_CONFIG_TS_ADC_MODE 		0B0000000000000000
#define ADS1118_CONFIG_PULL_UP_ON  		0B0000000000001000
#define ADS1118_CONFIG_NOP_VALID   		0B1000000000000010
#define ADS1118_CONFIG_RESV         	0B0000000000000000

#define ROAD_01 0                                            // 0和1通道差分检测
#define ROAD_23 1      	                                     // 2和3通道差分检测

#define ADS1118_6_114_LSB 187.5                              // 以6.114V范围读取的时候，电压分辨率为6.114/32768 = 187.5mv

const float ina240_R = 0.01;                                 // ina240连接的电阻

/* pwm config */
int pwm_max = 10000;                                         // pwm值的周期

const PwmConfig pwm1_config = {                              // pwm1的配置
	.chip = "0",
	.port = "1",
	.period = pwm_max
};
const PwmConfig pwm2_config = {                              // pwm2的配置
	.chip = "0",
	.port = "2",
	.period = pwm_max
};
const PwmConfig pwm3_config = {                              // pwm3的配置
	.chip = "0",
	.port = "3",
	.period = pwm_max
};