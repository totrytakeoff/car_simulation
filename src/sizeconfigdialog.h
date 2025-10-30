#ifndef SIZECONFIGDIALOG_H
#define SIZECONFIGDIALOG_H

#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QPushButton>
#include <QSlider>
#include <QTabWidget>
#include <QDialogButtonBox>

class Car;
class Road;

class SizeConfigDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SizeConfigDialog(QWidget *parent = nullptr);
    ~SizeConfigDialog();

    void setCar(Car* car);
    void setRoad(Road* road);

signals:
    void sizeChanged();

private slots:
    void onCarSizeChanged();
    void onRoadSizeChanged();
    void onSensorSizeChanged();
    void onDisplaySettingsChanged();
    void onResetToDefaults();
    void onApplyChanges();
    void onOK();

private:
    void setupUI();
    void setupCarTab();
    void setupRoadTab();
    void setupDisplayTab();
    void setupButtons();
    void connectSignals();
    void updateValues();
    void updatePreviews();
    void resetToDefaults();

    // UI组件
    QTabWidget* m_tabWidget;
    
    // 小车配置
    QGroupBox* m_carGroup;
    QDoubleSpinBox* m_carWidthSpinBox;
    QDoubleSpinBox* m_carHeightSpinBox;
    QDoubleSpinBox* m_wheelbaseSpinBox;
    QLabel* m_carPreviewLabel;
    
    // 传感器配置
    QGroupBox* m_sensorGroup;
    QDoubleSpinBox* m_sensorWidthSpinBox;
    QDoubleSpinBox* m_sensorSpacingSpinBox;
    QDoubleSpinBox* m_sensorRangeSpinBox;
    QDoubleSpinBox* m_sensorStartXSpinBox;
    QLabel* m_sensorPreviewLabel;
    
    // 道路配置
    QGroupBox* m_roadGroup;
    QDoubleSpinBox* m_roadWidthSpinBox;
    QDoubleSpinBox* m_lineWidthSpinBox;
    QLabel* m_roadPreviewLabel;
    
    // 显示设置
    QGroupBox* m_displayGroup;
    QCheckBox* m_showDimensionsCheckBox;
    QCheckBox* m_showGridCheckBox;
    QCheckBox* m_showRulersCheckBox;
    QSlider* m_scaleSlider;
    QLabel* m_scaleLabel;
    
    // 按钮
    QPushButton* m_resetButton;
    QPushButton* m_applyButton;
    QPushButton* m_okButton;
    QPushButton* m_cancelButton;
    QDialogButtonBox* m_buttonBox;

    // 数据对象
    Car* m_car;
    Road* m_road;

    // 默认值
    struct DefaultValues {
        double carWidth = 16.5;
        double carHeight = 12.0;
        double wheelbase = 12.0;
        double sensorWidth = 0.5;
        double sensorSpacing = 0.5;
        double sensorRange = 5.0;
        double sensorStartX = 4.0;
        double roadWidth = 30.0;
        double lineWidth = 2.5;
    } m_defaults;
};

#endif // SIZECONFIGDIALOG_H
