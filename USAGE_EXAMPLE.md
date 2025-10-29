# 智能小车模拟仿真程序使用示例

## 快速开始

### 1. 编译项目

```bash
mkdir build
cd build
cmake ..
make
```

### 2. 运行程序

```bash
./CarSimulator
```

## 控制算法开发示例

### 创建自定义控制算法

下面是一个简单的自定义循线算法示例：

```cpp
#include "controlalgorithm.h"

class MyCustomAlgorithm : public ControlAlgorithm
{
    Q_OBJECT

public:
    explicit MyCustomAlgorithm(QObject *parent = nullptr)
        : ControlAlgorithm(parent)
        , m_baseSpeed(30.0f)
        , m_kp(0.8f)
    {
    }
    
    QString getName() const override { 
        return "My Custom Algorithm"; 
    }
    
    QString getDescription() const override { 
        return "我的自定义循线算法"; 
    }
    
    void control(Car* car, float dt) override
    {
        Q_UNUSED(dt)
        
        if (!car) return;
        
        // 获取传感器数据
        const auto& sensors = car->getSensors();
        if (sensors.size() < 2) return;
        
        float leftValue = sensors[0]->getValue();
        float rightValue = sensors[1]->getValue();
        
        // 计算误差
        float error = rightValue - leftValue;
        
        // 简单比例控制
        float control = m_kp * error;
        
        // 计算轮速
        float leftSpeed = m_baseSpeed - control;
        float rightSpeed = m_baseSpeed + control;
        
        // 限制速度
        leftSpeed = qBound(0.0f, leftSpeed, 100.0f);
        rightSpeed = qBound(0.0f, rightSpeed, 100.0f);
        
        // 设置电机速度
        setMotorSpeed(car, leftSpeed, rightSpeed);
        
        // 更新状态信息
        m_statusInfo = QString("Error: %1, L: %2, R: %3")
                       .arg(error, 0, 'f', 3)
                       .arg(leftSpeed, 0, 'f', 1)
                       .arg(rightSpeed, 0, 'f', 1);
        emit statusInfoUpdated(m_statusInfo);
    }
    
    void reset() override
    {
        ControlAlgorithm::reset();
        // 重置算法状态
    }
    
    QJsonObject getParameters() const override
    {
        QJsonObject params;
        params["baseSpeed"] = m_baseSpeed;
        params["kp"] = m_kp;
        return params;
    }
    
    void setParameters(const QJsonObject& params) override
    {
        if (params.contains("baseSpeed"))
            m_baseSpeed = params["baseSpeed"].toDouble();
        if (params.contains("kp"))
            m_kp = params["kp"].toDouble();
        
        emit parametersChanged();
    }

private:
    float m_baseSpeed;
    float m_kp;
};
```

### 注册自定义算法

在程序启动时注册你的算法：

```cpp
#include "controlalgorithm.h"

// 在main函数或适当的地方
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    
    // 注册自定义算法
    ControlAlgorithmFactory::registerAlgorithm(
        "My Custom Algorithm",
        []() { return new MyCustomAlgorithm(); }
    );
    
    // 其他初始化代码...
    
    MainWindow window;
    window.show();
    
    return app.exec();
}
```

## 内置算法使用

### Simple Line Follower

基础的PD循线算法：

```cpp
// 创建算法
ControlAlgorithm* algorithm = ControlAlgorithmFactory::createAlgorithm("Simple Line Follower");

// 设置参数
QJsonObject params;
params["baseSpeed"] = 50.0;  // 基础速度
params["kp"] = 1.0;          // 比例系数
params["kd"] = 0.1;          // 微分系数
params["maxSpeed"] = 100.0;  // 最大速度
params["minSpeed"] = 0.0;    // 最小速度
algorithm->setParameters(params);

// 初始化
algorithm->initialize(car);

// 在仿真循环中调用
algorithm->control(car, deltaTime);
```

### PID Line Follower

完整的PID循线算法：

```cpp
// 创建算法
ControlAlgorithm* algorithm = ControlAlgorithmFactory::createAlgorithm("PID Line Follower");

// 设置参数
QJsonObject params;
params["baseSpeed"] = 50.0;      // 基础速度
params["kp"] = 1.0;              // 比例系数
params["ki"] = 0.01;             // 积分系数
params["kd"] = 0.1;              // 微分系数
params["integralLimit"] = 50.0;  // 积分限幅
algorithm->setParameters(params);
```

## 传感器配置

### 循线传感器

```cpp
// 创建循线传感器
Sensor* leftSensor = new Sensor(Sensor::LINE_FOLLOWER);
leftSensor->setLocalPosition(QPointF(-10, 15));  // 左侧位置
leftSensor->setRange(20.0);                     // 检测范围

Sensor* rightSensor = new Sensor(Sensor::LINE_FOLLOWER);
rightSensor->setLocalPosition(QPointF(10, 15));  // 右侧位置
rightSensor->setRange(20.0);

// 添加到小车
car->getSensors().push_back(leftSensor);
car->getSensors().push_back(rightSensor);
```

### 距离传感器

```cpp
// 创建距离传感器（用于避障）
Sensor* frontSensor = new Sensor(Sensor::DISTANCE);
frontSensor->setLocalPosition(QPointF(0, 20));  // 前方位置
frontSensor->setAngle(0);                        // 朝前
frontSensor->setRange(100.0);                    // 检测距离
```

## 电机配置

```cpp
// 获取电机对象
Motor* leftMotor = car->getLeftMotor();
Motor* rightMotor = car->getRightMotor();

// 设置电机参数
leftMotor->setMaxSpeed(100.0);
leftMotor->setAcceleration(50.0);
leftMotor->setDeceleration(100.0);

rightMotor->setMaxSpeed(100.0);
rightMotor->setAcceleration(50.0);
rightMotor->setDeceleration(100.0);
```

## 道路配置

### 简单直线赛道

```cpp
// 创建直线赛道
Road* road = new Road();

// 设置中心线点
QPolygonF centerLine;
centerLine << QPointF(0, 0) << QPointF(800, 0);
road->setCenterLine(centerLine);

// 设置道路宽度
road->setWidth(100);
```

### 曲线赛道

```cpp
// 创建曲线赛道
QPolygonF centerLine;
centerLine << QPointF(0, 0)
           << QPointF(200, 0)
           << QPointF(400, 100)
           << QPointF(600, 100)
           << QPointF(800, 0);
road->setCenterLine(centerLine);
```

## 调试技巧

### 1. 查看传感器数据

```cpp
// 在控制算法中打印传感器数据
const auto& sensors = car->getSensors();
for (int i = 0; i < sensors.size(); ++i) {
    qDebug() << "Sensor" << i << ":" << sensors[i]->getValue();
}
```

### 2. 监控算法状态

```cpp
// 连接状态信息信号
connect(algorithm, &ControlAlgorithm::statusInfoUpdated,
        [](const QString& info) {
            qDebug() << "Algorithm Status:" << info;
        });
```

### 3. 参数调优

```cpp
// 实时调整参数
QJsonObject params = algorithm->getParameters();
params["kp"] = 1.5;  // 增加比例系数
algorithm->setParameters(params);
```

## 常见问题

### Q: 小车不循线怎么办？
A: 检查传感器位置和角度，确保传感器能够检测到线。调整控制参数（kp, kd）。

### Q: 小车震荡怎么办？
A: 减小比例系数kp，增加微分系数kd来抑制震荡。

### Q: 小车速度太慢怎么办？
A: 增加baseSpeed参数，但要注意稳定性。

### Q: 如何添加新的传感器类型？
A: 在Sensor类中添加新的SensorType枚举值，并实现相应的检测逻辑。

## 性能优化

1. **减少传感器数量**: 只使用必要的传感器
2. **优化更新频率**: 适当降低传感器更新频率
3. **简化算法**: 避免复杂的数学运算
4. **使用缓存**: 缓存计算结果避免重复计算

## 扩展功能

- 数据记录和回放
- 多小车仿真
- 3D可视化
- 机器学习算法集成
- 实时参数调节界面
