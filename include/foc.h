#pragma once

#include "config.h"

// 3相电流数据
struct ThreePhaseCurrent {
    float a;  // A相电流
    float b;  // B相电流  
    float c;  // C相电流
};

// 静止坐标系下的电压 (αβ轴)
struct AlphaBetaVoltage {
    float alpha;
    float beta;
};

// 旋转坐标系下的电流 (dq轴)
struct DQCurrent {
    float d;  // 直轴电流 (励磁分量)
    float q;  // 交轴电流 (转矩分量)
};

// 三相PWM占空比输出
struct ThreePhaseDuty {
    float u;  // U相占空比
    float v;  // V相占空比
    float w;  // W相占空比
};

class PIController {
public:
    PIController(float p, float i, float sample_time, float out_limit) 
        : kp(p), ki(i), dt(sample_time), limit(out_limit), integral(0.0f) {}
    // 计算PID输出，error是偏差值
    float calculate(float error) {
        // 比例项
        float p_out = kp * error;
        // 积分项
        integral += ki * error * dt;
        // 积分限幅 (防止积分饱和)
        integral = std::clamp(integral, -limit, limit);
        // 总输出
        float output = p_out + integral;
        // 输出限幅
        return std::clamp(output, -limit, limit);
    }
    // 重置
    void reset() {
        integral = 0.0f;
    }
private:
    float kp;           // 比例系数
    float ki;           // 积分系数
    float integral;     // 积分累加值
    float limit;        // 输出限幅
    float dt;           // 控制周期
};

class Motor_foc {
public:
	Motor_foc(float pp, float r, float l, float vbus, float revelecf, float sample_time)
        : pole_pairs(pp)
        , phase_resistance(r)
        , phase_inductance(l)
        , bus_voltage(vbus)
		, reverse_elecforce(revelecf)
        , dt(sample_time)
        , electrical_angle(0.0f)
        , mechanical_angle(0.0f)
        , electrical_speed(0.0f)
        , mechanical_speed(0.0f)
        , pi_d(20.0f, 100.0f, sample_time, vbus/2.0f)
        , pi_q(20.0f, 100.0f, sample_time, vbus/2.0f)
        , pi_speed(0.5f, 5.0f, sample_time, 10.0f) {
		permanent_magflux = reverse_elecforce / (1000 * SQRT3 * pole_pairs * (TWO_PI / 60.0f));
		pwm1_generator = new pwm_device(pwm1_config);
		pwm2_generator = new pwm_device(pwm2_config);
		pwm3_generator = new pwm_device(pwm3_config);
		magnetic_angle_reader = new as5600();
		current_reader = new ads1118();
		}
	~Motor_foc() {
		delete pwm1_generator;
		delete pwm2_generator;
		delete pwm3_generator;
		delete magnetic_angle_reader;
		delete current_reader;
	}
	// 电流环（内环）控制函数，用于给速度环外环进行调用
	ThreePhaseDuty currentControl(const ThreePhaseCurrent& current, float angle,float id_ref, float iq_ref);
	// 速度环（外环）控制函数，需要先测量出当前三相电流的数值，以及当前速度反馈量							   
	ThreePhaseDuty speedControl(const ThreePhaseCurrent& current,float angle,float speed_ref,float speed_feedback);	
	// 更新转子角度（电角度），这个角度要通过读取编码器的方式获得，有了这个角度才能计算机械角度，以及进行park变换
	void updatePosition(float new_electrical_angle, float new_mechanical_angle);
	// 将三相电压通过PWM波输出(硬件代码)
	void setPwmDuty(float duty_u, float duty_v, float duty_w);
	// 读取三相电流(硬件代码)
	ThreePhaseCurrent getThreePhaseCurrent();
	// 读取电角度(硬件代码)
	float getElectricalAngle();
	// 获取关键参数的函数，用于调试以及其它目的用，比如说返回我们计算出来的机械角度mechanical_angle，和机械速度mechanical_speed，用于做位置控制或者
	float getElectricalSpeed() const { return electrical_speed; }
	float getMechanicalSpeed() const { return mechanical_speed; }
	float getMechanicalAngle() const { return mechanical_angle; }
	// 设置死区补偿
	void setDeadTimeCompensation(float compensation) { dead_time_compensation = compensation; }
	// 重置控制器
	void reset() {
		pi_d.reset();
		pi_q.reset();
		pi_speed.reset();
		electrical_angle = 0.0f;
		electrical_speed = 0.0f;
	}
private:
    // 电机参数
    float pole_pairs;       				// 极对数
    float phase_resistance; 				// 相电阻 [Ohm]
    float phase_inductance; 				// 相电感 [H]
	float reverse_elecforce;				// 反电动势常数
	float permanent_magflux;				// 永磁体磁链
    // 控制参数
    float dt;               				// 控制周期 [s]
    float bus_voltage;      				// 母线电压 [V]
	float dead_time_compensation = 0.0f;    // 死区补偿值
    // PI控制器
    PIController pi_d;      				// d轴电流控制器
    PIController pi_q;      				// q轴电流控制器
    PIController pi_speed;  				// 速度控制器
    // 状态变量				
    float electrical_angle; 				// 电角度 [rad]
    float mechanical_angle; 				// 机械角度 [rad]
    float electrical_speed; 				// 电角速度 [rad/s]
    float mechanical_speed; 				// 机械角速度 [rad/s]
	// clarke变换
	AlphaBetaVoltage clarkeTransform(const ThreePhaseCurrent& current);
	// park变换
	DQCurrent parkTransform(const AlphaBetaVoltage& alpha_beta, float angle);
	// 逆park变换
	AlphaBetaVoltage inverseParkTransform(const DQCurrent& dq, float angle);
	// αβ轴电压转3相占空比，内部先进行逆Clarke变换：将αβ电压转换回三相电压，然后共模注入：减去中点电压，将电压范围移动到[0, Vbus]内，最后计算占空比
	ThreePhaseDuty svpwm(const AlphaBetaVoltage& alpha_beta);
	// 前馈解耦函数，由于d轴和q轴之间存在耦合，d轴电流变化会影响q轴电压，反过来也是，所以要进行解耦
	DQCurrent feedforwardDecoupling(float id, float iq);
	// pwm设备
	pwm_device* pwm1_generator;
	pwm_device* pwm2_generator;
	pwm_device* pwm3_generator;
	// AS5600设备
	as5600* magnetic_angle_reader;
	// ADS1118设备
	ads1118* current_reader;
};