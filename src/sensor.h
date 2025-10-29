#ifndef SENSOR_H
#define SENSOR_H

#include <QObject>
#include <QPointF>
#include <QVector3D>

class Road; // 前向声明

class Sensor : public QObject
{
    Q_OBJECT

public:
    enum SensorType {
        LINE_FOLLOWER,    // 循线传感器
        DISTANCE,         // 距离传感器
        COLOR,            // 颜色传感器
        GYROSCOPE         // 陀螺仪传感器
    };

    explicit Sensor(SensorType type, QObject *parent = nullptr);
    
    // 传感器类型
    SensorType getType() const { return m_type; }
    
    // 位置和方向
    QPointF getLocalPosition() const { return m_localPosition; }
    float getAngle() const { return m_angle; }
    void setLocalPosition(const QPointF& position);
    void setAngle(float angle);
    
    // 传感器参数
    float getRange() const { return m_range; }
    float getFOV() const { return m_fov; }  // 视场角
    void setRange(float range) { m_range = range; }
    void setFOV(float fov) { m_fov = fov; }
    
    // 读取数据
    float getValue() const { return m_value; }
    QVector3D getVectorValue() const { return m_vectorValue; }
    bool isActive() const { return m_active; }
    QString getName() const { return m_name; }
    
    // 更新传感器数据
    void update(const QPointF& carPosition, float carRotation, const Road* road);
    
    // 校准
    void calibrate(float minValue, float maxValue);
    void resetCalibration();

signals:
    void valueChanged(float value);
    void activeChanged(bool active);

private:
    SensorType m_type;
    QString m_name;            // 传感器名称
    QPointF m_localPosition;  // 相对于小车的位置
    float m_angle;             // 相对于小车的角度
    
    // 传感器参数
    float m_range;             // 检测范围
    float m_fov;               // 视场角
    
    // 传感器数据
    float m_value;             // 传感器值
    QVector3D m_vectorValue;   // 向量值（用于陀螺仪等）
    bool m_active;             // 是否激活
    
    // 校准参数
    float m_minValue;
    float m_maxValue;
    bool m_calibrated;
    
    // 内部计算方法
    float detectLine(const QPointF& worldPosition, float worldAngle, const Road* road);
    float detectDistance(const QPointF& worldPosition, float worldAngle, const Road* road);
    float detectColor(const QPointF& worldPosition, float worldAngle, const Road* road);
    QVector3D detectGyro(const QPointF& worldPosition, float worldAngle, const Road* road);
    
    QPointF localToWorld(const QPointF& localPos, const QPointF& carPos, float carRotation) const;
};

#endif // SENSOR_H
