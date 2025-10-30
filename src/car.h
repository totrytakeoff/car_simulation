#ifndef CAR_H
#define CAR_H

#include <QObject>
#include <QPointF>
#include <QMatrix4x4>
#include <vector>
#include "motor.h"
#include "sensor.h"

class Car : public QObject
{
    Q_OBJECT

public:
    explicit Car(QObject *parent = nullptr);
    
    // 位置和姿态
    QPointF getPosition() const { return m_position; }
    float getRotation() const { return m_rotation; }
    float getSpeed() const { return m_speed; }
    
    // 设置位置和姿态
    void setPosition(const QPointF& position);
    void setRotation(float rotation);
    void setSpeed(float speed);
    
    // 物理参数
    float getWidth() const { return m_width; }
    float getHeight() const { return m_height; }
    float getWheelbase() const { return m_wheelbase; }
    
    // 设置物理参数
    void setWidth(float width);
    void setHeight(float height);
    void setWheelbase(float wheelbase);
    
    // 电机和传感器访问
    Motor* getLeftMotor() { return &m_leftMotor; }
    Motor* getRightMotor() { return &m_rightMotor; }
    std::vector<Sensor*>& getSensors() { return m_sensors; }
    const std::vector<Sensor*>& getSensors() const { return m_sensors; }
    
    // 更新小车状态
    void update(float deltaTime);
    
    // 控制接口
    void setMotorSpeeds(float leftSpeed, float rightSpeed);
    void stop();
    
    // 获取变换矩阵
    QMatrix4x4 getTransformMatrix() const;

signals:
    void positionChanged(const QPointF& position);
    void rotationChanged(float rotation);
    void speedChanged(float speed);

private:
    // 位置和姿态
    QPointF m_position;
    float m_rotation;  // 弧度
    float m_speed;
    
    // 物理尺寸
    float m_width;
    float m_height;
    float m_wheelbase;
    
    // 电机
    Motor m_leftMotor;
    Motor m_rightMotor;
    
    // 传感器数组
    std::vector<Sensor*> m_sensors;
    
    // 物理计算
    void updatePhysics(float deltaTime);
};

#endif // CAR_H
