#ifndef CONTROLALGORITHM_H
#define CONTROLALGORITHM_H

#include <QObject>
#include <QString>
#include <QJsonObject>
#include <QJsonDocument>

class Car;
class Sensor;
class Motor;

/**
 * @brief 控制算法基类
 * 
 * 所有控制算法都应该继承这个基类，并实现control()方法。
 * 这样可以方便地插入不同的控制算法进行测试和比较。
 */
class ControlAlgorithm : public QObject
{
    Q_OBJECT

public:
    explicit ControlAlgorithm(QObject *parent = nullptr);
    virtual ~ControlAlgorithm();

    /**
     * @brief 算法名称
     */
    virtual QString getName() const = 0;

    /**
     * @brief 算法描述
     */
    virtual QString getDescription() const = 0;

    /**
     * @brief 控制算法主函数
     * @param car 小车对象指针
     * @param dt 时间步长（秒）
     * 
     * 这是控制算法的核心函数，每个时间步都会调用。
     * 在这个函数中读取传感器数据，计算控制输出，设置电机速度。
     */
    virtual void control(Car* car, float dt) = 0;

    /**
     * @brief 初始化算法
     * @param car 小车对象指针
     * 
     * 在仿真开始前调用，用于初始化算法参数。
     */
    virtual void initialize(Car* car);

    /**
     * @brief 重置算法
     * 
     * 在仿真重置时调用，用于重置算法状态。
     */
    virtual void reset();

    /**
     * @brief 获取算法参数
     * @return 参数JSON对象
     */
    virtual QJsonObject getParameters() const;

    /**
     * @brief 设置算法参数
     * @param params 参数JSON对象
     */
    virtual void setParameters(const QJsonObject& params);

    /**
     * @brief 获取算法状态信息
     * @return 状态信息字符串
     */
    virtual QString getStatusInfo() const;

signals:
    /**
     * @brief 参数改变信号
     */
    void parametersChanged();

    /**
     * @brief 状态信息更新信号
     */
    void statusInfoUpdated(const QString& info);

protected:
    /**
     * @brief 获取传感器值的辅助函数
     */
    float getSensorValue(const Car* car, const QString& sensorName) const;
    
    /**
     * @brief 设置电机速度的辅助函数
     */
    void setMotorSpeed(Car* car, float leftSpeed, float rightSpeed);
    
    /**
     * @brief 获取小车位置的辅助函数
     */
    QPointF getCarPosition(const Car* car) const;
    
    /**
     * @brief 获取小车角度的辅助函数
     */
    float getCarRotation(const Car* car) const;

protected:
    QString m_statusInfo;
};

/**
 * @brief 简单循线算法示例
 * 
 * 这是一个基础的循线算法实现，作为示例供参考。
 */
class SimpleLineFollower : public ControlAlgorithm
{
    Q_OBJECT

public:
    explicit SimpleLineFollower(QObject *parent = nullptr);
    
    QString getName() const override { return "Simple Line Follower"; }
    QString getDescription() const override { return "基础的循线算法，使用PD控制"; }
    
    void control(Car* car, float dt) override;
    void initialize(Car* car) override;
    void reset() override;
    
    QJsonObject getParameters() const override;
    void setParameters(const QJsonObject& params) override;
    QString getStatusInfo() const override;

private:
    // 控制参数
    float m_baseSpeed;      // 基础速度
    float m_kp;             // 比例系数
    float m_kd;             // 微分系数
    float m_maxSpeed;       // 最大速度
    float m_minSpeed;       // 最小速度
    
    // 状态变量
    float m_lastError;      // 上次误差
    float m_integral;       // 积分项（如果需要PI控制）
    
    // 传感器配置
    int m_leftSensorIndex;  // 左传感器索引
    int m_rightSensorIndex;  // 右传感器索引
};

/**
 * @brief PID循线算法
 * 
 * 使用完整的PID控制器进行循线。
 */
class PIDLineFollower : public ControlAlgorithm
{
    Q_OBJECT

public:
    explicit PIDLineFollower(QObject *parent = nullptr);
    
    QString getName() const override { return "PID Line Follower"; }
    QString getDescription() const override { return "PID循线算法，包含积分项消除稳态误差"; }
    
    void control(Car* car, float dt) override;
    void initialize(Car* car) override;
    void reset() override;
    
    QJsonObject getParameters() const override;
    void setParameters(const QJsonObject& params) override;
    QString getStatusInfo() const override;

private:
    // PID参数
    float m_baseSpeed;
    float m_kp;             // 比例系数
    float m_ki;             // 积分系数
    float m_kd;             // 微分系数
    float m_maxSpeed;
    float m_minSpeed;
    float m_integralLimit;  // 积分限幅
    
    // 状态变量
    float m_lastError;
    float m_integral;
    
    // 传感器配置
    int m_leftSensorIndex;
    int m_rightSensorIndex;
};

/**
 * @brief 算法工厂类
 * 
 * 用于创建和管理不同的控制算法实例。
 */
class ControlAlgorithmFactory
{
public:
    /**
     * @brief 创建算法实例
     * @param algorithmName 算法名称
     * @return 算法实例指针，调用者负责释放内存
     */
    static ControlAlgorithm* createAlgorithm(const QString& algorithmName);
    
    /**
     * @brief 获取所有可用算法名称
     * @return 算法名称列表
     */
    static QStringList getAvailableAlgorithms();
    
    /**
     * @brief 注册自定义算法
     * @param name 算法名称
     * @param creator 创建函数
     */
    static void registerAlgorithm(const QString& name, 
                                 std::function<ControlAlgorithm*()> creator);

private:
    static QMap<QString, std::function<ControlAlgorithm*()>> s_algorithms;
};

#endif // CONTROLALGORITHM_H
