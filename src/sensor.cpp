#include "sensor.h"
#include "road.h"
#include <QtMath>
#include <QLineF>
#include <QRandomGenerator>
#include <QDebug>

Sensor::Sensor(SensorType type, QObject *parent)
    : QObject(parent)
    , m_type(type)
    , m_localPosition(0, 0)
    , m_angle(0)
    , m_range(20.0f)  // 20cm检测范围，更合理
    , m_fov(M_PI / 6.0f)  // 30度视场角
    , m_value(0.0f)
    , m_vectorValue(0, 0, 0)
    , m_active(false)
    , m_minValue(0.0f)
    , m_maxValue(1.0f)
    , m_calibrated(false)
{
}

void Sensor::setLocalPosition(const QPointF& position)
{
    m_localPosition = position;
}

void Sensor::setAngle(float angle)
{
    m_angle = angle;
}

void Sensor::update(const QPointF& carPosition, float carRotation, const Road* road)
{
    if (!road) {
        m_active = false;
        m_value = 0.0f;
        emit activeChanged(false);
        emit valueChanged(0.0f);
        return;
    }
    
    // 转换到世界坐标
    QPointF worldPosition = localToWorld(m_localPosition, carPosition, carRotation);
    float worldAngle = carRotation + m_angle;
    
    // 根据传感器类型进行检测
    switch (m_type) {
    case LINE_FOLLOWER:
        m_value = detectLine(worldPosition, worldAngle, road);
        break;
    case DISTANCE:
        m_value = detectDistance(worldPosition, worldAngle, road);
        break;
    case COLOR:
        m_value = detectColor(worldPosition, worldAngle, road);
        break;
    case GYROSCOPE:
        m_vectorValue = detectGyro(worldPosition, worldAngle, road);
        m_value = m_vectorValue.length();
        break;
    }
    
    // 更新激活状态
    bool wasActive = m_active;
    m_active = (m_value > 0.01f) || (m_vectorValue.length() > 0.01f);
    
    // 应用校准
    if (m_calibrated) {
        m_value = (m_value - m_minValue) / (m_maxValue - m_minValue);
        m_value = qBound(0.0f, m_value, 1.0f);
    }
    
    // 发送信号（只在状态显著变化时发送）
    if (wasActive != m_active) {
        emit activeChanged(m_active);
    }
    // 只在值变化超过阈值时发送信号，避免频繁跳变
    static float lastValue = 0.0f;
    if (qAbs(m_value - lastValue) > 0.05f) { // 5%的变化阈值
        emit valueChanged(m_value);
        lastValue = m_value;
    }
}

void Sensor::calibrate(float minValue, float maxValue)
{
    m_minValue = minValue;
    m_maxValue = maxValue;
    m_calibrated = true;
}

void Sensor::resetCalibration()
{
    m_minValue = 0.0f;
    m_maxValue = 1.0f;
    m_calibrated = false;
}

float Sensor::detectLine(const QPointF& worldPosition, float worldAngle, const Road* road)
{
    Road::LineInfo lineInfo = road->detectLineAt(worldPosition, worldAngle, m_range);
    
    if (lineInfo.detected && lineInfo.confidence > 0.1f) {
        // 灰度传感器：检测到黑线时返回高值（接近1.0），白色区域返回低值（接近0）
        // 使用confidence作为主要值，因为它已经考虑了距离因素
        float grayValue = lineInfo.confidence;
        
        // 添加极少量噪声模拟真实传感器
        float noise = (QRandomGenerator::global()->bounded(100) - 50) / 5000.0f; // ±0.01的噪声
        grayValue += noise;
        
        // 限制在0-1范围内
        grayValue = qBound(0.0f, grayValue, 1.0f);
        
        // 静态调试：偶尔输出传感器值
        static int counter = 0;
        if (++counter % 100 == 0) {
            qDebug() << QString("传感器检测: 位置(%.1f, %.1f), 距离=%.2f, 置信度=%.2f, 值=%.2f")
                        .arg(worldPosition.x()).arg(worldPosition.y())
                        .arg(lineInfo.distance).arg(lineInfo.confidence).arg(grayValue);
        }
        
        return grayValue;
    }
    
    // 没有检测到线，返回白色区域的值（接近0）
    float noise = (QRandomGenerator::global()->bounded(100) - 50) / 5000.0f; // ±0.01的噪声
    return qBound(0.0f, 0.02f + noise, 0.05f); // 白色区域的基础值
}

float Sensor::detectDistance(const QPointF& worldPosition, float worldAngle, const Road* road)
{
    // 检测到障碍物的距离
    QVector<Road::Obstacle> obstacles = road->getObstacles();
    float minDistance = m_range;
    
    for (const Road::Obstacle& obstacle : obstacles) {
        // 计算传感器射线与障碍物的交点
        QPointF rayEnd = worldPosition + QPointF(qCos(worldAngle) * m_range, qSin(worldAngle) * m_range);
        
        // 简化的距离检测：检查射线是否经过障碍物附近
        QPointF toObstacle = obstacle.position - worldPosition;
        float distanceToObstacle = QLineF(worldPosition, obstacle.position).length();
        
        // 检查障碍物是否在传感器前方
        float angleToObstacle = qAtan2(toObstacle.y(), toObstacle.x());
        float angleDiff = qAbs(angleToObstacle - worldAngle);
        
        // 标准化角度差到 [-π, π]
        while (angleDiff > M_PI) {
            angleDiff -= 2 * M_PI;
        }
        while (angleDiff < -M_PI) {
            angleDiff += 2 * M_PI;
        }
        
        if (qAbs(angleDiff) < m_fov / 2.0f && distanceToObstacle < minDistance) {
            minDistance = distanceToObstacle;
        }
    }
    
    // 转换为传感器值 (距离越近值越大)
    if (minDistance < m_range) {
        return 1.0f - (minDistance / m_range);
    }
    
    return 0.0f;
}

float Sensor::detectColor(const QPointF& worldPosition, float worldAngle, const Road* road)
{
    // 简化的颜色检测：基于位置返回不同的值
    // 在实际应用中，这里可以检查道路表面的颜色
    
    if (road->isOnRoad(worldPosition)) {
        // 在道路上：返回基础值
        return 0.5f;
    } else {
        // 不在道路上：返回不同的值
        return 0.0f;
    }
}

QVector3D Sensor::detectGyro(const QPointF& worldPosition, float worldAngle, const Road* road)
{
    // 陀螺仪传感器：返回角速度和方向
    // 这里简化为返回当前的方向向量
    
    return QVector3D(
        qCos(worldAngle),
        qSin(worldAngle),
        0.0f
    );
}

QPointF Sensor::localToWorld(const QPointF& localPos, const QPointF& carPos, float carRotation) const
{
    // 旋转变换
    float cosAngle = qCos(carRotation);
    float sinAngle = qSin(carRotation);
    
    float worldX = localPos.x() * cosAngle - localPos.y() * sinAngle;
    float worldY = localPos.x() * sinAngle + localPos.y() * cosAngle;
    
    // 平移变换
    return QPointF(worldX + carPos.x(), worldY + carPos.y());
}
