#include "controlpanel.h"
#include "car.h"
#include "road.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QCheckBox>
#include <QTextEdit>
#include <QTabWidget>
#include <QTimer>
#include <QRandomGenerator>

ControlPanel::ControlPanel(QWidget *parent)
    : QWidget(parent)
    , m_car(nullptr)
    , m_road(nullptr)
{
    setupUI();
}

void ControlPanel::setCar(Car* car)
{
    m_car = car;
    updateCarControls();
}

void ControlPanel::setRoad(Road* road)
{
    m_road = road;
    updateRoadControls();
}

void ControlPanel::setupUI()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    
    // 创建标签页
    m_tabWidget = new QTabWidget(this);
    mainLayout->addWidget(m_tabWidget);
    
    // 仿真控制标签页
    setupSimulationTab();
    
    // 小车参数标签页
    setupCarTab();
    
    // 道路设置标签页
    setupRoadTab();
    
    // 传感器配置标签页
    setupSensorTab();
    
    // 代码编辑标签页
    setupCodeTab();
    
    setLayout(mainLayout);
}

void ControlPanel::setupSimulationTab()
{
    QWidget* simTab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(simTab);
    
    // 仿真控制按钮
    QGroupBox* controlGroup = new QGroupBox("仿真控制");
    QVBoxLayout* controlLayout = new QVBoxLayout(controlGroup);
    
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    
    m_startBtn = new QPushButton("开始");
    m_pauseBtn = new QPushButton("暂停");
    m_stopBtn = new QPushButton("停止");
    m_resetBtn = new QPushButton("重置");
    
    buttonLayout->addWidget(m_startBtn);
    buttonLayout->addWidget(m_pauseBtn);
    buttonLayout->addWidget(m_stopBtn);
    buttonLayout->addWidget(m_resetBtn);
    
    controlLayout->addLayout(buttonLayout);
    
    // 仿真参数
    QGridLayout* paramLayout = new QGridLayout();
    
    paramLayout->addWidget(new QLabel("仿真速度:"), 0, 0);
    m_simSpeedSlider = new QSlider(Qt::Horizontal);
    m_simSpeedSlider->setRange(1, 100);
    m_simSpeedSlider->setValue(50);
    paramLayout->addWidget(m_simSpeedSlider, 0, 1);
    
    paramLayout->addWidget(new QLabel("时间步长:"), 1, 0);
    m_timeStepSpin = new QDoubleSpinBox();
    m_timeStepSpin->setRange(0.001, 0.1);
    m_timeStepSpin->setValue(0.016);
    m_timeStepSpin->setSingleStep(0.001);
    m_timeStepSpin->setDecimals(3);
    paramLayout->addWidget(m_timeStepSpin, 1, 1);
    
    controlLayout->addLayout(paramLayout);
    layout->addWidget(controlGroup);
    
    // 显示选项
    QGroupBox* displayGroup = new QGroupBox("显示选项");
    QVBoxLayout* displayLayout = new QVBoxLayout(displayGroup);
    
    m_showGridCheck = new QCheckBox("显示网格");
    m_showSensorsCheck = new QCheckBox("显示传感器");
    m_showSensorRaysCheck = new QCheckBox("显示传感器射线");
    m_showCoordinatesCheck = new QCheckBox("显示坐标轴");
    
    displayLayout->addWidget(m_showGridCheck);
    displayLayout->addWidget(m_showSensorsCheck);
    displayLayout->addWidget(m_showSensorRaysCheck);
    displayLayout->addWidget(m_showCoordinatesCheck);
    
    layout->addWidget(displayGroup);
    
    layout->addStretch();
    
    m_tabWidget->addTab(simTab, "仿真控制");
    
    // 连接信号
    connect(m_startBtn, &QPushButton::clicked, this, &ControlPanel::onStartSimulation);
    connect(m_pauseBtn, &QPushButton::clicked, this, &ControlPanel::onPauseSimulation);
    connect(m_stopBtn, &QPushButton::clicked, this, &ControlPanel::onStopSimulation);
    connect(m_resetBtn, &QPushButton::clicked, this, &ControlPanel::onResetSimulation);
}

void ControlPanel::setupCarTab()
{
    QWidget* carTab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(carTab);
    
    // 小车物理参数
    QGroupBox* physicsGroup = new QGroupBox("物理参数");
    QGridLayout* physicsLayout = new QGridLayout(physicsGroup);
    
    physicsLayout->addWidget(new QLabel("宽度:"), 0, 0);
    m_carWidthSpin = new QDoubleSpinBox();
    m_carWidthSpin->setRange(5.0, 50.0);
    m_carWidthSpin->setValue(20.0);
    m_carWidthSpin->setSingleStep(1.0);
    physicsLayout->addWidget(m_carWidthSpin, 0, 1);
    
    physicsLayout->addWidget(new QLabel("高度:"), 1, 0);
    m_carHeightSpin = new QDoubleSpinBox();
    m_carHeightSpin->setRange(5.0, 30.0);
    m_carHeightSpin->setValue(10.0);
    m_carHeightSpin->setSingleStep(1.0);
    physicsLayout->addWidget(m_carHeightSpin, 1, 1);
    
    physicsLayout->addWidget(new QLabel("轴距:"), 2, 0);
    m_wheelbaseSpin = new QDoubleSpinBox();
    m_wheelbaseSpin->setRange(5.0, 30.0);
    m_wheelbaseSpin->setValue(15.0);
    m_wheelbaseSpin->setSingleStep(1.0);
    physicsLayout->addWidget(m_wheelbaseSpin, 2, 1);
    
    layout->addWidget(physicsGroup);
    
    // 电机参数
    QGroupBox* motorGroup = new QGroupBox("电机参数");
    QGridLayout* motorLayout = new QGridLayout(motorGroup);
    
    motorLayout->addWidget(new QLabel("最大速度:"), 0, 0);
    m_maxSpeedSpin = new QDoubleSpinBox();
    m_maxSpeedSpin->setRange(10.0, 200.0);
    m_maxSpeedSpin->setValue(100.0);
    m_maxSpeedSpin->setSingleStep(5.0);
    motorLayout->addWidget(m_maxSpeedSpin, 0, 1);
    
    motorLayout->addWidget(new QLabel("加速度:"), 1, 0);
    m_accelerationSpin = new QDoubleSpinBox();
    m_accelerationSpin->setRange(10.0, 200.0);
    m_accelerationSpin->setValue(50.0);
    m_accelerationSpin->setSingleStep(5.0);
    motorLayout->addWidget(m_accelerationSpin, 1, 1);
    
    motorLayout->addWidget(new QLabel("减速度:"), 2, 0);
    m_decelerationSpin = new QDoubleSpinBox();
    m_decelerationSpin->setRange(10.0, 200.0);
    m_decelerationSpin->setValue(50.0);
    m_decelerationSpin->setSingleStep(5.0);
    motorLayout->addWidget(m_decelerationSpin, 2, 1);
    
    layout->addWidget(motorGroup);
    
    // 手动控制
    QGroupBox* manualGroup = new QGroupBox("手动控制");
    QVBoxLayout* manualLayout = new QVBoxLayout(manualGroup);
    
    QHBoxLayout* motorControlLayout = new QHBoxLayout();
    
    QVBoxLayout* leftMotorLayout = new QVBoxLayout();
    leftMotorLayout->addWidget(new QLabel("左电机"));
    m_leftMotorSlider = new QSlider(Qt::Vertical);
    m_leftMotorSlider->setRange(-100, 100);
    m_leftMotorSlider->setValue(0);
    leftMotorLayout->addWidget(m_leftMotorSlider);
    m_leftMotorLabel = new QLabel("0");
    leftMotorLayout->addWidget(m_leftMotorLabel);
    
    QVBoxLayout* rightMotorLayout = new QVBoxLayout();
    rightMotorLayout->addWidget(new QLabel("右电机"));
    m_rightMotorSlider = new QSlider(Qt::Vertical);
    m_rightMotorSlider->setRange(-100, 100);
    m_rightMotorSlider->setValue(0);
    rightMotorLayout->addWidget(m_rightMotorSlider);
    m_rightMotorLabel = new QLabel("0");
    rightMotorLayout->addWidget(m_rightMotorLabel);
    
    motorControlLayout->addLayout(leftMotorLayout);
    motorControlLayout->addLayout(rightMotorLayout);
    
    manualLayout->addLayout(motorControlLayout);
    
    QPushButton* stopMotorsBtn = new QPushButton("停止电机");
    manualLayout->addWidget(stopMotorsBtn);
    
    layout->addWidget(manualGroup);
    
    layout->addStretch();
    
    m_tabWidget->addTab(carTab, "小车参数");
    
    // 连接信号
    connect(m_leftMotorSlider, &QSlider::valueChanged, this, &ControlPanel::onMotorControlChanged);
    connect(m_rightMotorSlider, &QSlider::valueChanged, this, &ControlPanel::onMotorControlChanged);
    connect(stopMotorsBtn, &QPushButton::clicked, this, &ControlPanel::onStopMotors);
}

void ControlPanel::setupRoadTab()
{
    QWidget* roadTab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(roadTab);
    
    // 道路类型
    QGroupBox* typeGroup = new QGroupBox("道路类型");
    QVBoxLayout* typeLayout = new QVBoxLayout(typeGroup);
    
    m_roadTypeCombo = new QComboBox();
    m_roadTypeCombo->addItem("直线道路", static_cast<int>(Road::STRAIGHT));
    m_roadTypeCombo->addItem("曲线道路", static_cast<int>(Road::CURVE));
    m_roadTypeCombo->addItem("交叉路口", static_cast<int>(Road::INTERSECTION));
    typeLayout->addWidget(m_roadTypeCombo);
    
    layout->addWidget(typeGroup);
    
    // 道路参数
    QGroupBox* paramGroup = new QGroupBox("道路参数");
    QGridLayout* paramLayout = new QGridLayout(paramGroup);
    
    paramLayout->addWidget(new QLabel("道路宽度:"), 0, 0);
    m_roadWidthSpin = new QDoubleSpinBox();
    m_roadWidthSpin->setRange(20.0, 100.0);
    m_roadWidthSpin->setValue(60.0);
    m_roadWidthSpin->setSingleStep(5.0);
    paramLayout->addWidget(m_roadWidthSpin, 0, 1);
    
    layout->addWidget(paramGroup);
    
    // 障碍物
    QGroupBox* obstacleGroup = new QGroupBox("障碍物");
    QVBoxLayout* obstacleLayout = new QVBoxLayout(obstacleGroup);
    
    QPushButton* addObstacleBtn = new QPushButton("添加障碍物");
    QPushButton* clearObstaclesBtn = new QPushButton("清除障碍物");
    
    obstacleLayout->addWidget(addObstacleBtn);
    obstacleLayout->addWidget(clearObstaclesBtn);
    
    layout->addWidget(obstacleGroup);
    
    layout->addStretch();
    
    m_tabWidget->addTab(roadTab, "道路设置");
    
    // 连接信号
    connect(m_roadTypeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ControlPanel::onRoadTypeChanged);
    connect(addObstacleBtn, &QPushButton::clicked, this, &ControlPanel::onAddObstacle);
    connect(clearObstaclesBtn, &QPushButton::clicked, this, &ControlPanel::onClearObstacles);
}

void ControlPanel::setupSensorTab()
{
    QWidget* sensorTab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(sensorTab);
    
    // 传感器列表
    QGroupBox* listGroup = new QGroupBox("传感器列表");
    QVBoxLayout* listLayout = new QVBoxLayout(listGroup);
    
    m_sensorListCombo = new QComboBox();
    listLayout->addWidget(m_sensorListCombo);
    
    layout->addWidget(listGroup);
    
    // 传感器参数
    QGroupBox* paramGroup = new QGroupBox("传感器参数");
    QGridLayout* paramLayout = new QGridLayout(paramGroup);
    
    paramLayout->addWidget(new QLabel("类型:"), 0, 0);
    m_sensorTypeCombo = new QComboBox();
    m_sensorTypeCombo->addItem("循线传感器", static_cast<int>(Sensor::LINE_FOLLOWER));
    m_sensorTypeCombo->addItem("距离传感器", static_cast<int>(Sensor::DISTANCE));
    m_sensorTypeCombo->addItem("颜色传感器", static_cast<int>(Sensor::COLOR));
    m_sensorTypeCombo->addItem("陀螺仪", static_cast<int>(Sensor::GYROSCOPE));
    paramLayout->addWidget(m_sensorTypeCombo, 0, 1);
    
    paramLayout->addWidget(new QLabel("检测范围:"), 1, 0);
    m_sensorRangeSpin = new QDoubleSpinBox();
    m_sensorRangeSpin->setRange(10.0, 200.0);
    m_sensorRangeSpin->setValue(100.0);
    m_sensorRangeSpin->setSingleStep(10.0);
    paramLayout->addWidget(m_sensorRangeSpin, 1, 1);
    
    paramLayout->addWidget(new QLabel("视场角:"), 2, 0);
    m_sensorFovSpin = new QDoubleSpinBox();
    m_sensorFovSpin->setRange(5.0, 180.0);
    m_sensorFovSpin->setValue(30.0);
    m_sensorFovSpin->setSingleStep(5.0);
    paramLayout->addWidget(m_sensorFovSpin, 2, 1);
    
    layout->addWidget(paramGroup);
    
    // 传感器位置
    QGroupBox* posGroup = new QGroupBox("传感器位置");
    QGridLayout* posLayout = new QGridLayout(posGroup);
    
    posLayout->addWidget(new QLabel("X坐标:"), 0, 0);
    m_sensorXSpin = new QDoubleSpinBox();
    m_sensorXSpin->setRange(-50.0, 50.0);
    m_sensorXSpin->setValue(0.0);
    m_sensorXSpin->setSingleStep(1.0);
    posLayout->addWidget(m_sensorXSpin, 0, 1);
    
    posLayout->addWidget(new QLabel("Y坐标:"), 1, 0);
    m_sensorYSpin = new QDoubleSpinBox();
    m_sensorYSpin->setRange(-50.0, 50.0);
    m_sensorYSpin->setValue(0.0);
    m_sensorYSpin->setSingleStep(1.0);
    posLayout->addWidget(m_sensorYSpin, 1, 1);
    
    posLayout->addWidget(new QLabel("角度:"), 2, 0);
    m_sensorAngleSpin = new QDoubleSpinBox();
    m_sensorAngleSpin->setRange(-180.0, 180.0);
    m_sensorAngleSpin->setValue(0.0);
    m_sensorAngleSpin->setSingleStep(5.0);
    posLayout->addWidget(m_sensorAngleSpin, 2, 1);
    
    layout->addWidget(posGroup);
    
    layout->addStretch();
    
    m_tabWidget->addTab(sensorTab, "传感器配置");
    
    // 连接信号
    connect(m_sensorListCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ControlPanel::onSensorSelected);
}

void ControlPanel::setupCodeTab()
{
    QWidget* codeTab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(codeTab);
    
    // 代码编辑器
    QGroupBox* editorGroup = new QGroupBox("控制代码");
    QVBoxLayout* editorLayout = new QVBoxLayout(editorGroup);
    
    m_codeEditor = new QTextEdit();
    m_codeEditor->setPlainText("// 在这里编写小车控制逻辑\n"
                               "// 示例：简单的循线算法\n"
                               "void controlLoop() {\n"
                               "    // 获取传感器数据\n"
                               "    float leftSensor = getSensorValue(0);\n"
                               "    float rightSensor = getSensorValue(1);\n"
                               "    \n"
                               "    // 计算电机速度\n"
                               "    float baseSpeed = 50.0;\n"
                               "    float turnSpeed = (rightSensor - leftSensor) * 30.0;\n"
                               "    \n"
                               "    // 设置电机速度\n"
                               "    setMotorSpeed(baseSpeed - turnSpeed, baseSpeed + turnSpeed);\n"
                               "}");
    m_codeEditor->setMaximumHeight(300);
    editorLayout->addWidget(m_codeEditor);
    
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    
    QPushButton* compileBtn = new QPushButton("编译");
    QPushButton* runBtn = new QPushButton("运行");
    QPushButton* stopBtn = new QPushButton("停止");
    
    buttonLayout->addWidget(compileBtn);
    buttonLayout->addWidget(runBtn);
    buttonLayout->addWidget(stopBtn);
    
    editorLayout->addLayout(buttonLayout);
    
    layout->addWidget(editorGroup);
    
    // 代码模板
    QGroupBox* templateGroup = new QGroupBox("代码模板");
    QVBoxLayout* templateLayout = new QVBoxLayout(templateGroup);
    
    QPushButton* lineFollowBtn = new QPushButton("循线算法模板");
    QPushButton* obstacleAvoidBtn = new QPushButton("避障算法模板");
    QPushButton* parkingBtn = new QPushButton("停车算法模板");
    
    templateLayout->addWidget(lineFollowBtn);
    templateLayout->addWidget(obstacleAvoidBtn);
    templateLayout->addWidget(parkingBtn);
    
    layout->addWidget(templateGroup);
    
    layout->addStretch();
    
    m_tabWidget->addTab(codeTab, "控制代码");
    
    // 连接信号
    connect(compileBtn, &QPushButton::clicked, this, &ControlPanel::onCompileCode);
    connect(runBtn, &QPushButton::clicked, this, &ControlPanel::onRunCode);
    connect(stopBtn, &QPushButton::clicked, this, &ControlPanel::onStopCode);
    connect(lineFollowBtn, &QPushButton::clicked, this, &ControlPanel::onLoadLineFollowTemplate);
    connect(obstacleAvoidBtn, &QPushButton::clicked, this, &ControlPanel::onLoadObstacleAvoidTemplate);
    connect(parkingBtn, &QPushButton::clicked, this, &ControlPanel::onLoadParkingTemplate);
}

void ControlPanel::updateCarControls()
{
    if (!m_car) return;
    
    // 更新小车参数显示
    m_carWidthSpin->setValue(m_car->getWidth());
    m_carHeightSpin->setValue(m_car->getHeight());
    m_wheelbaseSpin->setValue(m_car->getWheelbase());
    
    // 更新传感器列表
    m_sensorListCombo->clear();
    const auto& sensors = m_car->getSensors();
    for (int i = 0; i < sensors.size(); ++i) {
        m_sensorListCombo->addItem(QString("传感器 %1").arg(i + 1));
    }
}

void ControlPanel::updateRoadControls()
{
    if (!m_road) return;
    
    m_roadWidthSpin->setValue(m_road->getWidth());
}

void ControlPanel::onStartSimulation()
{
    emit startSimulation();
}

void ControlPanel::onPauseSimulation()
{
    emit pauseSimulation();
}

void ControlPanel::onStopSimulation()
{
    emit stopSimulation();
}

void ControlPanel::onResetSimulation()
{
    emit resetSimulation();
}

void ControlPanel::onMotorControlChanged()
{
    if (!m_car) return;
    
    int leftSpeed = m_leftMotorSlider->value();
    int rightSpeed = m_rightMotorSlider->value();
    
    m_leftMotorLabel->setText(QString::number(leftSpeed));
    m_rightMotorLabel->setText(QString::number(rightSpeed));
    
    m_car->setMotorSpeeds(leftSpeed, rightSpeed);
}

void ControlPanel::onStopMotors()
{
    if (!m_car) return;
    
    m_car->stop();
    m_leftMotorSlider->setValue(0);
    m_rightMotorSlider->setValue(0);
    m_leftMotorLabel->setText("0");
    m_rightMotorLabel->setText("0");
}

void ControlPanel::onRoadTypeChanged()
{
    if (!m_road) return;
    
    int index = m_roadTypeCombo->currentData().toInt();
    Road::RoadType type = static_cast<Road::RoadType>(index);
    
    switch (type) {
    case Road::STRAIGHT:
        m_road->createStraightRoad(QPointF(-200, 0), QPointF(200, 0), m_roadWidthSpin->value());
        break;
    case Road::CURVE:
        m_road->createSShapeRoad(QPointF(-200, 0), QPointF(200, 0), m_roadWidthSpin->value(), 50.0f);
        break;
    case Road::INTERSECTION:
        m_road->createRectangularTrack(QPointF(0, 0), 300.0f, 200.0f, m_roadWidthSpin->value());
        break;
    }
}

void ControlPanel::onAddObstacle()
{
    if (!m_road) return;
    
    // 在随机位置添加障碍物
    float x = (QRandomGenerator::global()->bounded(200) - 100);
    float y = (QRandomGenerator::global()->bounded(100) - 50);
    m_road->addObstacle(QPointF(x, y), 10.0f, Qt::red);
}

void ControlPanel::onClearObstacles()
{
    if (!m_road) return;
    
    m_road->clearObstacles();
}

void ControlPanel::onSensorSelected()
{
    // TODO: 更新传感器参数显示
}

void ControlPanel::onCompileCode()
{
    // TODO: 实现代码编译
}

void ControlPanel::onRunCode()
{
    // TODO: 实现代码运行
}

void ControlPanel::onStopCode()
{
    // TODO: 实现代码停止
}

void ControlPanel::onLoadLineFollowTemplate()
{
    m_codeEditor->setPlainText("// 循线算法模板\n"
                               "void controlLoop() {\n"
                               "    // 获取左右传感器\n"
                               "    float leftSensor = getSensorValue(0);\n"
                               "    float rightSensor = getSensorValue(1);\n"
                               "    \n"
                               "    // 计算偏差\n"
                               "    float error = rightSensor - leftSensor;\n"
                               "    \n"
                               "    // PID控制\n"
                               "    static float lastError = 0;\n"
                               "    static float integral = 0;\n"
                               "    \n"
                               "    float kp = 0.5;\n"
                               "    float ki = 0.01;\n"
                               "    float kd = 0.1;\n"
                               "    \n"
                               "    integral += error;\n"
                               "    float derivative = error - lastError;\n"
                               "    \n"
                               "    float correction = kp * error + ki * integral + kd * derivative;\n"
                               "    \n"
                               "    // 设置电机速度\n"
                               "    float baseSpeed = 50.0;\n"
                               "    setMotorSpeed(baseSpeed - correction, baseSpeed + correction);\n"
                               "    \n"
                               "    lastError = error;\n"
                               "}");
}

void ControlPanel::onLoadObstacleAvoidTemplate()
{
    m_codeEditor->setPlainText("// 避障算法模板\n"
                               "void controlLoop() {\n"
                               "    // 获取距离传感器\n"
                               "    float frontDistance = getSensorValue(3);\n"
                               "    \n"
                               "    if (frontDistance > 0.3) {\n"
                               "        // 前方有障碍物，转向避让\n"
                               "        setMotorSpeed(-30.0, 30.0);\n"
                               "    } else {\n"
                               "        // 前方无障碍物，前进\n"
                               "        setMotorSpeed(50.0, 50.0);\n"
                               "    }\n"
                               "}");
}

void ControlPanel::onLoadParkingTemplate()
{
    m_codeEditor->setPlainText("// 停车算法模板\n"
                               "void controlLoop() {\n"
                               "    // 获取传感器数据\n"
                               "    float leftSensor = getSensorValue(0);\n"
                               "    float rightSensor = getSensorValue(1);\n"
                               "    float frontDistance = getSensorValue(3);\n"
                               "    \n"
                               "    // 检测停车位\n"
                               "    if (leftSensor < 0.1 && rightSensor < 0.1) {\n"
                               "        // 检测到停车位，停车\n"
                               "        setMotorSpeed(0.0, 0.0);\n"
                               "    } else {\n"
                               "        // 继续寻找停车位\n"
                               "        setMotorSpeed(30.0, 30.0);\n"
                               "    }\n"
                               "}");
}

// 添加缺失的槽函数实现
void ControlPanel::onMotorSpeedChanged()
{
    // 电机速度变化处理
}

void ControlPanel::onCarPositionChanged()
{
    // 小车位置变化处理
}

void ControlPanel::onCarRotationChanged()
{
    // 小车旋转变化处理
}

void ControlPanel::onRoadWidthChanged()
{
    // 道路宽度变化处理
}

void ControlPanel::onCreateRoadClicked()
{
    // 创建道路点击处理
}

void ControlPanel::onSensorConfigChanged()
{
    // 传感器配置变化处理
}

void ControlPanel::onAddSensorClicked()
{
    // 添加传感器点击处理
}

void ControlPanel::onRemoveSensorClicked()
{
    // 移除传感器点击处理
}

void ControlPanel::onStartClicked()
{
    // 开始点击处理
    emit startSimulation();
}

void ControlPanel::onResetClicked()
{
    // 重置点击处理
    emit resetSimulation();
}

void ControlPanel::onSpeedChanged()
{
    // 速度变化处理
}

void ControlPanel::onRenderOptionChanged()
{
    // 渲染选项变化处理
}
