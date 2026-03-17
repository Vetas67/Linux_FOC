#pragma once

#include <fstream>
#include <thread>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string>

typedef struct PwmConfig{
	std::string chip;
    std::string port;
    int period; 
}PwmConfig;

class pwm_device {
public:
	explicit pwm_device(const PwmConfig& config);
	explicit pwm_device(); 		
	~pwm_device ();	
			
	void setDutyCycle(int value);
	void setPeriod(int period);
	void enable(bool on);
	void setConfig(PwmConfig& config);
	
private:
	void exportPwm();		
	void unexportPwm();
	void writeAttr(const std::string& attr, const std::string& value);
	
	std::string chip;
	std::string port;
	std::string basePath;
};
