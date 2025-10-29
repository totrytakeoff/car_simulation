#include "motor.h"
#include <QtMath>

Motor::Motor(QObject *parent)
    : QObject(parent)
    , m_speed(0.0f)
    , m_targetSpeed(0.0f)
    , m_maxSpeed(100.0f)
    , m_acceleration(50.0f)
    , m_deceleration(50.0f)
    , m_power(0.0f)
    , m_braking(false)
{
}

void Motor::setTargetSpeed(float speed)
{
    // 限制目标速度在最大速度范围内
    m_targetSpeed = qBound(-m_maxSpeed, speed, m_maxSpeed);
    
    // 计算功率百分比
    if (m_maxSpeed > 0) {
        m_power = qAbs(m_targetSpeed) / m_maxSpeed;
    } else {
        m_power = 0.0f;
    }
    
    emit powerChanged(m_power);
}

void Motor::update(float deltaTime)
{
    if (deltaTime <= 0.0f) {
        return;
    }
    
    float speedDiff = m_targetSpeed - m_speed;
    
    if (m_braking) {
        // 刹车状态：快速减速
        if (qAbs(m_speed) > 0.01f) {
            float brakeDecel = m_deceleration * 2.0f; // 刹车减速度加倍
            if (m_speed > 0) {
                m_speed = qMax(0.0f, m_speed - brakeDecel * deltaTime);
            } else {
                m_speed = qMin(0.0f, m_speed + brakeDecel * deltaTime);
            }
        } else {
            m_speed = 0.0f;
        }
    } else {
        // 正常加速/减速
        if (qAbs(speedDiff) > 0.01f) {
            float maxChange = (speedDiff > 0) ? m_acceleration : m_deceleration;
            maxChange *= deltaTime;
            
            if (qAbs(speedDiff) <= maxChange) {
                m_speed = m_targetSpeed;
            } else {
                m_speed += (speedDiff > 0) ? maxChange : -maxChange;
            }
        } else {
            m_speed = m_targetSpeed;
        }
    }
    
    emit speedChanged(m_speed);
}
