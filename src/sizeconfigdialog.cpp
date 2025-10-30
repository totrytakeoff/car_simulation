#include "sizeconfigdialog.h"
#include "car.h"
#include "road.h"
#include <QDialogButtonBox>
#include <QApplication>

SizeConfigDialog::SizeConfigDialog(QWidget *parent)
    : QDialog(parent)
    , m_car(nullptr)
    , m_road(nullptr)
{
    setWindowTitle("尺寸配置");
    setModal(true);
    resize(500, 400);
    
    setupUI();
    connectSignals();
    updateValues();
}

SizeConfigDialog::~SizeConfigDialog()
{
}

void SizeConfigDialog::setCar(Car* car)
{
    m_car = car;
    updateValues();
}

void SizeConfigDialog::setRoad(Road* road)
{
    m_road = road;
    updateValues();
}

void SizeConfigDialog::setupUI()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    
    // 创建标签页
    m_tabWidget = new QTabWidget(this);
    
    setupCarTab();
    setupRoadTab();
    setupDisplayTab();
    
    mainLayout->addWidget(m_tabWidget);
    
    setupButtons();
    mainLayout->addWidget(m_buttonBox);
}

void SizeConfigDialog::setupCarTab()
{
    QWidget* carWidget = new QWidget();
    QVBoxLayout* carLayout = new QVBoxLayout(carWidget);
    
    // 小车尺寸组
    m_carGroup = new QGroupBox("小车尺寸", carWidget);
    QGridLayout* carGrid = new QGridLayout(m_carGroup);
    
    carGrid->addWidget(new QLabel("车宽 (cm):"), 0, 0);
    m_carWidthSpinBox = new QDoubleSpinBox();
    m_carWidthSpinBox->setRange(5.0, 50.0);
    m_carWidthSpinBox->setSuffix(" cm");
    m_carWidthSpinBox->setDecimals(1);
    carGrid->addWidget(m_carWidthSpinBox, 0, 1);
    
    carGrid->addWidget(new QLabel("车长 (cm):"), 1, 0);
    m_carHeightSpinBox = new QDoubleSpinBox();
    m_carHeightSpinBox->setRange(5.0, 50.0);
    m_carHeightSpinBox->setSuffix(" cm");
    m_carHeightSpinBox->setDecimals(1);
    carGrid->addWidget(m_carHeightSpinBox, 1, 1);
    
    carGrid->addWidget(new QLabel("轴距 (cm):"), 2, 0);
    m_wheelbaseSpinBox = new QDoubleSpinBox();
    m_wheelbaseSpinBox->setRange(5.0, 30.0);
    m_wheelbaseSpinBox->setSuffix(" cm");
    m_wheelbaseSpinBox->setDecimals(1);
    carGrid->addWidget(m_wheelbaseSpinBox, 2, 1);
    
    carLayout->addWidget(m_carGroup);
    
    // 传感器配置组
    m_sensorGroup = new QGroupBox("传感器配置", carWidget);
    QGridLayout* sensorGrid = new QGridLayout(m_sensorGroup);
    
    sensorGrid->addWidget(new QLabel("传感器宽度 (cm):"), 0, 0);
    m_sensorWidthSpinBox = new QDoubleSpinBox();
    m_sensorWidthSpinBox->setRange(0.1, 2.0);
    m_sensorWidthSpinBox->setSuffix(" cm");
    m_sensorWidthSpinBox->setDecimals(2);
    sensorGrid->addWidget(m_sensorWidthSpinBox, 0, 1);
    
    sensorGrid->addWidget(new QLabel("传感器间距 (cm):"), 1, 0);
    m_sensorSpacingSpinBox = new QDoubleSpinBox();
    m_sensorSpacingSpinBox->setRange(0.1, 2.0);
    m_sensorSpacingSpinBox->setSuffix(" cm");
    m_sensorSpacingSpinBox->setDecimals(2);
    sensorGrid->addWidget(m_sensorSpacingSpinBox, 1, 1);
    
    sensorGrid->addWidget(new QLabel("检测范围 (cm):"), 2, 0);
    m_sensorRangeSpinBox = new QDoubleSpinBox();
    m_sensorRangeSpinBox->setRange(1.0, 20.0);
    m_sensorRangeSpinBox->setSuffix(" cm");
    m_sensorRangeSpinBox->setDecimals(1);
    sensorGrid->addWidget(m_sensorRangeSpinBox, 2, 1);
    
    sensorGrid->addWidget(new QLabel("起始位置 (cm):"), 3, 0);
    m_sensorStartXSpinBox = new QDoubleSpinBox();
    m_sensorStartXSpinBox->setRange(0.0, 20.0);
    m_sensorStartXSpinBox->setSuffix(" cm");
    m_sensorStartXSpinBox->setDecimals(1);
    sensorGrid->addWidget(m_sensorStartXSpinBox, 3, 1);
    
    carLayout->addWidget(m_sensorGroup);
    
    // 预览标签
    m_carPreviewLabel = new QLabel("小车预览");
    m_carPreviewLabel->setAlignment(Qt::AlignCenter);
    m_carPreviewLabel->setMinimumHeight(100);
    m_carPreviewLabel->setStyleSheet("border: 1px solid gray; background-color: white;");
    carLayout->addWidget(m_carPreviewLabel);
    
    carLayout->addStretch();
    
    m_tabWidget->addTab(carWidget, "小车配置");
}

void SizeConfigDialog::setupRoadTab()
{
    QWidget* roadWidget = new QWidget();
    QVBoxLayout* roadLayout = new QVBoxLayout(roadWidget);
    
    // 道路配置组
    m_roadGroup = new QGroupBox("道路配置", roadWidget);
    QGridLayout* roadGrid = new QGridLayout(m_roadGroup);
    
    roadGrid->addWidget(new QLabel("赛道宽度 (cm):"), 0, 0);
    m_roadWidthSpinBox = new QDoubleSpinBox();
    m_roadWidthSpinBox->setRange(10.0, 100.0);
    m_roadWidthSpinBox->setSuffix(" cm");
    m_roadWidthSpinBox->setDecimals(1);
    roadGrid->addWidget(m_roadWidthSpinBox, 0, 1);
    
    roadGrid->addWidget(new QLabel("循线宽度 (cm):"), 1, 0);
    m_lineWidthSpinBox = new QDoubleSpinBox();
    m_lineWidthSpinBox->setRange(1.0, 10.0);
    m_lineWidthSpinBox->setSuffix(" cm");
    m_lineWidthSpinBox->setDecimals(1);
    roadGrid->addWidget(m_lineWidthSpinBox, 1, 1);
    
    roadLayout->addWidget(m_roadGroup);
    
    // 预览标签
    m_roadPreviewLabel = new QLabel("道路预览");
    m_roadPreviewLabel->setAlignment(Qt::AlignCenter);
    m_roadPreviewLabel->setMinimumHeight(150);
    m_roadPreviewLabel->setStyleSheet("border: 1px solid gray; background-color: white;");
    roadLayout->addWidget(m_roadPreviewLabel);
    
    roadLayout->addStretch();
    
    m_tabWidget->addTab(roadWidget, "道路配置");
}

void SizeConfigDialog::setupDisplayTab()
{
    QWidget* displayWidget = new QWidget();
    QVBoxLayout* displayLayout = new QVBoxLayout(displayWidget);
    
    // 显示设置组
    m_displayGroup = new QGroupBox("显示设置", displayWidget);
    QVBoxLayout* displayGroupLayout = new QVBoxLayout(m_displayGroup);
    
    m_showDimensionsCheckBox = new QCheckBox("显示尺寸标注");
    displayGroupLayout->addWidget(m_showDimensionsCheckBox);
    
    m_showGridCheckBox = new QCheckBox("显示网格");
    displayGroupLayout->addWidget(m_showGridCheckBox);
    
    m_showRulersCheckBox = new QCheckBox("显示标尺");
    displayGroupLayout->addWidget(m_showRulersCheckBox);
    
    // 缩放滑块
    QHBoxLayout* scaleLayout = new QHBoxLayout();
    scaleLayout->addWidget(new QLabel("缩放比例:"));
    m_scaleSlider = new QSlider(Qt::Horizontal);
    m_scaleSlider->setRange(50, 200);
    m_scaleSlider->setValue(100);
    scaleLayout->addWidget(m_scaleSlider);
    
    m_scaleLabel = new QLabel("100%");
    scaleLayout->addWidget(m_scaleLabel);
    
    displayGroupLayout->addLayout(scaleLayout);
    
    displayLayout->addWidget(m_displayGroup);
    displayLayout->addStretch();
    
    m_tabWidget->addTab(displayWidget, "显示设置");
}

void SizeConfigDialog::setupButtons()
{
    m_buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel | QDialogButtonBox::Reset | QDialogButtonBox::Apply);
    
    m_resetButton = m_buttonBox->button(QDialogButtonBox::Reset);
    m_applyButton = m_buttonBox->button(QDialogButtonBox::Apply);
    m_okButton = m_buttonBox->button(QDialogButtonBox::Ok);
    m_cancelButton = m_buttonBox->button(QDialogButtonBox::Cancel);
}

void SizeConfigDialog::connectSignals()
{
    connect(m_carWidthSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &SizeConfigDialog::onCarSizeChanged);
    connect(m_carHeightSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &SizeConfigDialog::onCarSizeChanged);
    connect(m_wheelbaseSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &SizeConfigDialog::onCarSizeChanged);
    
    connect(m_sensorWidthSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &SizeConfigDialog::onSensorSizeChanged);
    connect(m_sensorSpacingSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &SizeConfigDialog::onSensorSizeChanged);
    connect(m_sensorRangeSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &SizeConfigDialog::onSensorSizeChanged);
    connect(m_sensorStartXSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &SizeConfigDialog::onSensorSizeChanged);
    
    connect(m_roadWidthSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &SizeConfigDialog::onRoadSizeChanged);
    connect(m_lineWidthSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &SizeConfigDialog::onRoadSizeChanged);
    
    connect(m_showDimensionsCheckBox, &QCheckBox::toggled,
            this, &SizeConfigDialog::onDisplaySettingsChanged);
    connect(m_showGridCheckBox, &QCheckBox::toggled,
            this, &SizeConfigDialog::onDisplaySettingsChanged);
    connect(m_showRulersCheckBox, &QCheckBox::toggled,
            this, &SizeConfigDialog::onDisplaySettingsChanged);
    connect(m_scaleSlider, &QSlider::valueChanged,
            this, &SizeConfigDialog::onDisplaySettingsChanged);
    
    connect(m_resetButton, &QPushButton::clicked,
            this, &SizeConfigDialog::onResetToDefaults);
    connect(m_applyButton, &QPushButton::clicked,
            this, &SizeConfigDialog::onApplyChanges);
    connect(m_okButton, &QPushButton::clicked,
            this, &SizeConfigDialog::onOK);
}

void SizeConfigDialog::updateValues()
{
    if (m_car) {
        m_carWidthSpinBox->setValue(m_car->getWidth());
        m_carHeightSpinBox->setValue(m_car->getHeight());
        m_wheelbaseSpinBox->setValue(m_car->getWheelbase());
    }
    
    if (m_road) {
        m_roadWidthSpinBox->setValue(m_road->getWidth());
        // TODO: 获取线宽
        m_lineWidthSpinBox->setValue(2.5);
    }
    
    // 更新预览
    updatePreviews();
}

void SizeConfigDialog::updatePreviews()
{
    // 更新小车预览
    QString carText = QString("小车尺寸: %1cm × %2cm\n轴距: %3cm")
                     .arg(m_carWidthSpinBox->value())
                     .arg(m_carHeightSpinBox->value())
                     .arg(m_wheelbaseSpinBox->value());
    m_carPreviewLabel->setText(carText);
    
    // 更新道路预览
    QString roadText = QString("赛道宽度: %1cm\n循线宽度: %2cm")
                      .arg(m_roadWidthSpinBox->value())
                      .arg(m_lineWidthSpinBox->value());
    m_roadPreviewLabel->setText(roadText);
    
    // 更新缩放标签
    m_scaleLabel->setText(QString("%1%").arg(m_scaleSlider->value()));
}

void SizeConfigDialog::onCarSizeChanged()
{
    updatePreviews();
}

void SizeConfigDialog::onRoadSizeChanged()
{
    updatePreviews();
}

void SizeConfigDialog::onSensorSizeChanged()
{
    updatePreviews();
}

void SizeConfigDialog::onDisplaySettingsChanged()
{
    updatePreviews();
}

void SizeConfigDialog::onResetToDefaults()
{
    resetToDefaults();
    updateValues();
}

void SizeConfigDialog::onApplyChanges()
{
    if (m_car) {
        m_car->setWidth(m_carWidthSpinBox->value());
        m_car->setHeight(m_carHeightSpinBox->value());
        m_car->setWheelbase(m_wheelbaseSpinBox->value());
    }
    
    if (m_road) {
        m_road->setWidth(m_roadWidthSpinBox->value());
        // TODO: 设置线宽
    }
    
    emit sizeChanged();
}

void SizeConfigDialog::onOK()
{
    onApplyChanges();
    accept();
}

void SizeConfigDialog::resetToDefaults()
{
    m_carWidthSpinBox->setValue(m_defaults.carWidth);
    m_carHeightSpinBox->setValue(m_defaults.carHeight);
    m_wheelbaseSpinBox->setValue(m_defaults.wheelbase);
    m_sensorWidthSpinBox->setValue(m_defaults.sensorWidth);
    m_sensorSpacingSpinBox->setValue(m_defaults.sensorSpacing);
    m_sensorRangeSpinBox->setValue(m_defaults.sensorRange);
    m_sensorStartXSpinBox->setValue(m_defaults.sensorStartX);
    m_roadWidthSpinBox->setValue(m_defaults.roadWidth);
    m_lineWidthSpinBox->setValue(m_defaults.lineWidth);
    m_scaleSlider->setValue(100);
}
