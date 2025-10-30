#include "controlalgorithm.h"
#include "car.h"
#include "sensor.h"
#include <QtMath>

ControlAlgorithm::ControlAlgorithm(QObject *parent)
    : QObject(parent)
    , m_car(nullptr)
    , m_isRunning(false)
    , m_controlTimer(new QTimer(this))
    , m_pidParams(8.0f, 0.05f, 2.0f, 50.0f, 100.0f) // 优化的PID参数：kp=8.0, ki=0.05, kd=2.0
    , m_baseSpeed(40.0f)  // 默认基础速度
    , m_lastError(0.0f)
    , m_integral(0.0f)
{
    // 设置默认控制算法为高级循线算法（使用8路传感器）
    m_controlCallback = [this](const QVector<SensorData>& sensors, const PIDParams& params) {
        return this->lineFollowAdvanced(sensors, params);
    };
    
    // 连接定时器（现在主要用于兼容性，实际控制在主循环中进行）
    connect(m_controlTimer, &QTimer::timeout, this, &ControlAlgorithm::onControlTimer);
    m_controlTimer->setInterval(50); // 20Hz控制频率
}

void ControlAlgorithm::setCar(Car* car)
{
    m_car = car;
}

void ControlAlgorithm::setPIDParams(const PIDParams& params)
{
    m_pidParams = params;
    
    // 重置PID状态变量
    m_lastError = 0.0f;
    m_integral = 0.0f;
    
    emit pidParamsChanged(params);
}

void ControlAlgorithm::setBaseSpeed(float speed)
{
    m_baseSpeed = qBound(0.0f, speed, 500.0f);  // 扩大到0-500，极限模式！
    emit baseSpeedChanged(m_baseSpeed);
    qDebug() << QString("基础速度已设置为: %.1f").arg(m_baseSpeed);
}

void ControlAlgorithm::setControlCallback(ControlCallback callback)
{
    m_controlCallback = callback;
}

void ControlAlgorithm::startControl()
{
    if (!m_car || m_isRunning) return;
    
    m_isRunning = true;
    m_lastError = 0.0f;
    m_integral = 0.0f;
    
    m_controlTimer->start();
    emit controlStarted();
}

void ControlAlgorithm::stopControl()
{
    if (!m_isRunning) return;
    
    m_isRunning = false;
    m_controlTimer->stop();
    
    // 停止电机
    if (m_car) {
        m_car->stop();
    }
    
    emit controlStopped();
}

void ControlAlgorithm::onControlTimer()
{
    if (!m_car || !m_isRunning) return;
    
    // 更新传感器数据
    updateSensorData();
    
    // 执行控制算法
    if (m_controlCallback) {
        MotorControl control = m_controlCallback(m_currentSensorData, m_pidParams);
        m_currentMotorControl = control;
        
        // 应用电机控制
        applyMotorControl(control);
        
        emit motorControlUpdated(control);
    }
    
    emit sensorDataUpdated(m_currentSensorData);
}

void ControlAlgorithm::updateSensorData()
{
    m_currentSensorData.clear();
    
    if (!m_car) return;
    
    const auto& sensors = m_car->getSensors();
    for (int i = 0; i < sensors.size(); ++i) {
        Sensor* sensor = sensors[i];
        if (!sensor) continue;
        
        SensorData data;
        data.sensorId = i;
        data.value = sensor->getValue();
        data.active = sensor->isActive();
        data.position = sensor->getLocalPosition();
        data.angle = sensor->getAngle();
        
        m_currentSensorData.append(data);
    }
}

void ControlAlgorithm::applyMotorControl(const MotorControl& control)
{
    if (!m_car) return;
    
    m_car->setMotorSpeeds(control.leftSpeed, control.rightSpeed);
}

float ControlAlgorithm::calculatePID(float error, float dt)
{
    // 比例项
    float proportional = m_pidParams.kp * error;
    
    // 积分项
    m_integral += error * dt;
    m_integral = qBound(-m_pidParams.maxIntegral, m_integral, m_pidParams.maxIntegral);
    float integral = m_pidParams.ki * m_integral;
    
    // 微分项
    float derivative = m_pidParams.kd * (error - m_lastError) / dt;
    m_lastError = error;
    
    // 总输出
    float output = proportional + integral + derivative;
    return qBound(-m_pidParams.maxOutput, output, m_pidParams.maxOutput);
}

// 基础循线算法
MotorControl ControlAlgorithm::lineFollowBasic(const QVector<SensorData>& sensors, const PIDParams& params)
{
    if (sensors.size() < 2) {
        return MotorControl(0.0f, 0.0f);
    }
    
    // 使用前两个传感器（左右循线传感器）
    float leftSensor = sensors.size() > 0 ? sensors[0].value : 0.0f;
    float rightSensor = sensors.size() > 1 ? sensors[1].value : 0.0f;
    
    // 计算偏差（右传感器值 - 左传感器值）
    float error = rightSensor - leftSensor;
    
    // 基础速度 - 使用成员变量
    float baseSpeed = m_baseSpeed;
    
    // 简单比例控制
    float correction = params.kp * error;
    
    // 计算电机速度
    float leftSpeed = baseSpeed - correction;
    float rightSpeed = baseSpeed + correction;
    
    // 智能限速：保持差速比例
    float maxSpeed = qMax(qAbs(leftSpeed), qAbs(rightSpeed));
    if (maxSpeed > 100.0f) {
        float scale = 100.0f / maxSpeed;
        leftSpeed *= scale;
        rightSpeed *= scale;
    }
    
    // 确保非负
    leftSpeed = qMax(0.0f, leftSpeed);
    rightSpeed = qMax(0.0f, rightSpeed);
    
    return MotorControl(leftSpeed, rightSpeed);
}

// 高级循线算法（使用8路传感器）
MotorControl ControlAlgorithm::lineFollowAdvanced(const QVector<SensorData>& sensors, const PIDParams& params)
{
    if (sensors.size() < 8) {
        return lineFollowBasic(sensors, params);
    }
    
    // 计算加权位置（线的位置）
    float weightedSum = 0.0f;
    float totalWeight = 0.0f;
    
    // 8路传感器，从左到右编号0-7
    // 传感器位置权重：[-3.5, -2.5, -1.5, -0.5, 0.5, 1.5, 2.5, 3.5]
    for (int i = 0; i < 8; ++i) {
        float weight = sensors[i].value;
        float position = i - 3.5f; // 中心位置为0，范围[-3.5, 3.5]
        
        weightedSum += weight * position;
        totalWeight += weight;
    }
    
    // 计算偏差
    float error = 0.0f;
    if (totalWeight > 0.05f) {  // 降低阈值，提高灵敏度
        error = weightedSum / totalWeight;
    } else {
        // 没有检测到线，保持上次的误差或停止
        error = m_lastError * 0.5f; // 衰减上次误差
    }
    
    // 基础速度 - 使用成员变量
    float baseSpeed = m_baseSpeed;
    
    // 动态调整速度：转弯时减速（基于基础速度的百分比）
    float errorMagnitude = qAbs(error);
    if (errorMagnitude > 2.0f) {
        baseSpeed = m_baseSpeed * 0.625f; // 大转弯时减速到62.5%
    } else if (errorMagnitude > 1.0f) {
        baseSpeed = m_baseSpeed * 0.875f; // 小转弯时减速到87.5%
    }
    
    // PID控制 - 使用传入的dt或固定值
    float dt = 0.016f; // 60Hz，与主循环同步
    
    // 比例项
    float proportional = params.kp * error;
    
    // 积分项
    m_integral += error * dt;
    m_integral = qBound(-params.maxIntegral, m_integral, params.maxIntegral);
    float integralTerm = params.ki * m_integral;
    
    // 微分项
    float derivative = params.kd * (error - m_lastError) / dt;
    m_lastError = error;
    
    // 总修正量
    float correction = proportional + integralTerm + derivative;
    correction = qBound(-params.maxOutput, correction, params.maxOutput);
    
    // 计算电机速度
    float leftSpeed = baseSpeed - correction;
    float rightSpeed = baseSpeed + correction;
    
    // 智能限速：保持差速比例，同时限制最大值为100
    // 这样高速时（baseSpeed>100）也能正常差速转向
    float maxSpeed = qMax(qAbs(leftSpeed), qAbs(rightSpeed));
    if (maxSpeed > 100.0f) {
        // 按比例缩放，保持差速
        float scale = 100.0f / maxSpeed;
        leftSpeed *= scale;
        rightSpeed *= scale;
    }
    
    // 确保非负
    leftSpeed = qMax(0.0f, leftSpeed);
    rightSpeed = qMax(0.0f, rightSpeed);
    
    // 偶尔输出调试信息（每秒约3次）
    static int debugCounter = 0;
    if (++debugCounter % 20 == 0) {
        qDebug() << QString("循线: 偏差=%.2f, 权重=%.2f, 左速=%.1f, 右速=%.1f, 修正=%.1f")
                    .arg(error).arg(totalWeight).arg(leftSpeed).arg(rightSpeed).arg(correction);
    }
    
    return MotorControl(leftSpeed, rightSpeed);
}

// 避障算法
MotorControl ControlAlgorithm::obstacleAvoid(const QVector<SensorData>& sensors, const PIDParams& params)
{
    if (sensors.size() < 4) {
        return MotorControl(0.0f, 0.0f);
    }
    
    // 假设第3个传感器是前方距离传感器
    float frontDistance = sensors[3].value;
    
    // 障碍物检测阈值
    float obstacleThreshold = 0.3f;
    
    if (frontDistance > obstacleThreshold) {
        // 前方有障碍物，转向避让
        return MotorControl(-30.0f, 30.0f);
    } else {
        // 前方无障碍物，使用循线算法
        return lineFollowBasic(sensors, params);
    }
}
