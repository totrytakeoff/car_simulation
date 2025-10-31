#include "controlpanel.h"
#include "car.h"
#include "road.h"
#include "openglwidget.h"
#include "controlalgorithm.h"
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
    , m_glWidget(nullptr)
    , m_controlAlgorithm(nullptr)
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

void ControlPanel::setOpenGLWidget(OpenGLWidget* glWidget)
{
    m_glWidget = glWidget;
    
    // 同步显示选项状态
    if (m_glWidget) {
        m_showGridCheck->setChecked(m_glWidget->getShowGrid());
        m_showSensorsCheck->setChecked(m_glWidget->getShowSensors());
        m_showSensorRaysCheck->setChecked(m_glWidget->getShowSensorRays());
        m_showCoordinatesCheck->setChecked(m_glWidget->getShowCoordinates());
    }
}

void ControlPanel::setControlAlgorithm(ControlAlgorithm* algorithm)
{
    m_controlAlgorithm = algorithm;
    
    // 同步PID参数显示
    if (m_controlAlgorithm) {
        const PIDParams& params = m_controlAlgorithm->getPIDParams();
        m_kpSpin->blockSignals(true);
        m_kiSpin->blockSignals(true);
        m_kdSpin->blockSignals(true);
        m_maxIntegralSpin->blockSignals(true);
        m_maxOutputSpin->blockSignals(true);
        
        m_kpSpin->setValue(params.kp);
        m_kiSpin->setValue(params.ki);
        m_kdSpin->setValue(params.kd);
        m_maxIntegralSpin->setValue(params.maxIntegral);
        m_maxOutputSpin->setValue(params.maxOutput);
        
        m_kpSpin->blockSignals(false);
        m_kiSpin->blockSignals(false);
        m_kdSpin->blockSignals(false);
        m_maxIntegralSpin->blockSignals(false);
        m_maxOutputSpin->blockSignals(false);
        
        // 同步基础速度显示
        float baseSpeed = m_controlAlgorithm->getBaseSpeed();
        m_baseSpeedSpin->blockSignals(true);
        m_baseSpeedSlider->blockSignals(true);
        
        m_baseSpeedSpin->setValue(baseSpeed);
        m_baseSpeedSlider->setValue(static_cast<int>(baseSpeed));
        
        m_baseSpeedSpin->blockSignals(false);
        m_baseSpeedSlider->blockSignals(false);
    }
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
    
    // 小车控制标签页（原代码编辑标签页，调整到第3位）
    setupCodeTab();
    
    // 道路设置标签页
    setupRoadTab();
    
    // 传感器配置标签页
    setupSensorTab();
    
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
    m_3DModeCheck = new QCheckBox("3D模式");
    m_3DModeCheck->setToolTip("切换到三维渲染模式");
    
    displayLayout->addWidget(m_showGridCheck);
    displayLayout->addWidget(m_showSensorsCheck);
    displayLayout->addWidget(m_showSensorRaysCheck);
    displayLayout->addWidget(m_showCoordinatesCheck);
    displayLayout->addWidget(new QLabel(""));  // 分隔线
    displayLayout->addWidget(m_3DModeCheck);
    
    layout->addWidget(displayGroup);
    
    layout->addStretch();
    
    m_tabWidget->addTab(simTab, "仿真控制");
    
    // 连接信号
    connect(m_startBtn, &QPushButton::clicked, this, &ControlPanel::onStartClicked);
    connect(m_pauseBtn, &QPushButton::clicked, this, &ControlPanel::onPauseSimulation);
    connect(m_stopBtn, &QPushButton::clicked, this, &ControlPanel::onStopSimulation);
    connect(m_resetBtn, &QPushButton::clicked, this, &ControlPanel::onResetClicked);
    
    // 连接显示选项信号
    connect(m_showGridCheck, &QCheckBox::toggled, this, &ControlPanel::onRenderOptionChanged);
    connect(m_showSensorsCheck, &QCheckBox::toggled, this, &ControlPanel::onRenderOptionChanged);
    connect(m_showSensorRaysCheck, &QCheckBox::toggled, this, &ControlPanel::onRenderOptionChanged);
    connect(m_showCoordinatesCheck, &QCheckBox::toggled, this, &ControlPanel::onRenderOptionChanged);
    connect(m_3DModeCheck, &QCheckBox::toggled, this, &ControlPanel::onRenderOptionChanged);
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
    
    QHBoxLayout* applyLayout = new QHBoxLayout();
    QPushButton* applyMotorsBtn = new QPushButton("应用电机");
    QPushButton* stopMotorsBtn = new QPushButton("停止电机");
    applyLayout->addWidget(applyMotorsBtn);
    applyLayout->addWidget(stopMotorsBtn);
    manualLayout->addLayout(applyLayout);
    
    layout->addWidget(manualGroup);
    
    // 小车位置和角度调整
    QGroupBox* positionGroup = new QGroupBox("位置和角度");
    QGridLayout* posLayout = new QGridLayout(positionGroup);
    
    posLayout->addWidget(new QLabel("X坐标:"), 0, 0);
    m_carPosXSpin = new QDoubleSpinBox();
    m_carPosXSpin->setRange(-1000.0, 1000.0);
    m_carPosXSpin->setValue(0.0);
    m_carPosXSpin->setSingleStep(1.0);
    posLayout->addWidget(m_carPosXSpin, 0, 1);
    
    posLayout->addWidget(new QLabel("Y坐标:"), 1, 0);
    m_carPosYSpin = new QDoubleSpinBox();
    m_carPosYSpin->setRange(-1000.0, 1000.0);
    m_carPosYSpin->setValue(0.0);
    m_carPosYSpin->setSingleStep(1.0);
    posLayout->addWidget(m_carPosYSpin, 1, 1);
    
    posLayout->addWidget(new QLabel("角度(度):"), 2, 0);
    m_carRotationSpin = new QDoubleSpinBox();
    m_carRotationSpin->setRange(0.0, 360.0);
    m_carRotationSpin->setValue(0.0);
    m_carRotationSpin->setSingleStep(1.0);
    m_carRotationSpin->setDecimals(1);
    m_carRotationSpin->setToolTip("小车朝向角度（0度=向右，90度=向上）");
    posLayout->addWidget(m_carRotationSpin, 2, 1);
    
    // 角度滑块（0-360度）
    m_carRotationSlider = new QSlider(Qt::Horizontal);
    m_carRotationSlider->setRange(0, 360);
    m_carRotationSlider->setValue(0);
    m_carRotationSlider->setTickPosition(QSlider::TicksBelow);
    m_carRotationSlider->setTickInterval(45); // 每45度一个刻度
    m_carRotationSlider->setToolTip("拖动调节角度（0-360度）");
    posLayout->addWidget(m_carRotationSlider, 3, 0, 1, 2);
    
    QHBoxLayout* posButtonLayout = new QHBoxLayout();
    QPushButton* applyPosBtn = new QPushButton("应用位置");
    QPushButton* resetPosBtn = new QPushButton("重置到起点");
    posButtonLayout->addWidget(applyPosBtn);
    posButtonLayout->addWidget(resetPosBtn);
    posLayout->addLayout(posButtonLayout, 4, 0, 1, 2);
    
    // 添加提示信息
    QLabel* tipLabel = new QLabel("💡 提示：点击小车选中，方向键移动，Q/E旋转，拖动滑块调角度");
    tipLabel->setStyleSheet("QLabel { color: #666; font-size: 11px; }");
    tipLabel->setWordWrap(true);
    posLayout->addWidget(tipLabel, 5, 0, 1, 2);
    
    layout->addWidget(positionGroup);
    
    layout->addStretch();
    
    m_tabWidget->addTab(carTab, "小车参数");
    
    // 连接位置和角度信号
    connect(applyPosBtn, &QPushButton::clicked, this, &ControlPanel::onCarPositionChanged);
    connect(resetPosBtn, &QPushButton::clicked, this, &ControlPanel::onResetClicked);
    
    // 旋转滑块与数值框联动
    connect(m_carRotationSlider, &QSlider::valueChanged, [this](int value) {
        m_carRotationSpin->blockSignals(true);
        m_carRotationSpin->setValue(value);
        m_carRotationSpin->blockSignals(false);
        
        if (m_car) {
            // 将角度转换为弧度
            float radians = qDegreesToRadians(static_cast<float>(value));
            m_car->setRotation(radians);
            if (m_glWidget) {
                m_glWidget->update();
            }
        }
    });
    
    connect(m_carRotationSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this](double value) {
        m_carRotationSlider->blockSignals(true);
        m_carRotationSlider->setValue(static_cast<int>(value));
        m_carRotationSlider->blockSignals(false);
        
        if (m_car) {
            // 将角度转换为弧度
            float radians = qDegreesToRadians(static_cast<float>(value));
            m_car->setRotation(radians);
            if (m_glWidget) {
                m_glWidget->update();
            }
        }
    });
    
    // 连接信号
    connect(m_leftMotorSlider, &QSlider::valueChanged, this, &ControlPanel::onMotorControlChanged);
    connect(m_rightMotorSlider, &QSlider::valueChanged, this, &ControlPanel::onMotorControlChanged);
    connect(applyMotorsBtn, &QPushButton::clicked, this, &ControlPanel::onApplyMotors);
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
    // 基础赛道
    m_roadTypeCombo->addItem("直线赛道", static_cast<int>(Road::STRAIGHT));
    m_roadTypeCombo->addItem("S形弯道", static_cast<int>(Road::CURVE));
    m_roadTypeCombo->addItem("矩形跑道", static_cast<int>(Road::INTERSECTION));
    // 新增赛道
    m_roadTypeCombo->addItem("直角弯道（90度）", 100);
    m_roadTypeCombo->addItem("操场赛道（完整闭环）", 101);
    m_roadTypeCombo->addItem("锐角弯道（60度）", 102);
    m_roadTypeCombo->addItem("连续S弯（3个）", 103);
    m_roadTypeCombo->addItem("椭圆赛道", 104);
    m_roadTypeCombo->addItem("综合赛道", 105);
    m_roadTypeCombo->addItem("之字形赛道", 106);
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
    
    // PID参数调参
    QGroupBox* pidGroup = new QGroupBox("PID参数调参");
    QGridLayout* pidLayout = new QGridLayout(pidGroup);
    
    pidLayout->addWidget(new QLabel("Kp (比例):"), 0, 0);
    m_kpSpin = new QDoubleSpinBox();
    m_kpSpin->setRange(0.0, 20.0);
    m_kpSpin->setValue(8.0);  // 默认值：8.0
    m_kpSpin->setSingleStep(0.5);
    m_kpSpin->setDecimals(2);
    m_kpSpin->setToolTip("比例增益：控制响应速度（推荐5-10）");
    pidLayout->addWidget(m_kpSpin, 0, 1);
    
    pidLayout->addWidget(new QLabel("Ki (积分):"), 1, 0);
    m_kiSpin = new QDoubleSpinBox();
    m_kiSpin->setRange(0.0, 1.0);
    m_kiSpin->setValue(0.05);  // 默认值：0.05
    m_kiSpin->setSingleStep(0.01);
    m_kiSpin->setDecimals(3);
    m_kiSpin->setToolTip("积分增益：消除稳态误差（推荐0.03-0.1）");
    pidLayout->addWidget(m_kiSpin, 1, 1);
    
    pidLayout->addWidget(new QLabel("Kd (微分):"), 2, 0);
    m_kdSpin = new QDoubleSpinBox();
    m_kdSpin->setRange(0.0, 10.0);
    m_kdSpin->setValue(2.0);  // 默认值：2.0
    m_kdSpin->setSingleStep(0.5);
    m_kdSpin->setDecimals(2);
    m_kdSpin->setToolTip("微分增益：抑制超调（推荐1-4）");
    pidLayout->addWidget(m_kdSpin, 2, 1);
    
    pidLayout->addWidget(new QLabel("积分限幅:"), 3, 0);
    m_maxIntegralSpin = new QDoubleSpinBox();
    m_maxIntegralSpin->setRange(0.0, 1000.0);
    m_maxIntegralSpin->setValue(50.0);  // 默认值：50.0
    m_maxIntegralSpin->setSingleStep(10.0);
    m_maxIntegralSpin->setToolTip("积分限幅：防止积分饱和");
    pidLayout->addWidget(m_maxIntegralSpin, 3, 1);
    
    pidLayout->addWidget(new QLabel("输出限幅:"), 4, 0);
    m_maxOutputSpin = new QDoubleSpinBox();
    m_maxOutputSpin->setRange(0.0, 200.0);
    m_maxOutputSpin->setValue(100.0);  // 默认值：100.0
    m_maxOutputSpin->setSingleStep(10.0);
    m_maxOutputSpin->setToolTip("输出限幅：限制最大修正量");
    pidLayout->addWidget(m_maxOutputSpin, 4, 1);
    
    QHBoxLayout* pidButtonLayout = new QHBoxLayout();
    QPushButton* applyPidBtn = new QPushButton("应用PID参数");
    QPushButton* resetPidBtn = new QPushButton("重置到默认值");
    applyPidBtn->setToolTip("将当前参数应用到控制算法");
    resetPidBtn->setToolTip("重置为推荐的默认参数");
    pidButtonLayout->addWidget(applyPidBtn);
    pidButtonLayout->addWidget(resetPidBtn);
    pidLayout->addLayout(pidButtonLayout, 5, 0, 1, 2);
    
    // 添加说明标签
    QLabel* pidHintLabel = new QLabel("💡 调参建议：先调Kp，再调Kd，最后调Ki");
    pidHintLabel->setStyleSheet("QLabel { color: #666; font-size: 11px; }");
    pidHintLabel->setWordWrap(true);
    pidLayout->addWidget(pidHintLabel, 6, 0, 1, 2);
    
    layout->addWidget(pidGroup);
    
    // 基础速度设置
    QGroupBox* speedGroup = new QGroupBox("基础速度设置");
    QGridLayout* speedLayout = new QGridLayout(speedGroup);
    
    speedLayout->addWidget(new QLabel("基础速度:"), 0, 0);
    m_baseSpeedSpin = new QDoubleSpinBox();
    m_baseSpeedSpin->setRange(0.0, 500.0);  // 扩大到0-500！
    m_baseSpeedSpin->setValue(40.0);  // 默认40
    m_baseSpeedSpin->setSingleStep(10.0);  // 步长改为10
    m_baseSpeedSpin->setDecimals(0);  // 整数显示
    m_baseSpeedSpin->setSuffix(" %");
    m_baseSpeedSpin->setToolTip("设置循线时的基础速度（0-500，挑战极限！）");
    speedLayout->addWidget(m_baseSpeedSpin, 0, 1);
    
    // 速度滑块
    m_baseSpeedSlider = new QSlider(Qt::Horizontal);
    m_baseSpeedSlider->setRange(0, 500);  // 扩大到0-500！
    m_baseSpeedSlider->setValue(40);
    m_baseSpeedSlider->setTickPosition(QSlider::TicksBelow);
    m_baseSpeedSlider->setTickInterval(50);  // 调整刻度间隔为50
    m_baseSpeedSlider->setToolTip("拖动调节速度（0-500，挑战极限！）");
    speedLayout->addWidget(m_baseSpeedSlider, 1, 0, 1, 2);
    
    QHBoxLayout* speedButtonLayout = new QHBoxLayout();
    QPushButton* applySpeedBtn = new QPushButton("应用速度");
    QPushButton* resetSpeedBtn = new QPushButton("重置速度");
    applySpeedBtn->setToolTip("将当前速度应用到控制算法");
    resetSpeedBtn->setToolTip("重置为默认速度40");
    speedButtonLayout->addWidget(applySpeedBtn);
    speedButtonLayout->addWidget(resetSpeedBtn);
    speedLayout->addLayout(speedButtonLayout, 2, 0, 1, 2);
    
    // 速度说明
    QLabel* speedHintLabel = new QLabel(
        "💡 说明：基础速度范围0-500 🚀\n"
        "   • 常规：40-80 | 高速：100-200\n"
        "   • 超高速：200-350 ⚡ | 极限：350-500 💥\n"
        "   • 转弯自动减速62.5%-87.5%\n"
        "   • 速度越高PID越难控制，需调高Kp/Kd");
    speedHintLabel->setStyleSheet("QLabel { color: #666; font-size: 11px; }");
    speedHintLabel->setWordWrap(true);
    speedLayout->addWidget(speedHintLabel, 3, 0, 1, 2);
    
    layout->addWidget(speedGroup);
    
    // 连接速度滑块和输入框
    connect(m_baseSpeedSlider, &QSlider::valueChanged, [this](int value) {
        m_baseSpeedSpin->setValue(value);
    });
    connect(m_baseSpeedSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), [this](double value) {
        m_baseSpeedSlider->setValue(static_cast<int>(value));
    });
    
    // 连接速度按钮
    connect(applySpeedBtn, &QPushButton::clicked, this, &ControlPanel::onApplyBaseSpeed);
    connect(resetSpeedBtn, &QPushButton::clicked, this, &ControlPanel::onResetBaseSpeed);
    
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
    
    m_tabWidget->addTab(codeTab, "小车控制");
    
    // 连接信号
    connect(compileBtn, &QPushButton::clicked, this, &ControlPanel::onCompileCode);
    connect(runBtn, &QPushButton::clicked, this, &ControlPanel::onRunCode);
    connect(stopBtn, &QPushButton::clicked, this, &ControlPanel::onStopCode);
    connect(lineFollowBtn, &QPushButton::clicked, this, &ControlPanel::onLoadLineFollowTemplate);
    connect(obstacleAvoidBtn, &QPushButton::clicked, this, &ControlPanel::onLoadObstacleAvoidTemplate);
    connect(parkingBtn, &QPushButton::clicked, this, &ControlPanel::onLoadParkingTemplate);
    
    // 连接PID参数按钮
    connect(applyPidBtn, &QPushButton::clicked, this, &ControlPanel::onApplyPID);
    connect(resetPidBtn, &QPushButton::clicked, this, &ControlPanel::onResetPID);
}

void ControlPanel::updateCarControls()
{
    if (!m_car) return;
    
    // 更新小车参数显示
    m_carWidthSpin->setValue(m_car->getWidth());
    m_carHeightSpin->setValue(m_car->getHeight());
    m_wheelbaseSpin->setValue(m_car->getWheelbase());
    
    // 更新位置和角度显示
    QPointF pos = m_car->getPosition();
    m_carPosXSpin->setValue(pos.x());
    m_carPosYSpin->setValue(pos.y());
    
    // 获取弧度并转换为角度
    float rotationRadians = m_car->getRotation();
    float rotationDegrees = qRadiansToDegrees(rotationRadians);
    
    // 归一化到0-360范围
    while (rotationDegrees < 0.0f) rotationDegrees += 360.0f;
    while (rotationDegrees >= 360.0f) rotationDegrees -= 360.0f;
    
    m_carRotationSpin->blockSignals(true);
    m_carRotationSlider->blockSignals(true);
    
    m_carRotationSpin->setValue(rotationDegrees);
    m_carRotationSlider->setValue(static_cast<int>(rotationDegrees));
    
    m_carRotationSpin->blockSignals(false);
    m_carRotationSlider->blockSignals(false);
    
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
    
    // 不立即应用电机速度，只更新显示
    // m_car->setMotorSpeeds(leftSpeed, rightSpeed);
}

void ControlPanel::onApplyMotors()
{
    if (!m_car) return;
    
    int leftSpeed = m_leftMotorSlider->value();
    int rightSpeed = m_rightMotorSlider->value();
    
    // 应用电机速度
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
    float width = m_roadWidthSpin->value();
    
    // 处理新增赛道
    if (index >= 100) {
        switch (index) {
        case 100: // 直角弯道
            m_road->createRightAngleTurn(QPointF(-300, -50), width, true);
            break;
        case 101: // U型弯道
            m_road->createUTurn(QPointF(-300, 0), width, 80.0f, true);
            break;
        case 102: // 锐角弯道
            m_road->createSharpTurn(QPointF(-300, 0), width, 60.0f, true);
            break;
        case 103: // 连续S弯
            m_road->createMultipleSCurve(QPointF(-300, 0), QPointF(300, 0), width, 3);
            break;
        case 104: // 椭圆赛道
            m_road->createOvalTrack(QPointF(0, 0), 400.0f, 250.0f, width);
            break;
        case 105: // 综合赛道
            m_road->createComplexTrack(QPointF(-400, 0), width);
            break;
        case 106: // 之字形赛道
            m_road->createZigzagTrack(QPointF(-300, 0), width, 5, 50.0f);
            break;
        }
        
        // 重置小车位置
        if (m_car) {
            m_car->setPosition(QPointF(-250, 0));
            m_car->setRotation(0);
            m_car->stop();
        }
        
        // 更新视图
        if (m_glWidget) {
            m_glWidget->fitToScreen();
            m_glWidget->update();
        }
        return;
    }
    
    // 处理基础赛道
    Road::RoadType type = static_cast<Road::RoadType>(index);
    switch (type) {
    case Road::STRAIGHT:
        m_road->createStraightRoad(QPointF(-200, 0), QPointF(200, 0), width);
        break;
    case Road::CURVE:
        m_road->createSShapeRoad(QPointF(-200, 0), QPointF(200, 0), width, 50.0f);
        break;
    case Road::INTERSECTION:
        m_road->createRectangularTrack(QPointF(0, 0), 300.0f, 200.0f, width);
        break;
    }
    
    // 重置小车位置
    if (m_car) {
        m_car->setPosition(QPointF(-200, 0));
        m_car->setRotation(0);
        m_car->stop();
    }
    
    // 更新视图
    if (m_glWidget) {
        m_glWidget->fitToScreen();
        m_glWidget->update();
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
    if (!m_car) return;
    
    // 应用位置和角度
    QPointF newPos(m_carPosXSpin->value(), m_carPosYSpin->value());
    float newRotationDegrees = m_carRotationSpin->value();
    
    // 将角度转换为弧度
    float newRotationRadians = qDegreesToRadians(newRotationDegrees);
    
    m_car->setPosition(newPos);
    m_car->setRotation(newRotationRadians);
    
    // 更新OpenGL显示
    if (m_glWidget) {
        m_glWidget->update();
    }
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
    if (!m_glWidget) return;
    
    // 更新OpenGLWidget的显示选项
    m_glWidget->setShowGrid(m_showGridCheck->isChecked());
    m_glWidget->setShowSensors(m_showSensorsCheck->isChecked());
    m_glWidget->setShowSensorRays(m_showSensorRaysCheck->isChecked());
    m_glWidget->setShowCoordinates(m_showCoordinatesCheck->isChecked());
    
    // 切换3D模式
    m_glWidget->set3DMode(m_3DModeCheck->isChecked());
}

void ControlPanel::onApplyPID()
{
    if (!m_controlAlgorithm) {
        qDebug() << "控制算法未设置";
        return;
    }
    
    // 读取用户输入的PID参数
    PIDParams params;
    params.kp = m_kpSpin->value();
    params.ki = m_kiSpin->value();
    params.kd = m_kdSpin->value();
    params.maxIntegral = m_maxIntegralSpin->value();
    params.maxOutput = m_maxOutputSpin->value();
    
    // 应用到控制算法
    m_controlAlgorithm->setPIDParams(params);
    
    qDebug() << QString("PID参数已应用: Kp=%.2f, Ki=%.3f, Kd=%.2f, MaxI=%.1f, MaxO=%.1f")
                .arg(params.kp).arg(params.ki).arg(params.kd)
                .arg(params.maxIntegral).arg(params.maxOutput);
}

void ControlPanel::onResetPID()
{
    // 重置为推荐的默认值
    m_kpSpin->setValue(8.0);
    m_kiSpin->setValue(0.05);
    m_kdSpin->setValue(2.0);
    m_maxIntegralSpin->setValue(50.0);
    m_maxOutputSpin->setValue(100.0);
    
    // 自动应用
    onApplyPID();
    
    qDebug() << "PID参数已重置为默认值";
}

void ControlPanel::onApplyBaseSpeed()
{
    if (!m_controlAlgorithm) {
        qDebug() << "控制算法未设置";
        return;
    }
    
    float speed = m_baseSpeedSpin->value();
    m_controlAlgorithm->setBaseSpeed(speed);
    
    qDebug() << QString("基础速度已应用: %.1f").arg(speed);
}

void ControlPanel::onResetBaseSpeed()
{
    // 重置为默认值40
    m_baseSpeedSpin->setValue(40.0);
    
    // 自动应用
    onApplyBaseSpeed();
    
    qDebug() << "基础速度已重置为默认值40";
}
