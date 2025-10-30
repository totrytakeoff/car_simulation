#include "datadisplay.h"
#include "car.h"
#include "road.h"
#include <QApplication>
#include <QDateTime>
#include <QHeaderView>
#include <QFileDialog>
#include <QTextStream>

DataDisplay::DataDisplay(QWidget *parent)
    : QWidget(parent)
    , m_car(nullptr)
    , m_road(nullptr)
    , m_updateTimer(new QTimer(this))
    , m_updateInterval(100) // 100ms更新间隔
    , m_frameCount(0)
    , m_lastFpsUpdate(0)
{
    setupUI();
    
    // 连接定时器
    connect(m_updateTimer, &QTimer::timeout, this, &DataDisplay::updateData);
    
    // 启动更新定时器
    m_updateTimer->start(m_updateInterval);
    
    addLogMessage("数据显示组件初始化完成");
}

DataDisplay::~DataDisplay()
{
    if (m_updateTimer->isActive()) {
        m_updateTimer->stop();
    }
}

void DataDisplay::setCar(Car* car)
{
    if (m_car) {
        disconnect(m_car, nullptr, this, nullptr);
    }
    
    m_car = car;
    
    if (m_car) {
        connect(m_car, &Car::positionChanged, this, &DataDisplay::onCarDataChanged);
        connect(m_car, &Car::rotationChanged, this, &DataDisplay::onCarDataChanged);
        connect(m_car, &Car::speedChanged, this, &DataDisplay::onCarDataChanged);
        addLogMessage("小车数据源已连接");
    }
}

void DataDisplay::setRoad(Road* road)
{
    m_road = road;
    if (m_road) {
        addLogMessage("道路数据源已连接");
    }
}

void DataDisplay::setUpdateInterval(int interval)
{
    m_updateInterval = interval;
    if (m_updateTimer->isActive()) {
        m_updateTimer->setInterval(m_updateInterval);
    }
}

void DataDisplay::startUpdating()
{
    if (!m_updateTimer->isActive()) {
        m_updateTimer->start(m_updateInterval);
        addLogMessage("开始数据更新");
    }
}

void DataDisplay::stopUpdating()
{
    if (m_updateTimer->isActive()) {
        m_updateTimer->stop();
        addLogMessage("停止数据更新");
    }
}

void DataDisplay::clearData()
{
    m_logTextEdit->clear();
    m_frameCount = 0;
    m_lastFpsUpdate = 0;
    addLogMessage("数据已清除");
}

void DataDisplay::updateData()
{
    updateCarData();
    updateSensorData();
    updateSystemData();
    
    m_frameCount++;
    emit dataUpdated();
}

void DataDisplay::onCarDataChanged()
{
    updateCarData();
}

void DataDisplay::onSensorDataChanged()
{
    updateSensorData();
}

void DataDisplay::setupUI()
{
    m_mainLayout = new QVBoxLayout(this);
    
    // 创建小车数据组
    m_carDataGroup = new QGroupBox("小车数据", this);
    QVBoxLayout* carLayout = new QVBoxLayout(m_carDataGroup);
    
    m_positionLabel = new QLabel("位置: X=0.00, Y=0.00", this);
    m_rotationLabel = new QLabel("旋转角度: 0.00°", this);
    m_speedLabel = new QLabel("速度: 0.00 m/s", this);
    m_leftMotorLabel = new QLabel("左电机: 0.00", this);
    m_rightMotorLabel = new QLabel("右电机: 0.00", this);
    
    carLayout->addWidget(m_positionLabel);
    carLayout->addWidget(m_rotationLabel);
    carLayout->addWidget(m_speedLabel);
    carLayout->addWidget(m_leftMotorLabel);
    carLayout->addWidget(m_rightMotorLabel);
    
    // 创建传感器数据组
    m_sensorDataGroup = new QGroupBox("传感器数据", this);
    QVBoxLayout* sensorLayout = new QVBoxLayout(m_sensorDataGroup);
    
    m_sensorTable = new QTableWidget(10, 3, this); // 10个传感器（8路灰度+距离+陀螺仪），3列
    m_sensorTable->setHorizontalHeaderLabels({"传感器", "值", "状态"});
    m_sensorTable->horizontalHeader()->setStretchLastSection(true);
    m_sensorTable->setMaximumHeight(250);
    
    formatSensorTable();
    sensorLayout->addWidget(m_sensorTable);
    
    // 创建系统数据组
    m_systemDataGroup = new QGroupBox("系统数据", this);
    QVBoxLayout* systemLayout = new QVBoxLayout(m_systemDataGroup);
    
    m_timeLabel = new QLabel("当前时间: --:--:--", this);
    m_fpsLabel = new QLabel("FPS: 0", this);
    m_simulationTimeLabel = new QLabel("仿真时间: 0.00s", this);
    
    systemLayout->addWidget(m_timeLabel);
    systemLayout->addWidget(m_fpsLabel);
    systemLayout->addWidget(m_simulationTimeLabel);
    
    // 创建日志组
    m_logGroup = new QGroupBox("系统日志", this);
    QVBoxLayout* logLayout = new QVBoxLayout(m_logGroup);
    
    m_logTextEdit = new QTextEdit(this);
    m_logTextEdit->setMaximumHeight(200);
    m_logTextEdit->setReadOnly(true);
    
    QHBoxLayout* logButtonLayout = new QHBoxLayout();
    m_clearLogBtn = new QPushButton("清除日志", this);
    m_saveLogBtn = new QPushButton("保存日志", this);
    
    logButtonLayout->addWidget(m_clearLogBtn);
    logButtonLayout->addWidget(m_saveLogBtn);
    logButtonLayout->addStretch();
    
    logLayout->addWidget(m_logTextEdit);
    logLayout->addLayout(logButtonLayout);
    
    // 添加到主布局
    m_mainLayout->addWidget(m_carDataGroup);
    m_mainLayout->addWidget(m_sensorDataGroup);
    m_mainLayout->addWidget(m_systemDataGroup);
    m_mainLayout->addWidget(m_logGroup);
    m_mainLayout->addStretch();
    
    // 连接按钮信号
    connect(m_clearLogBtn, &QPushButton::clicked, this, &DataDisplay::clearData);
    connect(m_saveLogBtn, &QPushButton::clicked, [this]() {
        QString fileName = QFileDialog::getSaveFileName(this, "保存日志", "", "文本文件 (*.txt)");
        if (!fileName.isEmpty()) {
            QFile file(fileName);
            if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
                QTextStream out(&file);
                out << m_logTextEdit->toPlainText();
                addLogMessage("日志已保存到: " + fileName);
            }
        }
    });
}

void DataDisplay::updateCarData()
{
    if (!m_car) return;
    
    // 更新位置
    QPointF pos = m_car->getPosition();
    m_positionLabel->setText(QString("位置: X=%1, Y=%2")
                             .arg(pos.x(), 0, 'f', 2)
                             .arg(pos.y(), 0, 'f', 2));
    
    // 更新旋转角度
    m_rotationLabel->setText(QString("旋转角度: %1°")
                            .arg(m_car->getRotation(), 0, 'f', 2));
    
    // 更新速度
    m_speedLabel->setText(QString("速度: %1 m/s")
                         .arg(m_car->getSpeed(), 0, 'f', 2));
    
    // 更新电机数据
    m_leftMotorLabel->setText(QString("左电机: %1")
                             .arg(m_car->getLeftMotor()->getSpeed(), 0, 'f', 2));
    m_rightMotorLabel->setText(QString("右电机: %1")
                              .arg(m_car->getRightMotor()->getSpeed(), 0, 'f', 2));
}

void DataDisplay::updateSensorData()
{
    if (!m_car) return;
    
    const auto& sensors = m_car->getSensors();
    for (int i = 0; i < sensors.size() && i < 10; ++i) {
        double value = sensors[i]->getValue();
        bool isActive = sensors[i]->isActive();
        QString status = isActive ? "激活" : "未激活";
        QString sensorName;
        
        // 根据传感器类型设置名称
        if (i < 8) {
            sensorName = QString("灰度%1").arg(i + 1);
        } else if (i == 8) {
            sensorName = "距离";
        } else if (i == 9) {
            sensorName = "陀螺仪";
        } else {
            sensorName = QString("传感器%1").arg(i + 1);
        }
        
        m_sensorTable->setItem(i, 0, new QTableWidgetItem(sensorName));
        m_sensorTable->setItem(i, 1, new QTableWidgetItem(QString::number(value, 'f', 3)));
        m_sensorTable->setItem(i, 2, new QTableWidgetItem(status));
        
        // 根据状态设置颜色
        if (isActive) {
            m_sensorTable->item(i, 2)->setBackground(QColor(200, 255, 200));
        } else {
            m_sensorTable->item(i, 2)->setBackground(QColor(255, 200, 200));
        }
        
        // 对于灰度传感器，根据值设置背景色（值越高颜色越深）
        if (i < 8) {
            int grayValue = static_cast<int>(value * 255);
            m_sensorTable->item(i, 1)->setBackground(QColor(255 - grayValue, 255 - grayValue, 255 - grayValue));
        }
    }
}

void DataDisplay::updateSystemData()
{
    // 更新当前时间
    QDateTime currentTime = QDateTime::currentDateTime();
    m_timeLabel->setText("当前时间: " + currentTime.toString("hh:mm:ss"));
    
    // 更新FPS（每秒更新一次）
    static QTime lastTime = QTime::currentTime();
    QTime currentTime2 = QTime::currentTime();
    
    if (lastTime.secsTo(currentTime2) >= 1) {
        m_fpsLabel->setText(QString("FPS: %1").arg(m_frameCount));
        m_frameCount = 0;
        lastTime = currentTime2;
    }
    
    // 更新仿真时间
    // TODO: 添加仿真时间跟踪功能
    static double simulationTime = 0.0;
    simulationTime += 0.1; // 假设100ms更新间隔
    m_simulationTimeLabel->setText(QString("仿真时间: %1s").arg(simulationTime, 0, 'f', 2));
}

void DataDisplay::addLogMessage(const QString& message, const QString& type)
{
    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss");
    QString logEntry = QString("[%1] [%2] %3")
                       .arg(timestamp)
                       .arg(type)
                       .arg(message);
    
    m_logTextEdit->append(logEntry);
    
    // 限制日志条数
    QStringList lines = m_logTextEdit->toPlainText().split('\n');
    if (lines.size() > MAX_LOG_MESSAGES) {
        lines = lines.mid(lines.size() - MAX_LOG_MESSAGES);
        m_logTextEdit->setPlainText(lines.join('\n'));
    }
    
    // 滚动到底部
    QTextCursor cursor = m_logTextEdit->textCursor();
    cursor.movePosition(QTextCursor::End);
    m_logTextEdit->setTextCursor(cursor);
}

void DataDisplay::formatSensorTable()
{
    // 设置传感器表格的初始内容
    for (int i = 0; i < 10; ++i) {
        QString sensorName;
        if (i < 8) {
            sensorName = QString("灰度%1").arg(i + 1);
        } else if (i == 8) {
            sensorName = "距离";
        } else if (i == 9) {
            sensorName = "陀螺仪";
        } else {
            sensorName = QString("传感器%1").arg(i + 1);
        }
        
        m_sensorTable->setItem(i, 0, new QTableWidgetItem(sensorName));
        m_sensorTable->setItem(i, 1, new QTableWidgetItem("0.000"));
        m_sensorTable->setItem(i, 2, new QTableWidgetItem("离线"));
        
        // 设置居中对齐
        m_sensorTable->item(i, 0)->setTextAlignment(Qt::AlignCenter);
        m_sensorTable->item(i, 1)->setTextAlignment(Qt::AlignCenter);
        m_sensorTable->item(i, 2)->setTextAlignment(Qt::AlignCenter);
    }
    
    // 设置列宽
    m_sensorTable->setColumnWidth(0, 80);
    m_sensorTable->setColumnWidth(1, 60);
}
