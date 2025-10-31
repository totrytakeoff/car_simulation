#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMenuBar>
#include <QStatusBar>
#include <QToolBar>
#include <QSplitter>
#include <QDockWidget>
#include <QAction>
#include <QTimer>
#include <QLabel>
#include <QProgressBar>
#include <QFileDialog>
#include <QMessageBox>
#include <QCloseEvent>

class OpenGLWidget;
class ControlPanel;
class DataDisplay;
class Car;
class Road;
class SizeConfigDialog;
class ControlAlgorithm;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    // 文件菜单
    void newProject();
    void openProject();
    void saveProject();
    void saveProjectAs();
    void exportData();
    void importRoad();
    void exit();
    
    // 编辑菜单
    void undo();
    void redo();
    void resetView();
    void clearLog();
    
    // 视图菜单
    void toggleControlPanel();
    void toggleDataDisplay();
    void toggleFullscreen();
    void zoomIn();
    void zoomOut();
    void fitToScreen();
    void showSizeConfigDialog();
    void toggle3DMode();
    
    // 仿真菜单
    void startSimulation();
    void stopSimulation();
    void pauseSimulation();
    void resetSimulation();
    void stepSimulation();
    
    // 帮助菜单
    void about();
    void help();
    
    // 赛道选择
    void selectTrackStraight();
    void selectTrackRightAngle();
    void selectTrackUTurn();
    void selectTrackSharpTurn();
    void selectTrackMultipleS();
    void selectTrackOval();
    void selectTrackComplex();
    void selectTrackZigzag();
    
    // 工具栏
    void onSimulationStateChanged();
    void updateStatusBar();
    
    // 定时器更新
    void updateSimulation();

private:
    // 核心组件
    Car* m_car;
    Road* m_road;
    OpenGLWidget* m_glWidget;
    ControlPanel* m_controlPanel;
    DataDisplay* m_dataDisplay;
    ControlAlgorithm* m_controlAlgorithm;
    
    // UI组件
    QSplitter* m_mainSplitter;
    QSplitter* m_rightSplitter;
    QDockWidget* m_controlDock;
    QDockWidget* m_dataDock;
    
    // 菜单和工具栏
    QMenuBar* m_menuBar;
    QStatusBar* m_statusBar;
    QToolBar* m_fileToolBar;
    QToolBar* m_simulationToolBar;
    QToolBar* m_viewToolBar;
    
    // 菜单
    QMenu* m_fileMenu;
    QMenu* m_editMenu;
    QMenu* m_viewMenu;
    QMenu* m_trackMenu;
    QMenu* m_simulationMenu;
    QMenu* m_helpMenu;
    
    // 动作
    QAction* m_newAct;
    QAction* m_openAct;
    QAction* m_saveAct;
    QAction* m_saveAsAct;
    QAction* m_exportDataAct;
    QAction* m_importRoadAct;
    QAction* m_exitAct;
    
    QAction* m_undoAct;
    QAction* m_redoAct;
    QAction* m_resetViewAct;
    QAction* m_clearLogAct;
    
    QAction* m_toggleControlPanelAct;
    QAction* m_toggleDataDisplayAct;
    QAction* m_fullscreenAct;
    QAction* m_zoomInAct;
    QAction* m_zoomOutAct;
    QAction* m_fitToScreenAct;
    QAction* m_sizeConfigAct;
    QAction* m_toggle3DAct;
    
    QAction* m_startAct;
    QAction* m_stopAct;
    QAction* m_pauseAct;
    QAction* m_resetAct;
    QAction* m_stepAct;
    
    QAction* m_aboutAct;
    QAction* m_helpAct;
    
    // 状态栏组件
    QLabel* m_statusLabel;
    QLabel* m_positionLabel;
    QLabel* m_speedLabel;
    QLabel* m_timeLabel;
    QProgressBar* m_progressBar;
    
    // 仿真控制
    QTimer* m_simulationTimer;
    bool m_simulationRunning;
    bool m_simulationPaused;
    float m_simulationTime;
    float m_timeStep;
    
    // 文件管理
    QString m_currentProjectFile;
    bool m_projectModified;
    
    // 初始化方法
    void setupUI();
    void setupMenuBar();
    void setupToolBar();
    void setupStatusBar();
    void setupDockWidgets();
    void setupCentralWidget();
    
    void createObjects();
    void connectSignals();
    
    // 辅助方法
    void updateWindowTitle();
    void updateSimulationActions();
    void loadSettings();
    void saveSettings();
    
    // 文件操作
    bool saveProject(const QString& filename);
    bool loadProject(const QString& filename);
    void clearProject();
    
    // 状态管理
    enum SimulationState {
        STOPPED,
        RUNNING,
        PAUSED
    };
    
    SimulationState getSimulationState() const;
    void setSimulationState(SimulationState state);
};

#endif // MAINWINDOW_H
