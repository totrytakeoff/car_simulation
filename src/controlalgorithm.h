#ifndef CONTROLALGORITHM_H
#define CONTROLALGORITHM_H

#include <QObject>
#include <QVector>
#include <QPointF>
#include <QTimer>
#include <functional>
#include <memory>

class Car;
class Sensor;

// 传感器数据结构
struct SensorData {
    int sensorId;
    float value;
    bool active;
    QPointF position;
    float angle;
};

// PID参数结构
struct PIDParams {
    float kp;           // 比例系数
    float ki;           // 积分系数
    float kd;           // 微分系数
    float maxIntegral;  // 积分限幅
    float maxOutput;   // 输出限幅
    
    PIDParams(float p = 0.5f, float i = 0.01f, float d = 0.1f, 
             float maxInt = 100.0f, float maxOut = 50.0f)
        : kp(p), ki(i), kd(d), maxIntegral(maxInt), maxOutput(maxOut) {}
};

// 电机控制结构
struct MotorControl {
    float leftSpeed;
    float rightSpeed;
    
    MotorControl(float left = 0.0f, float right = 0.0f)
        : leftSpeed(left), rightSpeed(right) {}
};

// 控制算法回调函数类型定义
using ControlCallback = std::function<MotorControl(const QVector<SensorData>&, const PIDParams&)>;

class ControlAlgorithm : public QObject
{
    Q_OBJECT

public:
    explicit ControlAlgorithm(QObject *parent = nullptr);
    
    // 设置控制对象
    void setCar(Car* car);
    
    // PID参数控制
    void setPIDParams(const PIDParams& params);
    PIDParams getPIDParams() const { return m_pidParams; }
    
    // 基础速度控制
    void setBaseSpeed(float speed);
    float getBaseSpeed() const { return m_baseSpeed; }
    
    // 控制算法设置
    void setControlCallback(ControlCallback callback);
    
    // 控制状态
    void startControl();
    void stopControl();
    bool isRunning() const { return m_isRunning; }
    
    // 预设控制算法
    MotorControl lineFollowBasic(const QVector<SensorData>& sensors, const PIDParams& params);
    MotorControl lineFollowAdvanced(const QVector<SensorData>& sensors, const PIDParams& params);
    MotorControl obstacleAvoid(const QVector<SensorData>& sensors, const PIDParams& params);
    
    // 获取当前传感器数据
    QVector<SensorData> getCurrentSensorData() const { return m_currentSensorData; }
    
    // 获取当前电机控制值
    MotorControl getCurrentMotorControl() const { return m_currentMotorControl; }

signals:
    void controlStarted();
    void controlStopped();
    void sensorDataUpdated(const QVector<SensorData>& sensors);
    void motorControlUpdated(const MotorControl& control);
    void pidParamsChanged(const PIDParams& params);
    void baseSpeedChanged(float speed);

private slots:
    void onControlTimer();

private:
    // 控制对象
    Car* m_car;
    
    // 控制状态
    bool m_isRunning;
    QTimer* m_controlTimer;
    
    // PID参数
    PIDParams m_pidParams;
    
    // 基础速度
    float m_baseSpeed;
    
    // 控制算法
    ControlCallback m_controlCallback;
    
    // 当前数据
    QVector<SensorData> m_currentSensorData;
    MotorControl m_currentMotorControl;
    
    // PID计算变量
    float m_lastError;
    float m_integral;
    
    // 内部方法
    void updateSensorData();
    void applyMotorControl(const MotorControl& control);
    float calculatePID(float error, float dt);
};

#endif // CONTROLALGORITHM_H
