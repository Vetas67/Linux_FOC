#include "foc.h"

// Clarke变换
AlphaBetaVoltage Motor_foc::clarkeTransform(const ThreePhaseCurrent& current) {
    AlphaBetaVoltage result;
	
    // Clarke变换公式 (等幅值变换)
    // Iα = Ia
    // Iβ = (Ia + 2Ib) / √3
    result.alpha = current.a;
    result.beta = (current.a + 2.0f * current.b) * (1.0f / SQRT3);
    
    return result;
}

// Park变换
DQCurrent Motor_foc::parkTransform(const AlphaBetaVoltage& alpha_beta, float angle) {
    DQCurrent result;
    
    float sin_theta = sinf(angle);
    float cos_theta = cosf(angle);
	
    // Park变换公式
    // Id = Iα * cosθ + Iβ * sinθ
    // Iq = -Iα * sinθ + Iβ * cosθ
    result.d = alpha_beta.alpha * cos_theta + alpha_beta.beta * sin_theta;
    result.q = -alpha_beta.alpha * sin_theta + alpha_beta.beta * cos_theta;
    
    return result;
}

// 帕克逆变换
AlphaBetaVoltage Motor_foc::inverseParkTransform(const DQCurrent& dq, float angle) {
    AlphaBetaVoltage result;
    
    float sin_theta = sinf(angle);
    float cos_theta = cosf(angle);
    
    // 逆Park变换公式
    // Vα = Vd * cosθ - Vq * sinθ
    // Vβ = Vd * sinθ + Vq * cosθ
    result.alpha = dq.d * cos_theta - dq.q * sin_theta;
    result.beta = dq.d * sin_theta + dq.q * cos_theta;
    
    return result;
}

// 将alpha和beta轴电压转换为三相电要施加的电压,如果你的设备是一个基于三相电桥逆变器来生成三相电的电机，那么你最好搭配SVPWM来使用，而不是直接把算出三相电压施加到电机上
ThreePhaseDuty Motor_foc::svpwm(const AlphaBetaVoltage& alpha_beta) {
    ThreePhaseDuty duty;
    
    // 计算三相电压,Clarke逆变换
    float u_phase = alpha_beta.alpha;
    float v_phase = -0.5f * alpha_beta.alpha + (SQRT3 / 2.0f) * alpha_beta.beta;
    float w_phase = -0.5f * alpha_beta.alpha - (SQRT3 / 2.0f) * alpha_beta.beta;
    
    // 计算中点电压 (共模分量)
    float midpoint = (std::min({u_phase, v_phase, w_phase}) + 
                      std::max({u_phase, v_phase, w_phase})) / 2.0f;
    
    // 减去中点电压，得到占空比
    duty.u = (u_phase - midpoint) / bus_voltage + 0.5f;
    duty.v = (v_phase - midpoint) / bus_voltage + 0.5f;
    duty.w = (w_phase - midpoint) / bus_voltage + 0.5f;
    
    // 占空比限幅
    duty.u = std::clamp(duty.u, 0.0f, 1.0f);
    duty.v = std::clamp(duty.v, 0.0f, 1.0f);
    duty.w = std::clamp(duty.w, 0.0f, 1.0f);
    
    return duty;
}

// d轴和q轴电压解耦合
DQCurrent Motor_foc::feedforwardDecoupling(float id, float iq) {
    DQCurrent decoupling;
    
    // 反电动势解耦项
    float bemf_d = -electrical_speed * phase_inductance * iq;
    float bemf_q = electrical_speed * (phase_inductance * id + permanent_magflux);
    
    decoupling.d = bemf_d;
    decoupling.q = bemf_q;
    
    return decoupling;
}

// 电流环
ThreePhaseDuty Motor_foc::currentControl(const ThreePhaseCurrent& current, 
                               float angle,
                               float id_ref, 
                               float iq_ref) {
    // 1. 坐标变换: 三相 -> αβ -> dq
    AlphaBetaVoltage alpha_beta = clarkeTransform(current);
    DQCurrent dq = parkTransform(alpha_beta, angle);
    
    // 2. 电流误差计算
    float id_error = id_ref - dq.d;
    float iq_error = iq_ref - dq.q;
    
    // 3. PI控制
    float vd_pi = pi_d.calculate(id_error);
    float vq_pi = pi_q.calculate(iq_error);
    
    // 4. 前馈解耦
    DQCurrent decoupling = feedforwardDecoupling(dq.d, dq.q);
    
    // 5. 合成电压指令
    DQCurrent vdq_ref;
    vdq_ref.d = vd_pi + decoupling.d;
    vdq_ref.q = vq_pi + decoupling.q;
    
    // 6. 逆Park变换
    AlphaBetaVoltage v_alpha_beta = inverseParkTransform(vdq_ref, angle);
    
    // 7. SVPWM调制
    return svpwm(v_alpha_beta);
}

// 速度环
ThreePhaseDuty Motor_foc::speedControl(const ThreePhaseCurrent& current,
                             float angle,
                             float speed_ref,
                             float speed_feedback) {
    // 速度误差
    float speed_error = speed_ref - speed_feedback;
    
    // 速度PI控制器输出q轴电流指令
    float iq_ref = pi_speed.calculate(speed_error);
    
    // d轴电流指令通常为0 (对于表贴式永磁同步电机)
    float id_ref = 0.0f;
    
    // 调用电流环
    return currentControl(current, angle, id_ref, iq_ref);
}

// 更新转子角度
void Motor_foc::updatePosition(float new_electrical_angle, float new_mechanical_angle) {
    // 计算速度 (简单差分)
    static float last_angle = electrical_angle;
    static float last_time = 0.0f;
    
    float delta_angle = new_electrical_angle - last_angle;
    // 处理角度环绕
    if (delta_angle > PI) delta_angle -= TWO_PI;
    if (delta_angle < -PI) delta_angle += TWO_PI;
    
    electrical_speed = delta_angle / dt;
    electrical_angle = new_electrical_angle;
    
    // 计算出机械角度和速度，用于作为反馈量
    mechanical_angle = new_mechanical_angle;
    mechanical_speed = electrical_speed / pole_pairs;
    
    last_angle = electrical_angle;
}


// 将三相电压通过PWM波输出(硬件代码)
void Motor_foc::setPwmDuty(float duty_u, float duty_v, float duty_w) {
	// 应用死区补偿
    duty_u += dead_time_compensation * (duty_u > 0.5f ? 1.0f : -1.0f);
    duty_v += dead_time_compensation * (duty_v > 0.5f ? 1.0f : -1.0f);
    duty_w += dead_time_compensation * (duty_w > 0.5f ? 1.0f : -1.0f);
    
    // 重新限幅
    duty_u = std::clamp(duty_u, 0.0f, 1.0f);
    duty_v = std::clamp(duty_v, 0.0f, 1.0f);
    duty_w = std::clamp(duty_w, 0.0f, 1.0f);
	
	// 输出pwm
	pwm1_generator->setDutyCycle((int)duty_u * pwm_max);
	pwm2_generator->setDutyCycle((int)duty_v * pwm_max);
	pwm3_generator->setDutyCycle((int)duty_w * pwm_max);
}

// 读取三相电流(硬件代码)
ThreePhaseCurrent Motor_foc::getThreePhaseCurrent() {
	ThreePhaseCurrent three_current;
	// 读取其中两相，另一相可以直接算出来
	three_current.a = current_reader->read_voltage(ROAD_01) / ina240_R;
	three_current.b = current_reader->read_voltage(ROAD_23) / ina240_R;
	three_current.c = -(three_current.a + three_current.b);
	return three_current;
}

// 读取电角度(硬件代码)
float Motor_foc::getElectricalAngle() {
	float angle_deg = magnetic_angle_reader->read_angle();
	return angle_deg * PI / 180.0f;  // 转换为弧度
}

// 使用示例
//int main() {
//    // 1. 创建FOC控制器
//    // 电机参数: 4对极, 相电阻0.5欧, 相电感0.001H, 24V母线, 1.5V/krpm反电动势常数, 控制周期0.0001s (10kHz)
//    FOCController foc(4.0f, 0.5f, 0.001f, 24.0f, 1.5, 0.0001f);
//    
//    // 2. 模拟控制循环
//    for (int i = 0; i < 10000; i++) {
//        // 从ADC读取到三相电流
//        //ThreePhaseCurrent current = getThreePhaseCurrent();
//        
//        // 假设从编码器读取到转子角度
//        float electrical_angle = getElectricalAngle();
//        float mechanical_angle = electrical_angle / 4.0f;  // 4极对
//        
//        // 更新位置
//        foc.updatePosition(electrical_angle, mechanical_angle);
//        
//        // 执行速度控制 (目标速度100 rad/s)
//        ThreePhaseDuty duty = foc.speedControl(current, electrical_angle, 
//                                                100.0f, foc.getMechanicalSpeed());
//        
//        // 将占空比设置到PWM寄存器
//        // setPwmDuty(duty.u, duty.v, duty.w);
//        
//        // 模拟延时等待下一个控制周期
//        // delayMicroseconds(100);
//    }
//    
//    return 0;
//}