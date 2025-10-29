#include "car.h"
#include <QtMath>

Car::Car(QObject *parent)
    : QObject(parent)
    , m_position(0, 0)
    , m_rotation(0)
    , m_speed(0)
    , m_width(20.0f)
    , m_height(10.0f)
    , m_wheelbase(15.0f)
    , m_leftMotor(this)
    , m_rightMotor(this)
{
    // 创建默认传感器
    // 前方循线传感器
    Sensor* frontSensor = new Sensor(Sensor::LINE_FOLLOWER, this);
    frontSensor->setLocalPosition(QPointF(m_width/2, 0));
    frontSensor->setAngle(0);
    m_sensors.push_back(frontSensor);
    
    // 左侧循线传感器
    Sensor* leftSensor = new Sensor(Sensor::LINE_FOLLOWER, this);
    leftSensor->setLocalPosition(QPointF(0, -m_height/2));
    leftSensor->setAngle(-M_PI/4);
    m_sensors.push_back(leftSensor);
    
    // 右侧循线传感器
    Sensor* rightSensor = new Sensor(Sensor::LINE_FOLLOWER, this);
    rightSensor->setLocalPosition(QPointF(0, m_height/2));
    rightSensor->setAngle(M_PI/4);
    m_sensors.push_back(rightSensor);
    
    // 前方距离传感器
    Sensor* distanceSensor = new Sensor(Sensor::DISTANCE, this);
    distanceSensor->setLocalPosition(QPointF(m_width/2, 0));
    distanceSensor->setAngle(0);
    distanceSensor->setRange(50.0f);
    m_sensors.push_back(distanceSensor);
    
    // 陀螺仪传感器
    Sensor* gyroSensor = new Sensor(Sensor::GYROSCOPE, this);
    gyroSensor->setLocalPosition(QPointF(0, 0));
    gyroSensor->setAngle(0);
    m_sensors.push_back(gyroSensor);
}

void Car::setPosition(const QPointF& position)
{
    if (m_position != position) {
        m_position = position;
        emit positionChanged(m_position);
    }
}

void Car::setRotation(float rotation)
{
    // 标准化角度到 [-π, π]
    while (rotation > M_PI) {
        rotation -= 2 * M_PI;
    }
    while (rotation < -M_PI) {
        rotation += 2 * M_PI;
    }
    
    if (qAbs(m_rotation - rotation) > 0.001f) {
        m_rotation = rotation;
        emit rotationChanged(m_rotation);
    }
}

void Car::setSpeed(float speed)
{
    if (qAbs(m_speed - speed) > 0.001f) {
        m_speed = speed;
        emit speedChanged(m_speed);
    }
}

void Car::update(float deltaTime)
{
    // 更新电机
    m_leftMotor.update(deltaTime);
    m_rightMotor.update(deltaTime);
    
    // 更新物理状态
    updatePhysics(deltaTime);
}

void Car::setMotorSpeeds(float leftSpeed, float rightSpeed)
{
    m_leftMotor.setTargetSpeed(leftSpeed);
    m_rightMotor.setTargetSpeed(rightSpeed);
}

void Car::stop()
{
    m_leftMotor.stop();
    m_rightMotor.stop();
}

QMatrix4x4 Car::getTransformMatrix() const
{
    QMatrix4x4 matrix;
    matrix.translate(m_position.x(), m_position.y(), 0);
    matrix.rotate(qRadiansToDegrees(m_rotation), 0, 0, 1);
    return matrix;
}

void Car::updatePhysics(float deltaTime)
{
    if (deltaTime <= 0.0f) {
        return;
    }
    
    // 获取电机速度
    float leftSpeed = m_leftMotor.getSpeed();
    float rightSpeed = m_rightMotor.getSpeed();
    
    // 计算线速度和角速度
    float linearSpeed = (leftSpeed + rightSpeed) / 2.0f;
    float angularSpeed = (rightSpeed - leftSpeed) / m_wheelbase;
    
    // 更新位置和姿态
    float newRotation = m_rotation + angularSpeed * deltaTime;
    float deltaX = linearSpeed * qCos(m_rotation) * deltaTime;
    float deltaY = linearSpeed * qSin(m_rotation) * deltaTime;
    
    QPointF newPosition = m_position + QPointF(deltaX, deltaY);
    
    // 更新状态
    setRotation(newRotation);
    setPosition(newPosition);
    setSpeed(linearSpeed);
}
