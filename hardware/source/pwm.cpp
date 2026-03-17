#include "pwm.h"

pwm_device::pwm_device(const PwmConfig& config)
: chip(config.chip), port(config.port)
{
	basePath = "/sys/class/pwm/pwmchip" + chip + "/pwm" + port;
	
	exportPwm();
    this_thread::sleep_for(chrono::milliseconds(100));
    setPeriod(config.period);
    setDutyCycle(0);
    enable(true);
	std::cout << "pwm init finished" << std::endl;
}

pwm_device::pwm_device(){
	
}

pwm_device::~pwm_device() {
    try {
		setDutyCycle(0);
		enable(false);
        unexportPwm();
		std::cout << "pwm deinit finished" << std::endl;
    } catch (...) {
		std::cout << "unexport pwm : exception caught!" << endl;
    }
}

void pwm_device::exportPwm() {
    std::ofstream ofs("/sys/class/pwm/pwmchip" + chip + "/export");
    if (!ofs) throw std::runtime_error("Failed to export PWM");
    ofs << port;
	std::cout << "pwm export finished" << std::endl;
}

void pwm_device::unexportPwm() {
    std::ofstream ofs("/sys/class/pwm/pwmchip" + chip + "/unexport");
    if (!ofs) throw std::runtime_error("Failed to unexport PWM");
    ofs << port;
	std::cout << "pwm unexport finished" << std::endl;
}

void pwm_device::writeAttr(const string& attr, const string& value) {
    std::ofstream ofs(basePath + "/" + attr);
    if (!ofs) throw std::runtime_error("Failed to write " + attr);
    ofs << value;
}

void pwm_device::setDutyCycle(int value) {
    writeAttr("duty_cycle", to_string(value));
    std::cout << "PWM " << port << " duty set to " << value << std::endl;
}

void pwm_device::setPeriod(int period) {
    writeAttr("period", to_string(period));
	std::cout << "pwm set period " << period << std::endl;
}

void pwm_device::enable(bool on) {
    writeAttr("enable", on ? "1" : "0");
	std::cout << "pwm enable finished" << std::endl;
}

void pwm_device::setConfig(PwmConfig& config){
	chip = config.chip;
	port = config.port;
	basePath = "/sys/class/pwm/pwmchip" + chip + "/pwm" + port;
	exportPwm();
    this_thread::sleep_for(chrono::milliseconds(100));
    setPeriod(config.period);
    setDutyCycle(0);
    enable(true);
}