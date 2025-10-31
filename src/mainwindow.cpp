#include "mainwindow.h"
#include "openglwidget.h"
#include "controlpanel.h"
#include "datadisplay.h"
#include "car.h"
#include "road.h"
#include "sizeconfigdialog.h"
#include "controlalgorithm.h"
#include <QApplication>
#include <QFileDialog>
#include <QMessageBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QDockWidget>
#include <QMenuBar>
#include <QStatusBar>
#include <QToolBar>
#include <QAction>
#include <QLabel>
#include <QProgressBar>
#include <QTimer>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_car(nullptr)
    , m_road(nullptr)
    , m_glWidget(nullptr)
    , m_controlPanel(nullptr)
    , m_dataDisplay(nullptr)
    , m_simulationTimer(new QTimer(this))
    , m_simulationRunning(false)
    , m_simulationPaused(false)
    , m_simulationTime(0.0f)
    , m_timeStep(0.016f) // 60 FPS
    , m_projectModified(false)
{
    setWindowTitle("Car Simulator");
    setMinimumSize(1200, 800);
    
    // 创建对象
    createObjects();
    
    // 设置UI
    setupUI();
    
    // 连接信号
    connectSignals();
    
    // 加载设置
    loadSettings();
    
    // 创建默认道路（30cm宽，2.5cm线宽，增加长度）
    m_road->createStraightRoad(QPointF(-500, 0), QPointF(500, 0), 30.0f);
    
    // 设置小车初始位置：放在线上，稍微偏左起始
    // 小车朝向：0度（向右），位置在线的中心
    m_car->setPosition(QPointF(-200, 0));
    m_car->setRotation(0); // 朝右
    
    updateWindowTitle();
}

MainWindow::~MainWindow()
{
    saveSettings();
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (m_projectModified) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this, "退出确认", 
            "项目已修改，是否保存？",
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel
        );
        
        if (reply == QMessageBox::Save) {
            saveProject();
        } else if (reply == QMessageBox::Cancel) {
            event->ignore();
            return;
        }
    }
    
    event->accept();
}

void MainWindow::newProject()
{
    if (m_projectModified) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this, "新建项目", 
            "当前项目已修改，是否保存？",
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel
        );
        
        if (reply == QMessageBox::Save) {
            saveProject();
        } else if (reply == QMessageBox::Cancel) {
            return;
        }
    }
    
    clearProject();
    m_currentProjectFile.clear();
    m_projectModified = false;
    updateWindowTitle();
}

void MainWindow::openProject()
{
    QString fileName = QFileDialog::getOpenFileName(
        this, "打开项目", "", "Car Simulator Projects (*.csp)"
    );
    
    if (!fileName.isEmpty()) {
        if (loadProject(fileName)) {
            m_currentProjectFile = fileName;
            m_projectModified = false;
            updateWindowTitle();
        }
    }
}

void MainWindow::saveProject()
{
    if (m_currentProjectFile.isEmpty()) {
        saveProjectAs();
    } else {
        saveProject(m_currentProjectFile);
    }
}

void MainWindow::saveProjectAs()
{
    QString fileName = QFileDialog::getSaveFileName(
        this, "保存项目", "", "Car Simulator Projects (*.csp)"
    );
    
    if (!fileName.isEmpty()) {
        if (saveProject(fileName)) {
            m_currentProjectFile = fileName;
            m_projectModified = false;
            updateWindowTitle();
        }
    }
}

void MainWindow::exportData()
{
    QString fileName = QFileDialog::getSaveFileName(
        this, "导出数据", "", "CSV Files (*.csv)"
    );
    
    if (!fileName.isEmpty()) {
        // TODO: 实现数据导出
        QMessageBox::information(this, "导出", "数据导出功能待实现");
    }
}

void MainWindow::importRoad()
{
    QString fileName = QFileDialog::getOpenFileName(
        this, "导入道路", "", "Road Files (*.road)"
    );
    
    if (!fileName.isEmpty()) {
        // TODO: 实现道路导入
        QMessageBox::information(this, "导入", "道路导入功能待实现");
    }
}

void MainWindow::exit()
{
    close();
}

void MainWindow::undo()
{
    // TODO: 实现撤销功能
}

void MainWindow::redo()
{
    // TODO: 实现重做功能
}

void MainWindow::resetView()
{
    if (m_glWidget) {
        m_glWidget->resetView();
    }
}

void MainWindow::clearLog()
{
    if (m_dataDisplay) {
        // TODO: 实现清除日志
    }
}

void MainWindow::toggleControlPanel()
{
    if (m_controlDock) {
        m_controlDock->setVisible(!m_controlDock->isVisible());
    }
}

void MainWindow::toggleDataDisplay()
{
    if (m_dataDock) {
        m_dataDock->setVisible(!m_dataDock->isVisible());
    }
}

void MainWindow::toggleFullscreen()
{
    if (isFullScreen()) {
        showNormal();
    } else {
        showFullScreen();
    }
}

void MainWindow::zoomIn()
{
    if (m_glWidget) {
        m_glWidget->zoomIn();
    }
}

void MainWindow::zoomOut()
{
    if (m_glWidget) {
        m_glWidget->zoomOut();
    }
}

void MainWindow::fitToScreen()
{
    if (m_glWidget) {
        m_glWidget->fitToScreen();
    }
}

void MainWindow::toggle3DMode()
{
    if (m_glWidget) {
        bool is3D = m_glWidget->is3DMode();
        m_glWidget->set3DMode(!is3D);
        
        // 更新按钮文本
        if (m_toggle3DAct) {
            m_toggle3DAct->setText(is3D ? "3D视图(&3)" : "2D视图(&2)");
        }
        
        // 更新状态栏
        m_statusLabel->setText(is3D ? "已切换到2D模式" : "已切换到3D模式");
    }
}

void MainWindow::showSizeConfigDialog()
{
    SizeConfigDialog dialog(this);
    dialog.setCar(m_car);
    dialog.setRoad(m_road);
    
    if (dialog.exec() == QDialog::Accepted) {
        // 尺寸配置已更改，更新显示
        if (m_glWidget) {
            m_glWidget->update();
        }
    }
}

void MainWindow::startSimulation()
{
    // 如果已经在运行且未暂停，则不做任何操作
    if (m_simulationRunning && !m_simulationPaused) {
        return;
    }
    
    // 如果是从暂停状态恢复
    if (m_simulationPaused) {
        m_simulationPaused = false;
        m_simulationTimer->start(16); // ~60 FPS
        
        // 恢复控制算法
        if (m_controlAlgorithm) {
            m_controlAlgorithm->startControl();
        }
        
        if (m_glWidget) {
            m_glWidget->startAnimation();
        }
        
        updateSimulationActions();
        return;
    }
    
    // 如果是全新开始
    if (!m_simulationRunning) {
        m_simulationRunning = true;
        m_simulationPaused = false;
        m_simulationTimer->start(16); // ~60 FPS
        
        // 启动控制算法
        if (m_controlAlgorithm) {
            m_controlAlgorithm->startControl();
        }
        
        if (m_glWidget) {
            m_glWidget->startAnimation();
        }
        
        updateSimulationActions();
    }
}

void MainWindow::stopSimulation()
{
    if (m_simulationRunning) {
        m_simulationRunning = false;
        m_simulationPaused = false;
        m_simulationTimer->stop();
        m_simulationTime = 0.0f;
        
        // 停止控制算法
        if (m_controlAlgorithm) {
            m_controlAlgorithm->stopControl();
        }
        
        if (m_glWidget) {
            m_glWidget->stopAnimation();
        }
        
        // 重置小车位置到起始点
        if (m_car) {
            m_car->setPosition(QPointF(-200, 0));
            m_car->setRotation(0);
            m_car->stop();
        }
        
        updateSimulationActions();
    }
}

void MainWindow::pauseSimulation()
{
    if (m_simulationRunning && !m_simulationPaused) {
        m_simulationPaused = true;
        m_simulationTimer->stop();
        
        // 暂停控制算法
        if (m_controlAlgorithm) {
            m_controlAlgorithm->stopControl();
        }
        
        // 停止小车电机（暂停时保持当前位置）
        if (m_car) {
            m_car->stop();
        }
        
        if (m_glWidget) {
            m_glWidget->stopAnimation();
        }
        
        updateSimulationActions();
    }
}

void MainWindow::resetSimulation()
{
    stopSimulation();
    
    // 重置小车状态到起始位置
    if (m_car) {
        m_car->setPosition(QPointF(-200, 0));
        m_car->setRotation(0);
        m_car->stop();
    }
    
    // 重置控制算法的PID状态
    if (m_controlAlgorithm) {
        // 通过重新设置PID参数来重置积分和微分项
        m_controlAlgorithm->setPIDParams(m_controlAlgorithm->getPIDParams());
    }
    
    // 重置仿真时间
    m_simulationTime = 0.0f;
}

void MainWindow::stepSimulation()
{
    if (!m_simulationRunning) {
        updateSimulation();
    }
}

void MainWindow::about()
{
    QMessageBox::about(this, "关于 Car Simulator",
        "Car Simulator v1.0.0\n\n"
        "一个基于Qt/OpenGL的智能小车仿真程序\n"
        "用于循线等控制算法的验证和调参\n\n"
        "Copyright © 2024 CarSim Team");
}

void MainWindow::help()
{
    QMessageBox::information(this, "帮助",
        "使用说明：\n\n"
        "1. 使用控制面板配置小车和道路参数\n"
        "2. 点击'开始仿真'按钮启动仿真\n"
        "3. 在代码编辑器中编写控制逻辑\n"
        "4. 查看数据显示面板监控传感器数据\n"
        "5. 使用鼠标拖拽和滚轮缩放视图\n\n"
        "快捷键：\n"
        "空格键：开始/暂停仿真\n"
        "R键：重置仿真\n"
        "F11：全屏模式");
}

void MainWindow::onSimulationStateChanged()
{
    updateSimulationActions();
}

void MainWindow::updateStatusBar()
{
    if (m_car && m_positionLabel && m_speedLabel && m_timeLabel) {
        QPointF pos = m_car->getPosition();
        float speed = m_car->getSpeed();
        
        m_positionLabel->setText(QString("位置: (%1, %2)")
            .arg(pos.x(), 0, 'f', 1)
            .arg(pos.y(), 0, 'f', 1));
        
        m_speedLabel->setText(QString("速度: %1")
            .arg(speed, 0, 'f', 1));
        
        m_timeLabel->setText(QString("时间: %1s")
            .arg(m_simulationTime, 0, 'f', 2));
    }
}

void MainWindow::updateSimulation()
{
    if (!m_simulationRunning || m_simulationPaused) {
        return;
    }
    
    // 更新仿真时间
    m_simulationTime += m_timeStep;
    
    // 更新小车和传感器
    if (m_car && m_road) {
        // 先更新传感器（在执行控制之前获取最新传感器数据）
        const auto& sensors = m_car->getSensors();
        for (Sensor* sensor : sensors) {
            if (sensor) {
                sensor->update(m_car->getPosition(), m_car->getRotation(), m_road);
            }
        }
        
        // 执行控制算法（关键！！！）
        // 不依赖ControlAlgorithm的独立定时器，直接在这里调用
        if (m_controlAlgorithm && m_controlAlgorithm->isRunning()) {
            // 获取当前传感器数据
            QVector<SensorData> sensorData;
            for (int i = 0; i < sensors.size(); ++i) {
                Sensor* sensor = sensors[i];
                if (sensor) {
                    SensorData data;
                    data.sensorId = i;
                    data.value = sensor->getValue();
                    data.active = sensor->isActive();
                    data.position = sensor->getLocalPosition();
                    data.angle = sensor->getAngle();
                    sensorData.append(data);
                }
            }
            
            // 执行控制算法计算电机速度
            MotorControl control = m_controlAlgorithm->lineFollowAdvanced(
                sensorData, 
                m_controlAlgorithm->getPIDParams()
            );
            
            // 应用电机控制
            m_car->setMotorSpeeds(control.leftSpeed, control.rightSpeed);
        }
        
        // 更新小车物理状态
        m_car->update(m_timeStep);
        
        // 检查碰撞
        if (m_road->checkCollision(m_car->getPosition(), 
                                   qMax(m_car->getWidth(), m_car->getHeight()) / 2.0f)) {
            // 发生碰撞，停止仿真
            stopSimulation();
            QMessageBox::warning(this, "碰撞检测", "小车发生碰撞，仿真已停止！");
        }
    }
    
    // 更新OpenGL显示
    if (m_glWidget) {
        m_glWidget->update();
    }
    
    // 更新状态栏
    updateStatusBar();
    
    // 标记项目已修改
    if (!m_projectModified) {
        m_projectModified = true;
        updateWindowTitle();
    }
}

void MainWindow::createObjects()
{
    m_car = new Car(this);
    m_road = new Road(this);
    m_glWidget = new OpenGLWidget(this);
    m_controlPanel = new ControlPanel(this);
    m_dataDisplay = new DataDisplay(this);
    m_controlAlgorithm = new ControlAlgorithm(this);
    
    // 设置对象关联
    m_glWidget->setCar(m_car);
    m_glWidget->setRoad(m_road);
    m_controlPanel->setCar(m_car);
    m_controlPanel->setRoad(m_road);
    m_controlPanel->setOpenGLWidget(m_glWidget);
    m_controlPanel->setControlAlgorithm(m_controlAlgorithm);  // 连接控制算法
    m_dataDisplay->setCar(m_car);
    m_dataDisplay->setRoad(m_road);
    
    // 设置控制算法
    m_controlAlgorithm->setCar(m_car);
}

void MainWindow::setupUI()
{
    // 设置中央窗口
    setupCentralWidget();
    
    // 设置菜单栏
    setupMenuBar();
    
    // 设置工具栏
    setupToolBar();
    
    // 设置状态栏
    setupStatusBar();
    
    // 设置停靠窗口
    setupDockWidgets();
}

void MainWindow::setupMenuBar()
{
    // 文件菜单
    m_fileMenu = menuBar()->addMenu("文件(&F)");
    
    m_newAct = new QAction("新建(&N)", this);
    m_newAct->setShortcut(QKeySequence::New);
    m_newAct->setStatusTip("创建新项目");
    connect(m_newAct, &QAction::triggered, this, &MainWindow::newProject);
    m_fileMenu->addAction(m_newAct);
    
    m_openAct = new QAction("打开(&O)", this);
    m_openAct->setShortcut(QKeySequence::Open);
    m_openAct->setStatusTip("打开项目");
    connect(m_openAct, &QAction::triggered, this, &MainWindow::openProject);
    m_fileMenu->addAction(m_openAct);
    
    m_fileMenu->addSeparator();
    
    m_saveAct = new QAction("保存(&S)", this);
    m_saveAct->setShortcut(QKeySequence::Save);
    m_saveAct->setStatusTip("保存项目");
    connect(m_saveAct, &QAction::triggered, this, [this]() { saveProject(); });
    m_fileMenu->addAction(m_saveAct);
    
    m_saveAsAct = new QAction("另存为(&A)", this);
    m_saveAsAct->setShortcut(QKeySequence::SaveAs);
    m_saveAsAct->setStatusTip("项目另存为");
    connect(m_saveAsAct, &QAction::triggered, this, &MainWindow::saveProjectAs);
    m_fileMenu->addAction(m_saveAsAct);
    
    m_fileMenu->addSeparator();
    
    m_exportDataAct = new QAction("导出数据(&E)", this);
    m_exportDataAct->setStatusTip("导出仿真数据");
    connect(m_exportDataAct, &QAction::triggered, this, &MainWindow::exportData);
    m_fileMenu->addAction(m_exportDataAct);
    
    m_importRoadAct = new QAction("导入道路(&I)", this);
    m_importRoadAct->setStatusTip("导入道路文件");
    connect(m_importRoadAct, &QAction::triggered, this, &MainWindow::importRoad);
    m_fileMenu->addAction(m_importRoadAct);
    
    m_fileMenu->addSeparator();
    
    m_exitAct = new QAction("退出(&X)", this);
    m_exitAct->setShortcut(QKeySequence::Quit);
    m_exitAct->setStatusTip("退出应用程序");
    connect(m_exitAct, &QAction::triggered, this, &MainWindow::exit);
    m_fileMenu->addAction(m_exitAct);
    
    // 编辑菜单
    m_editMenu = menuBar()->addMenu("编辑(&E)");
    
    m_undoAct = new QAction("撤销(&U)", this);
    m_undoAct->setShortcut(QKeySequence::Undo);
    m_undoAct->setStatusTip("撤销操作");
    connect(m_undoAct, &QAction::triggered, this, &MainWindow::undo);
    m_editMenu->addAction(m_undoAct);
    
    m_redoAct = new QAction("重做(&R)", this);
    m_redoAct->setShortcut(QKeySequence::Redo);
    m_redoAct->setStatusTip("重做操作");
    connect(m_redoAct, &QAction::triggered, this, &MainWindow::redo);
    m_editMenu->addAction(m_redoAct);
    
    m_editMenu->addSeparator();
    
    m_resetViewAct = new QAction("重置视图(&V)", this);
    m_resetViewAct->setStatusTip("重置视图到默认状态");
    connect(m_resetViewAct, &QAction::triggered, this, &MainWindow::resetView);
    m_editMenu->addAction(m_resetViewAct);
    
    m_clearLogAct = new QAction("清除日志(&L)", this);
    m_clearLogAct->setStatusTip("清除日志信息");
    connect(m_clearLogAct, &QAction::triggered, this, &MainWindow::clearLog);
    m_editMenu->addAction(m_clearLogAct);
    
    // 视图菜单
    m_viewMenu = menuBar()->addMenu("视图(&V)");
    
    m_sizeConfigAct = new QAction("尺寸配置(&S)", this);
    m_sizeConfigAct->setStatusTip("配置小车和道路尺寸");
    connect(m_sizeConfigAct, &QAction::triggered, this, &MainWindow::showSizeConfigDialog);
    m_viewMenu->addAction(m_sizeConfigAct);
    
    m_viewMenu->addSeparator();
    
    m_toggleControlPanelAct = new QAction("控制面板(&C)", this);
    m_toggleControlPanelAct->setCheckable(true);
    m_toggleControlPanelAct->setChecked(true);
    m_toggleControlPanelAct->setStatusTip("显示/隐藏控制面板");
    connect(m_toggleControlPanelAct, &QAction::triggered, this, &MainWindow::toggleControlPanel);
    m_viewMenu->addAction(m_toggleControlPanelAct);
    
    m_toggleDataDisplayAct = new QAction("数据显示(&D)", this);
    m_toggleDataDisplayAct->setCheckable(true);
    m_toggleDataDisplayAct->setChecked(true);
    m_toggleDataDisplayAct->setStatusTip("显示/隐藏数据显示");
    connect(m_toggleDataDisplayAct, &QAction::triggered, this, &MainWindow::toggleDataDisplay);
    m_viewMenu->addAction(m_toggleDataDisplayAct);
    
    m_viewMenu->addSeparator();
    
    m_fullscreenAct = new QAction("全屏(&F)", this);
    m_fullscreenAct->setShortcut(QKeySequence::FullScreen);
    m_fullscreenAct->setStatusTip("全屏模式");
    connect(m_fullscreenAct, &QAction::triggered, this, &MainWindow::toggleFullscreen);
    m_viewMenu->addAction(m_fullscreenAct);
    
    m_viewMenu->addSeparator();
    
    m_zoomInAct = new QAction("放大(&I)", this);
    m_zoomInAct->setShortcut(QKeySequence::ZoomIn);
    m_zoomInAct->setStatusTip("放大视图");
    connect(m_zoomInAct, &QAction::triggered, this, &MainWindow::zoomIn);
    m_viewMenu->addAction(m_zoomInAct);
    
    m_zoomOutAct = new QAction("缩小(&O)", this);
    m_zoomOutAct->setShortcut(QKeySequence::ZoomOut);
    m_zoomOutAct->setStatusTip("缩小视图");
    connect(m_zoomOutAct, &QAction::triggered, this, &MainWindow::zoomOut);
    m_viewMenu->addAction(m_zoomOutAct);
    
    m_fitToScreenAct = new QAction("适应屏幕(&F)", this);
    m_fitToScreenAct->setStatusTip("适应屏幕大小");
    connect(m_fitToScreenAct, &QAction::triggered, this, &MainWindow::fitToScreen);
    m_viewMenu->addAction(m_fitToScreenAct);
    
    m_viewMenu->addSeparator();
    
    // 3D切换按钮
    m_toggle3DAct = new QAction("3D视图(&3)", this);
    m_toggle3DAct->setShortcut(QKeySequence(Qt::Key_F3));
    m_toggle3DAct->setStatusTip("切换2D/3D视图模式（F3）");
    m_toggle3DAct->setCheckable(true);
    connect(m_toggle3DAct, &QAction::triggered, this, &MainWindow::toggle3DMode);
    m_viewMenu->addAction(m_toggle3DAct);
    
    // 赛道菜单
    m_trackMenu = menuBar()->addMenu("赛道(&T)");
    
    QAction* straightTrack = new QAction("直线赛道", this);
    connect(straightTrack, &QAction::triggered, this, &MainWindow::selectTrackStraight);
    m_trackMenu->addAction(straightTrack);
    
    QAction* rightAngleTrack = new QAction("直角弯道", this);
    connect(rightAngleTrack, &QAction::triggered, this, &MainWindow::selectTrackRightAngle);
    m_trackMenu->addAction(rightAngleTrack);
    
    QAction* uTurnTrack = new QAction("操场赛道（完整闭环）", this);
    connect(uTurnTrack, &QAction::triggered, this, &MainWindow::selectTrackUTurn);
    m_trackMenu->addAction(uTurnTrack);
    
    QAction* sharpTurnTrack = new QAction("急转弯道", this);
    connect(sharpTurnTrack, &QAction::triggered, this, &MainWindow::selectTrackSharpTurn);
    m_trackMenu->addAction(sharpTurnTrack);
    
    m_trackMenu->addSeparator();
    
    QAction* multipleSTrack = new QAction("多重S弯", this);
    connect(multipleSTrack, &QAction::triggered, this, &MainWindow::selectTrackMultipleS);
    m_trackMenu->addAction(multipleSTrack);
    
    QAction* zigzagTrack = new QAction("之字形赛道", this);
    connect(zigzagTrack, &QAction::triggered, this, &MainWindow::selectTrackZigzag);
    m_trackMenu->addAction(zigzagTrack);
    
    m_trackMenu->addSeparator();
    
    QAction* ovalTrack = new QAction("椭圆赛道", this);
    connect(ovalTrack, &QAction::triggered, this, &MainWindow::selectTrackOval);
    m_trackMenu->addAction(ovalTrack);
    
    QAction* complexTrack = new QAction("综合复杂赛道", this);
    connect(complexTrack, &QAction::triggered, this, &MainWindow::selectTrackComplex);
    m_trackMenu->addAction(complexTrack);
    
    // 仿真菜单
    m_simulationMenu = menuBar()->addMenu("仿真(&S)");
    
    m_startAct = new QAction("开始(&S)", this);
    m_startAct->setShortcut(QKeySequence("Space"));
    m_startAct->setStatusTip("开始仿真");
    connect(m_startAct, &QAction::triggered, this, &MainWindow::startSimulation);
    m_simulationMenu->addAction(m_startAct);
    
    m_pauseAct = new QAction("暂停(&P)", this);
    m_pauseAct->setStatusTip("暂停仿真");
    connect(m_pauseAct, &QAction::triggered, this, &MainWindow::pauseSimulation);
    m_simulationMenu->addAction(m_pauseAct);
    
    m_stopAct = new QAction("停止(&T)", this);
    m_stopAct->setShortcut(QKeySequence("Esc"));
    m_stopAct->setStatusTip("停止仿真");
    connect(m_stopAct, &QAction::triggered, this, &MainWindow::stopSimulation);
    m_simulationMenu->addAction(m_stopAct);
    
    m_resetAct = new QAction("重置(&R)", this);
    m_resetAct->setShortcut(QKeySequence("R"));
    m_resetAct->setStatusTip("重置仿真");
    connect(m_resetAct, &QAction::triggered, this, &MainWindow::resetSimulation);
    m_simulationMenu->addAction(m_resetAct);
    
    m_stepAct = new QAction("单步执行(&E)", this);
    m_stepAct->setShortcut(QKeySequence("F10"));
    m_stepAct->setStatusTip("单步执行仿真");
    connect(m_stepAct, &QAction::triggered, this, &MainWindow::stepSimulation);
    m_simulationMenu->addAction(m_stepAct);
    
    // 帮助菜单
    m_helpMenu = menuBar()->addMenu("帮助(&H)");
    
    m_helpAct = new QAction("帮助文档(&H)", this);
    m_helpAct->setShortcut(QKeySequence::HelpContents);
    m_helpAct->setStatusTip("显示帮助文档");
    connect(m_helpAct, &QAction::triggered, this, &MainWindow::help);
    m_helpMenu->addAction(m_helpAct);
    
    m_aboutAct = new QAction("关于(&A)", this);
    m_aboutAct->setStatusTip("关于应用程序");
    connect(m_aboutAct, &QAction::triggered, this, &MainWindow::about);
    m_helpMenu->addAction(m_aboutAct);
}

void MainWindow::setupToolBar()
{
    // 文件工具栏
    m_fileToolBar = addToolBar("文件");
    m_fileToolBar->addAction(m_newAct);
    m_fileToolBar->addAction(m_openAct);
    m_fileToolBar->addAction(m_saveAct);
    
    // 仿真工具栏
    m_simulationToolBar = addToolBar("仿真");
    m_simulationToolBar->addAction(m_startAct);
    m_simulationToolBar->addAction(m_pauseAct);
    m_simulationToolBar->addAction(m_stopAct);
    m_simulationToolBar->addAction(m_resetAct);
    
    // 视图工具栏
    m_viewToolBar = addToolBar("视图");
    m_viewToolBar->addAction(m_zoomInAct);
    m_viewToolBar->addAction(m_zoomOutAct);
    m_viewToolBar->addAction(m_fitToScreenAct);
}

void MainWindow::setupStatusBar()
{
    m_statusLabel = new QLabel("就绪");
    statusBar()->addWidget(m_statusLabel);
    
    m_positionLabel = new QLabel("位置: (0.0, 0.0)");
    statusBar()->addWidget(m_positionLabel);
    
    m_speedLabel = new QLabel("速度: 0.0");
    statusBar()->addWidget(m_speedLabel);
    
    m_timeLabel = new QLabel("时间: 0.0s");
    statusBar()->addWidget(m_timeLabel);
    
    m_progressBar = new QProgressBar();
    m_progressBar->setVisible(false);
    statusBar()->addWidget(m_progressBar);
}

void MainWindow::setupDockWidgets()
{
    // 控制面板停靠窗口
    m_controlDock = new QDockWidget("控制面板", this);
    m_controlDock->setWidget(m_controlPanel);
    m_controlDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    addDockWidget(Qt::LeftDockWidgetArea, m_controlDock);
    
    // 数据显示停靠窗口
    m_dataDock = new QDockWidget("数据显示", this);
    m_dataDock->setWidget(m_dataDisplay);
    m_dataDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    addDockWidget(Qt::RightDockWidgetArea, m_dataDock);
}

void MainWindow::setupCentralWidget()
{
    // 设置OpenGL窗口为中央窗口
    setCentralWidget(m_glWidget);
}

void MainWindow::connectSignals()
{
    // 仿真定时器
    connect(m_simulationTimer, &QTimer::timeout, this, &MainWindow::updateSimulation);
    
    // 控制面板信号
    if (m_controlPanel) {
        connect(m_controlPanel, &ControlPanel::startSimulation, 
                this, &MainWindow::startSimulation);
        connect(m_controlPanel, &ControlPanel::pauseSimulation, 
                this, &MainWindow::pauseSimulation);  // 【关键修复】添加暂停信号连接
        connect(m_controlPanel, &ControlPanel::stopSimulation, 
                this, &MainWindow::stopSimulation);
        connect(m_controlPanel, &ControlPanel::resetSimulation, 
                this, &MainWindow::resetSimulation);
    }
    
    // 小车信号
    if (m_car) {
        connect(m_car, &Car::positionChanged, this, &MainWindow::updateStatusBar);
        connect(m_car, &Car::speedChanged, this, &MainWindow::updateStatusBar);
    }
}

void MainWindow::updateWindowTitle()
{
    QString title = "Car Simulator v1.0.0";
    
    if (!m_currentProjectFile.isEmpty()) {
        QFileInfo fileInfo(m_currentProjectFile);
        title += " - " + fileInfo.fileName();
    }
    
    if (m_projectModified) {
        title += " *";
    }
    
    setWindowTitle(title);
}

void MainWindow::updateSimulationActions()
{
    bool running = m_simulationRunning;
    bool paused = m_simulationPaused;
    
    // 开始按钮：未运行时或暂停时启用（暂停后可以点开始恢复）
    m_startAct->setEnabled(!running || paused);
    
    // 暂停按钮：运行中且未暂停时启用
    m_pauseAct->setEnabled(running && !paused);
    
    // 停止按钮：运行时（包括暂停状态）启用
    m_stopAct->setEnabled(running);
    
    // 重置按钮：始终启用
    m_resetAct->setEnabled(true);
    
    // 单步按钮：仅在完全停止时启用
    m_stepAct->setEnabled(!running);
    
    // 更新按钮文本
    if (paused) {
        m_startAct->setText("继续(&S)");
        m_startAct->setStatusTip("继续仿真");
    } else {
        m_startAct->setText("开始(&S)");
        m_startAct->setStatusTip("开始仿真");
    }
    
    if (m_controlPanel) {
        // TODO: 更新控制面板状态
    }
}

void MainWindow::loadSettings()
{
    // TODO: 加载应用程序设置
}

void MainWindow::saveSettings()
{
    // TODO: 保存应用程序设置
}

bool MainWindow::saveProject(const QString& filename)
{
    // TODO: 实现项目保存
    QMessageBox::information(this, "保存", "项目保存功能待实现");
    return false;
}

bool MainWindow::loadProject(const QString& filename)
{
    // TODO: 实现项目加载
    QMessageBox::information(this, "加载", "项目加载功能待实现");
    return false;
}

void MainWindow::clearProject()
{
    // TODO: 清除项目数据
    if (m_car) {
        m_car->setPosition(QPointF(0, 0));
        m_car->setRotation(0);
        m_car->stop();
    }
    
    if (m_road) {
        m_road->clearObstacles();
    }
}

MainWindow::SimulationState MainWindow::getSimulationState() const
{
    if (!m_simulationRunning) {
        return STOPPED;
    } else if (m_simulationPaused) {
        return PAUSED;
    } else {
        return RUNNING;
    }
}

void MainWindow::setSimulationState(SimulationState state)
{
    switch (state) {
    case STOPPED:
        stopSimulation();
        break;
    case RUNNING:
        startSimulation();
        break;
    case PAUSED:
        pauseSimulation();
        break;
    }
}

// 赛道选择槽函数实现

void MainWindow::selectTrackStraight()
{
    // 停止当前仿真
    if (m_simulationRunning) {
        stopSimulation();
    }
    
    // 创建直线赛道
    m_road->createStraightRoad(QPointF(-500, 0), QPointF(500, 0), 30.0f);
    
    // 重置小车位置
    m_car->setPosition(QPointF(-200, 0));
    m_car->setRotation(0);
    m_car->stop();
    
    // 更新OpenGL显示
    if (m_glWidget) {
        m_glWidget->fitToScreen();
        m_glWidget->update();
    }
    
    statusBar()->showMessage("已切换到：直线赛道", 3000);
}

void MainWindow::selectTrackRightAngle()
{
    if (m_simulationRunning) {
        stopSimulation();
    }
    
    // 创建直角弯道（右转）
    m_road->createRightAngleTurn(QPointF(-300, -50), 30.0f, true);
    
    m_car->setPosition(QPointF(-250, -50));
    m_car->setRotation(0);
    m_car->stop();
    
    if (m_glWidget) {
        m_glWidget->fitToScreen();
        m_glWidget->update();
    }
    
    statusBar()->showMessage("已切换到：直角弯道（右转90°）", 3000);
}

void MainWindow::selectTrackUTurn()
{
    if (m_simulationRunning) {
        stopSimulation();
    }
    
    // 创建U型弯道
    m_road->createUTurn(QPointF(-200, -100), 30.0f, 100.0f, true);
    
    m_car->setPosition(QPointF(-150, -100));
    m_car->setRotation(0);
    m_car->stop();
    
    if (m_glWidget) {
        m_glWidget->fitToScreen();
        m_glWidget->update();
    }
    
    statusBar()->showMessage("已切换到：U型弯道（180°掉头）", 3000);
}

void MainWindow::selectTrackSharpTurn()
{
    if (m_simulationRunning) {
        stopSimulation();
    }
    
    // 创建急转弯道（60度）
    m_road->createSharpTurn(QPointF(-300, 0), 30.0f, 60.0f, true);
    
    m_car->setPosition(QPointF(-250, 0));
    m_car->setRotation(0);
    m_car->stop();
    
    if (m_glWidget) {
        m_glWidget->fitToScreen();
        m_glWidget->update();
    }
    
    statusBar()->showMessage("已切换到：急转弯道（60°）", 3000);
}

void MainWindow::selectTrackMultipleS()
{
    if (m_simulationRunning) {
        stopSimulation();
    }
    
    // 创建多重S弯（3个S弯）
    m_road->createMultipleSCurve(QPointF(-400, 0), QPointF(400, 0), 30.0f, 3);
    
    m_car->setPosition(QPointF(-350, 0));
    m_car->setRotation(0);
    m_car->stop();
    
    if (m_glWidget) {
        m_glWidget->fitToScreen();
        m_glWidget->update();
    }
    
    statusBar()->showMessage("已切换到：多重S弯（3组）", 3000);
}

void MainWindow::selectTrackOval()
{
    if (m_simulationRunning) {
        stopSimulation();
    }
    
    // 创建椭圆赛道
    m_road->createOvalTrack(QPointF(0, 0), 600.0f, 300.0f, 30.0f);
    
    m_car->setPosition(QPointF(300, 0));
    m_car->setRotation(M_PI);  // 朝左
    m_car->stop();
    
    if (m_glWidget) {
        m_glWidget->fitToScreen();
        m_glWidget->update();
    }
    
    statusBar()->showMessage("已切换到：椭圆赛道", 3000);
}

void MainWindow::selectTrackComplex()
{
    if (m_simulationRunning) {
        stopSimulation();
    }
    
    // 创建复杂综合赛道
    m_road->createComplexTrack(QPointF(-300, -200), 30.0f);
    
    m_car->setPosition(QPointF(-250, -200));
    m_car->setRotation(0);
    m_car->stop();
    
    if (m_glWidget) {
        m_glWidget->fitToScreen();
        m_glWidget->update();
    }
    
    statusBar()->showMessage("已切换到：综合复杂赛道（包含直角弯+S弯）", 3000);
}

void MainWindow::selectTrackZigzag()
{
    if (m_simulationRunning) {
        stopSimulation();
    }
    
    // 创建之字形赛道
    m_road->createZigzagTrack(QPointF(-400, 0), 30.0f, 6, 80.0f);
    
    m_car->setPosition(QPointF(-350, 0));
    m_car->setRotation(0);
    m_car->stop();
    
    if (m_glWidget) {
        m_glWidget->fitToScreen();
        m_glWidget->update();
    }
    
    statusBar()->showMessage("已切换到：之字形赛道（6个弯）", 3000);
}
