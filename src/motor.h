#ifndef MOTOR_H
#define MOTOR_H

#include <QObject>

class Motor : public QObject
{
    Q_OBJECT

public:
    explicit Motor(QObject *parent = nullptr);
    
    // 电机参数
    float getSpeed() const { return m_speed; }
    float getTargetSpeed() const { return m_targetSpeed; }
    float getMaxSpeed() const { return m_maxSpeed; }
    float getAcceleration() const { return m_acceleration; }
    float getDeceleration() const { return m_deceleration; }
    
    // 设置参数
    void setTargetSpeed(float speed);
    void setMaxSpeed(float maxSpeed) { m_maxSpeed = maxSpeed; }
    void setAcceleration(float acceleration) { m_acceleration = acceleration; }
    void setDeceleration(float deceleration) { m_deceleration = deceleration; }
    
    // 更新电机状态
    void update(float deltaTime);
    
    // 控制
    void stop() { setTargetSpeed(0.0f); }
    void brake() { m_braking = true; }
    void releaseBrake() { m_braking = false; }
    
    // 状态
    bool isBraking() const { return m_braking; }
    float getPower() const { return m_power; }

signals:
    void speedChanged(float speed);
    void powerChanged(float power);

private:
    float m_speed;         // 当前速度
    float m_targetSpeed;   // 目标速度
    float m_maxSpeed;      // 最大速度
    float m_acceleration;  // 加速度
    float m_deceleration;  // 减速度
    float m_power;         // 当前功率 (0-1)
    bool m_braking;        // 是否在刹车
};

#endif // MOTOR_H
