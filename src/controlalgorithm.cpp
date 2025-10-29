#include "controlalgorithm.h"
#include "car.h"
#include "sensor.h"
#include "motor.h"
#include <QDebug>

// 静态成员初始化
QMap<QString, std::function<ControlAlgorithm*()>> ControlAlgorithmFactory::s_algorithms;

// ============================================================================
// ControlAlgorithm 基类实现
// ============================================================================

ControlAlgorithm::ControlAlgorithm(QObject *parent)
    : QObject(parent)
    , m_statusInfo("Ready")
{
}

ControlAlgorithm::~ControlAlgorithm()
{
}

void ControlAlgorithm::initialize(Car* car)
{
    Q_UNUSED(car)
    m_statusInfo = "Initialized";
    emit statusInfoUpdated(m_statusInfo);
}

void ControlAlgorithm::reset()
{
    m_statusInfo = "Reset";
    emit statusInfoUpdated(m_statusInfo);
}

QJsonObject ControlAlgorithm::getParameters() const
{
    return QJsonObject();
}

void ControlAlgorithm::setParameters(const QJsonObject& params)
{
    Q_UNUSED(params)
    emit parametersChanged();
}

QString ControlAlgorithm::getStatusInfo() const
{
    return m_statusInfo;
}

float ControlAlgorithm::getSensorValue(const Car* car, const QString& sensorName) const
{
    if (!car) return 0.0f;
    
    const auto& sensors = car->getSensors();
    for (const Sensor* sensor : sensors) {
        if (sensor && sensor->getName() == sensorName) {
            return sensor->getValue();
        }
    }
    return 0.0f;
}

void ControlAlgorithm::setMotorSpeed(Car* car, float leftSpeed, float rightSpeed)
{
    if (!car) return;
    
    Motor* leftMotor = car->getLeftMotor();
    Motor* rightMotor = car->getRightMotor();
    
    if (leftMotor) leftMotor->setTargetSpeed(leftSpeed);
    if (rightMotor) rightMotor->setTargetSpeed(rightSpeed);
}

QPointF ControlAlgorithm::getCarPosition(const Car* car) const
{
    return car ? car->getPosition() : QPointF(0, 0);
}

float ControlAlgorithm::getCarRotation(const Car* car) const
{
    return car ? car->getRotation() : 0.0f;
}

// ============================================================================
// SimpleLineFollower 实现
// ============================================================================

SimpleLineFollower::SimpleLineFollower(QObject *parent)
    : ControlAlgorithm(parent)
    , m_baseSpeed(50.0f)
    , m_kp(1.0f)
    , m_kd(0.1f)
    , m_maxSpeed(100.0f)
    , m_minSpeed(0.0f)
    , m_lastError(0.0f)
    , m_integral(0.0f)
    , m_leftSensorIndex(0)
    , m_rightSensorIndex(1)
{
}

void SimpleLineFollower::control(Car* car, float dt)
{
    Q_UNUSED(dt)
    
    if (!car) return;
    
    // 获取左右传感器值
    const auto& sensors = car->getSensors();
    if (sensors.size() <= qMax(m_leftSensorIndex, m_rightSensorIndex)) {
        return;
    }
    
    float leftValue = sensors[m_leftSensorIndex]->getValue();
    float rightValue = sensors[m_rightSensorIndex]->getValue();
    
    // 计算误差（右传感器值 - 左传感器值）
    // 当小车在中心时，误差应该为0
    float error = rightValue - leftValue;
    
    // PD控制
    float derivative = error - m_lastError;
    float control = m_kp * error + m_kd * derivative;
    
    // 计算左右轮速度
    float leftSpeed = m_baseSpeed - control;
    float rightSpeed = m_baseSpeed + control;
    
    // 限制速度范围
    leftSpeed = qBound(m_minSpeed, leftSpeed, m_maxSpeed);
    rightSpeed = qBound(m_minSpeed, rightSpeed, m_maxSpeed);
    
    // 设置电机速度
    setMotorSpeed(car, leftSpeed, rightSpeed);
    
    // 更新状态
    m_lastError = error;
    
    // 更新状态信息
    m_statusInfo = QString("Error: %1, Control: %2, L: %3, R: %4")
                   .arg(error, 0, 'f', 3)
                   .arg(control, 0, 'f', 3)
                   .arg(leftSpeed, 0, 'f', 1)
                   .arg(rightSpeed, 0, 'f', 1);
    emit statusInfoUpdated(m_statusInfo);
}

void SimpleLineFollower::initialize(Car* car)
{
    ControlAlgorithm::initialize(car);
    m_lastError = 0.0f;
    m_integral = 0.0f;
}

void SimpleLineFollower::reset()
{
    ControlAlgorithm::reset();
    m_lastError = 0.0f;
    m_integral = 0.0f;
}

QJsonObject SimpleLineFollower::getParameters() const
{
    QJsonObject params;
    params["baseSpeed"] = m_baseSpeed;
    params["kp"] = m_kp;
    params["kd"] = m_kd;
    params["maxSpeed"] = m_maxSpeed;
    params["minSpeed"] = m_minSpeed;
    params["leftSensorIndex"] = m_leftSensorIndex;
    params["rightSensorIndex"] = m_rightSensorIndex;
    return params;
}

void SimpleLineFollower::setParameters(const QJsonObject& params)
{
    if (params.contains("baseSpeed"))
        m_baseSpeed = params["baseSpeed"].toDouble();
    if (params.contains("kp"))
        m_kp = params["kp"].toDouble();
    if (params.contains("kd"))
        m_kd = params["kd"].toDouble();
    if (params.contains("maxSpeed"))
        m_maxSpeed = params["maxSpeed"].toDouble();
    if (params.contains("minSpeed"))
        m_minSpeed = params["minSpeed"].toDouble();
    if (params.contains("leftSensorIndex"))
        m_leftSensorIndex = params["leftSensorIndex"].toInt();
    if (params.contains("rightSensorIndex"))
        m_rightSensorIndex = params["rightSensorIndex"].toInt();
    
    emit parametersChanged();
}

QString SimpleLineFollower::getStatusInfo() const
{
    return m_statusInfo;
}

// ============================================================================
// PIDLineFollower 实现
// ============================================================================

PIDLineFollower::PIDLineFollower(QObject *parent)
    : ControlAlgorithm(parent)
    , m_baseSpeed(50.0f)
    , m_kp(1.0f)
    , m_ki(0.01f)
    , m_kd(0.1f)
    , m_maxSpeed(100.0f)
    , m_minSpeed(0.0f)
    , m_integralLimit(50.0f)
    , m_lastError(0.0f)
    , m_integral(0.0f)
    , m_leftSensorIndex(0)
    , m_rightSensorIndex(1)
{
}

void PIDLineFollower::control(Car* car, float dt)
{
    if (!car || dt <= 0) return;
    
    // 获取左右传感器值
    const auto& sensors = car->getSensors();
    if (sensors.size() <= qMax(m_leftSensorIndex, m_rightSensorIndex)) {
        return;
    }
    
    float leftValue = sensors[m_leftSensorIndex]->getValue();
    float rightValue = sensors[m_rightSensorIndex]->getValue();
    
    // 计算误差
    float error = rightValue - leftValue;
    
    // PID控制
    m_integral += error * dt;
    m_integral = qBound(-m_integralLimit, m_integral, m_integralLimit);
    
    float derivative = (error - m_lastError) / dt;
    float control = m_kp * error + m_ki * m_integral + m_kd * derivative;
    
    // 计算左右轮速度
    float leftSpeed = m_baseSpeed - control;
    float rightSpeed = m_baseSpeed + control;
    
    // 限制速度范围
    leftSpeed = qBound(m_minSpeed, leftSpeed, m_maxSpeed);
    rightSpeed = qBound(m_minSpeed, rightSpeed, m_maxSpeed);
    
    // 设置电机速度
    setMotorSpeed(car, leftSpeed, rightSpeed);
    
    // 更新状态
    m_lastError = error;
    
    // 更新状态信息
    m_statusInfo = QString("E: %1, I: %2, D: %3, C: %4, L: %5, R: %6")
                   .arg(error, 0, 'f', 3)
                   .arg(m_integral, 0, 'f', 3)
                   .arg(derivative, 0, 'f', 3)
                   .arg(control, 0, 'f', 3)
                   .arg(leftSpeed, 0, 'f', 1)
                   .arg(rightSpeed, 0, 'f', 1);
    emit statusInfoUpdated(m_statusInfo);
}

void PIDLineFollower::initialize(Car* car)
{
    ControlAlgorithm::initialize(car);
    m_lastError = 0.0f;
    m_integral = 0.0f;
}

void PIDLineFollower::reset()
{
    ControlAlgorithm::reset();
    m_lastError = 0.0f;
    m_integral = 0.0f;
}

QJsonObject PIDLineFollower::getParameters() const
{
    QJsonObject params;
    params["baseSpeed"] = m_baseSpeed;
    params["kp"] = m_kp;
    params["ki"] = m_ki;
    params["kd"] = m_kd;
    params["maxSpeed"] = m_maxSpeed;
    params["minSpeed"] = m_minSpeed;
    params["integralLimit"] = m_integralLimit;
    params["leftSensorIndex"] = m_leftSensorIndex;
    params["rightSensorIndex"] = m_rightSensorIndex;
    return params;
}

void PIDLineFollower::setParameters(const QJsonObject& params)
{
    if (params.contains("baseSpeed"))
        m_baseSpeed = params["baseSpeed"].toDouble();
    if (params.contains("kp"))
        m_kp = params["kp"].toDouble();
    if (params.contains("ki"))
        m_ki = params["ki"].toDouble();
    if (params.contains("kd"))
        m_kd = params["kd"].toDouble();
    if (params.contains("maxSpeed"))
        m_maxSpeed = params["maxSpeed"].toDouble();
    if (params.contains("minSpeed"))
        m_minSpeed = params["minSpeed"].toDouble();
    if (params.contains("integralLimit"))
        m_integralLimit = params["integralLimit"].toDouble();
    if (params.contains("leftSensorIndex"))
        m_leftSensorIndex = params["leftSensorIndex"].toInt();
    if (params.contains("rightSensorIndex"))
        m_rightSensorIndex = params["rightSensorIndex"].toInt();
    
    emit parametersChanged();
}

QString PIDLineFollower::getStatusInfo() const
{
    return m_statusInfo;
}

// ============================================================================
// ControlAlgorithmFactory 实现
// ============================================================================

ControlAlgorithm* ControlAlgorithmFactory::createAlgorithm(const QString& algorithmName)
{
    // 初始化内置算法
    if (s_algorithms.isEmpty()) {
        s_algorithms["Simple Line Follower"] = []() { return new SimpleLineFollower(); };
        s_algorithms["PID Line Follower"] = []() { return new PIDLineFollower(); };
    }
    
    auto it = s_algorithms.find(algorithmName);
    if (it != s_algorithms.end()) {
        return it.value()();
    }
    
    return nullptr;
}

QStringList ControlAlgorithmFactory::getAvailableAlgorithms()
{
    // 初始化内置算法
    if (s_algorithms.isEmpty()) {
        s_algorithms["Simple Line Follower"] = []() { return new SimpleLineFollower(); };
        s_algorithms["PID Line Follower"] = []() { return new PIDLineFollower(); };
    }
    
    return s_algorithms.keys();
}

void ControlAlgorithmFactory::registerAlgorithm(const QString& name, 
                                               std::function<ControlAlgorithm*()> creator)
{
    s_algorithms[name] = creator;
}
