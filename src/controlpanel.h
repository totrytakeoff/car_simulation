#ifndef CONTROLPANEL_H
#define CONTROLPANEL_H

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QSlider>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QCheckBox>
#include <QTabWidget>
#include <QTextEdit>

class Car;
class Road;

class ControlPanel : public QWidget
{
    Q_OBJECT

public:
    explicit ControlPanel(QWidget *parent = nullptr);
    
    // 设置控制对象
    void setCar(Car* car);
    void setRoad(Road* road);

signals:
    void startSimulation();
    void pauseSimulation();
    void stopSimulation();
    void resetSimulation();
    void roadTypeChanged(int type);

private slots:
    // 小车控制
    void onMotorSpeedChanged();
    void onCarPositionChanged();
    void onCarRotationChanged();
    void onMotorControlChanged();
    void onStopMotors();
    
    // 道路控制
    void onRoadTypeChanged();
    void onRoadWidthChanged();
    void onCreateRoadClicked();
    void onAddObstacle();
    void onClearObstacles();
    
    // 传感器控制
    void onSensorConfigChanged();
    void onAddSensorClicked();
    void onRemoveSensorClicked();
    void onSensorSelected();
    
    // 仿真控制
    void onStartClicked();
    void onStartSimulation();
    void onPauseSimulation();
    void onStopSimulation();
    void onResetSimulation();
    void onResetClicked();
    void onSpeedChanged();
    
    // 渲染控制
    void onRenderOptionChanged();
    
    // 代码控制
    void onCompileCode();
    void onRunCode();
    void onStopCode();
    void onLoadLineFollowTemplate();
    void onLoadObstacleAvoidTemplate();
    void onLoadParkingTemplate();

private:
    // 控制对象
    Car* m_car;
    Road* m_road;
    
    // 主布局
    QVBoxLayout* m_mainLayout;
    QTabWidget* m_tabWidget;
    
    // 小车控制标签页
    QWidget* m_carTab;
    QGroupBox* m_motorGroup;
    QSlider* m_leftMotorSlider;
    QSlider* m_rightMotorSlider;
    QLabel* m_leftMotorLabel;
    QLabel* m_rightMotorLabel;
    
    QGroupBox* m_carParamsGroup;
    QDoubleSpinBox* m_carWidthSpin;
    QDoubleSpinBox* m_carHeightSpin;
    QDoubleSpinBox* m_wheelbaseSpin;
    QDoubleSpinBox* m_maxSpeedSpin;
    QDoubleSpinBox* m_accelerationSpin;
    QDoubleSpinBox* m_decelerationSpin;
    
    QGroupBox* m_carPositionGroup;
    QDoubleSpinBox* m_carPosXSpin;
    QDoubleSpinBox* m_carPosYSpin;
    QDoubleSpinBox* m_carRotationSpin;
    
    // 道路控制标签页
    QWidget* m_roadTab;
    QGroupBox* m_roadTypeGroup;
    QComboBox* m_roadTypeCombo;
    QDoubleSpinBox* m_roadWidthSpin;
    QPushButton* m_createRoadBtn;
    
    QGroupBox* m_roadParamsGroup;
    QDoubleSpinBox* m_roadLengthSpin;
    QDoubleSpinBox* m_roadRadiusSpin;
    QDoubleSpinBox* m_amplitudeSpin;
    
    // 传感器控制标签页
    QWidget* m_sensorTab;
    QGroupBox* m_sensorListGroup;
    QComboBox* m_sensorTypeCombo;
    QComboBox* m_sensorListCombo;
    QPushButton* m_addSensorBtn;
    QPushButton* m_removeSensorBtn;
    
    QGroupBox* m_sensorParamsGroup;
    QDoubleSpinBox* m_sensorRangeSpin;
    QDoubleSpinBox* m_sensorAngleSpin;
    QDoubleSpinBox* m_sensorFovSpin;
    QDoubleSpinBox* m_sensorPosXSpin;
    QDoubleSpinBox* m_sensorPosYSpin;
    QDoubleSpinBox* m_sensorXSpin;
    QDoubleSpinBox* m_sensorYSpin;
    
    // 仿真控制标签页
    QWidget* m_simulationTab;
    QGroupBox* m_simControlGroup;
    QPushButton* m_startBtn;
    QPushButton* m_pauseBtn;
    QPushButton* m_stopBtn;
    QPushButton* m_resetBtn;
    QSlider* m_simSpeedSlider;
    QLabel* m_simSpeedLabel;
    
    QGroupBox* m_simParamsGroup;
    QDoubleSpinBox* m_timeStepSpin;
    QCheckBox* m_realTimeCheck;
    QCheckBox* m_showGridCheck;
    QCheckBox* m_showSensorsCheck;
    QCheckBox* m_showRaysCheck;
    QCheckBox* m_showSensorRaysCheck;
    QCheckBox* m_showCoordinatesCheck;
    
    // 代码编辑标签页
    QWidget* m_codeTab;
    QTextEdit* m_codeEditor;
    QPushButton* m_loadCodeBtn;
    QPushButton* m_saveCodeBtn;
    QPushButton* m_applyCodeBtn;
    
    // 初始化方法
    void setupUI();
    void setupCarTab();
    void setupRoadTab();
    void setupSensorTab();
    void setupSimulationTab();
    void setupCodeTab();
    
    // 更新UI
    void updateCarUI();
    void updateRoadUI();
    void updateSensorUI();
    void updateCarControls();
    void updateRoadControls();
    
    // 辅助方法
    void connectSignals();
    void disconnectSignals();
};

#endif // CONTROLPANEL_H
