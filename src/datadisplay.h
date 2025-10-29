#ifndef DATADISPLAY_H
#define DATADISPLAY_H

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QTextEdit>
#include <QTableWidget>
#include <QTimer>
#include <QPushButton>

class Car;
class Road;

class DataDisplay : public QWidget
{
    Q_OBJECT

public:
    explicit DataDisplay(QWidget *parent = nullptr);
    ~DataDisplay();
    
    // 设置数据源
    void setCar(Car* car);
    void setRoad(Road* road);
    
    // 显示控制
    void setUpdateInterval(int interval);
    void startUpdating();
    void stopUpdating();
    void clearData();

signals:
    void dataUpdated();

private slots:
    void updateData();
    void onCarDataChanged();
    void onSensorDataChanged();

private:
    // 数据源
    Car* m_car;
    Road* m_road;
    
    // 更新定时器
    QTimer* m_updateTimer;
    int m_updateInterval;
    
    // 主布局
    QVBoxLayout* m_mainLayout;
    
    // 实时数据显示
    QGroupBox* m_carDataGroup;
    QLabel* m_positionLabel;
    QLabel* m_rotationLabel;
    QLabel* m_speedLabel;
    QLabel* m_leftMotorLabel;
    QLabel* m_rightMotorLabel;
    
    QGroupBox* m_sensorDataGroup;
    QTableWidget* m_sensorTable;
    
    QGroupBox* m_systemDataGroup;
    QLabel* m_timeLabel;
    QLabel* m_fpsLabel;
    QLabel* m_simulationTimeLabel;
    
    // 日志显示
    QGroupBox* m_logGroup;
    QTextEdit* m_logTextEdit;
    QPushButton* m_clearLogBtn;
    QPushButton* m_saveLogBtn;
    
    // 数据存储
    int m_frameCount;
    int m_lastFpsUpdate;
    
    // 初始化方法
    void setupUI();
    
    // 数据更新方法
    void updateCarData();
    void updateSensorData();
    void updateSystemData();
    
    // 辅助方法
    void addLogMessage(const QString& message, const QString& type = "INFO");
    void formatSensorTable();
    
    // 数据限制
    static const int MAX_LOG_MESSAGES = 1000;
};

#endif // DATADISPLAY_H
