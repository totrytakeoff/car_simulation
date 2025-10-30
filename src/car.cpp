#include "car.h"
#include <QtMath>

Car::Car(QObject *parent)
    : QObject(parent)
    , m_position(0, 0)
    , m_rotation(0)
    , m_speed(0)
    , m_width(16.5f)  // 车宽16.5cm（左侧轮外侧到右侧轮外侧）
    , m_height(12.0f) // 车长12cm
    , m_wheelbase(12.0f) // 轴距12cm
    , m_leftMotor(this)
    , m_rightMotor(this)
{
    // 创建8路灰度传感器阵列，居中排列
    float sensorWidth = 0.5f;     // 传感器宽度0.5cm
    float sensorSpacing = 0.5f;    // 传感器间距0.5cm
    int numSensors = 8;
    
    // 计算传感器阵列的总宽度
    float totalSensorWidth = numSensors * sensorWidth + (numSensors - 1) * sensorSpacing;
    
    // 计算起始位置，使传感器阵列居中
    float sensorStartY = -totalSensorWidth / 2.0f + sensorWidth / 2.0f;
    
    for (int i = 0; i < numSensors; ++i) {
        Sensor* graySensor = new Sensor(Sensor::LINE_FOLLOWER, this);
        
        // 计算传感器位置：居中排列，从左到右
        float yOffset = sensorStartY + i * (sensorWidth + sensorSpacing);
        // 传感器在车前方2cm处，这样可以更早检测到线的变化
        graySensor->setLocalPosition(QPointF(m_height/2.0f + 2.0f, yOffset));
        graySensor->setAngle(0);  // 传感器朝向（0度表示向前）
        graySensor->setRange(10.0f);  // 检测范围10cm，足够检测线
        graySensor->setFOV(M_PI / 8.0f);  // 22.5度视场角
        
        m_sensors.push_back(graySensor);
    }
    
    // 前方距离传感器
    Sensor* distanceSensor = new Sensor(Sensor::DISTANCE, this);
    distanceSensor->setLocalPosition(QPointF(m_height/2.0f, 0));
    distanceSensor->setAngle(0);
    distanceSensor->setRange(30.0f);  // 检测范围30cm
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

void Car::setWidth(float width)
{
    if (qAbs(m_width - width) > 0.001f) {
        m_width = width;
        // 可以添加信号通知尺寸变化
    }
}

void Car::setHeight(float height)
{
    if (qAbs(m_height - height) > 0.001f) {
        m_height = height;
        // 可以添加信号通知尺寸变化
    }
}

void Car::setWheelbase(float wheelbase)
{
    if (qAbs(m_wheelbase - wheelbase) > 0.001f) {
        m_wheelbase = wheelbase;
        // 可以添加信号通知尺寸变化
    }
}
