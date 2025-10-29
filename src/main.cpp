#include <QApplication>
#include <QStyleFactory>
#include <QDir>
#include <QStandardPaths>
#include <QLoggingCategory>
#include <iostream>

#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    
    // 设置应用程序信息
    app.setApplicationName("Car Simulator");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("CarSim");
    app.setOrganizationDomain("carsim.local");
    
    // 设置应用程序样式
    app.setStyle(QStyleFactory::create("Fusion"));
    
    // 设置暗色主题
    QPalette darkPalette;
    darkPalette.setColor(QPalette::Window, QColor(53, 53, 53));
    darkPalette.setColor(QPalette::WindowText, Qt::white);
    darkPalette.setColor(QPalette::Base, QColor(25, 25, 25));
    darkPalette.setColor(QPalette::AlternateBase, QColor(53, 53, 53));
    darkPalette.setColor(QPalette::ToolTipBase, Qt::white);
    darkPalette.setColor(QPalette::ToolTipText, Qt::white);
    darkPalette.setColor(QPalette::Text, Qt::white);
    darkPalette.setColor(QPalette::Button, QColor(53, 53, 53));
    darkPalette.setColor(QPalette::ButtonText, Qt::white);
    darkPalette.setColor(QPalette::BrightText, Qt::red);
    darkPalette.setColor(QPalette::Link, QColor(42, 130, 218));
    darkPalette.setColor(QPalette::Highlight, QColor(42, 130, 218));
    darkPalette.setColor(QPalette::HighlightedText, Qt::black);
    app.setPalette(darkPalette);
    
    // 设置全局样式表
    QString styleSheet = R"(
        QMainWindow {
            background-color: #2b2b2b;
        }
        
        QMenuBar {
            background-color: #3c3c3c;
            color: white;
            border: 1px solid #555;
        }
        
        QMenuBar::item {
            background-color: transparent;
            padding: 4px 8px;
        }
        
        QMenuBar::item:selected {
            background-color: #555;
        }
        
        QMenu {
            background-color: #3c3c3c;
            color: white;
            border: 1px solid #555;
        }
        
        QMenu::item:selected {
            background-color: #555;
        }
        
        QToolBar {
            background-color: #3c3c3c;
            border: 1px solid #555;
            spacing: 2px;
        }
        
        QToolButton {
            background-color: transparent;
            border: none;
            padding: 4px;
        }
        
        QToolButton:hover {
            background-color: #555;
        }
        
        QToolButton:pressed {
            background-color: #666;
        }
        
        QStatusBar {
            background-color: #3c3c3c;
            color: white;
            border-top: 1px solid #555;
        }
        
        QDockWidget {
            background-color: #2b2b2b;
            color: white;
            border: 1px solid #555;
            titlebar-close-icon: url(close.png);
            titlebar-normal-icon: url(float.png);
        }
        
        QDockWidget::title {
            background-color: #3c3c3c;
            padding: 4px;
            border-bottom: 1px solid #555;
        }
        
        QTabWidget::pane {
            border: 1px solid #555;
            background-color: #2b2b2b;
        }
        
        QTabBar::tab {
            background-color: #3c3c3c;
            color: white;
            border: 1px solid #555;
            padding: 4px 8px;
            margin-right: 2px;
        }
        
        QTabBar::tab:selected {
            background-color: #555;
        }
        
        QGroupBox {
            background-color: #2b2b2b;
            color: white;
            border: 2px solid #555;
            border-radius: 5px;
            margin-top: 10px;
            padding-top: 10px;
        }
        
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 10px;
            padding: 0 5px 0 5px;
        }
        
        QPushButton {
            background-color: #404040;
            color: white;
            border: 1px solid #555;
            padding: 4px 8px;
            border-radius: 3px;
        }
        
        QPushButton:hover {
            background-color: #505050;
        }
        
        QPushButton:pressed {
            background-color: #606060;
        }
        
        QPushButton:disabled {
            background-color: #303030;
            color: #808080;
        }
        
        QSlider::groove:horizontal {
            border: 1px solid #555;
            height: 8px;
            background-color: #404040;
            border-radius: 4px;
        }
        
        QSlider::handle:horizontal {
            background-color: #888;
            border: 1px solid #555;
            width: 16px;
            margin: -4px 0;
            border-radius: 8px;
        }
        
        QSpinBox, QDoubleSpinBox {
            background-color: #404040;
            color: white;
            border: 1px solid #555;
            padding: 2px;
        }
        
        QComboBox {
            background-color: #404040;
            color: white;
            border: 1px solid #555;
            padding: 2px;
        }
        
        QComboBox::drop-down {
            border: none;
        }
        
        QComboBox::down-arrow {
            image: url(down_arrow.png);
            width: 12px;
            height: 12px;
        }
        
        QCheckBox {
            color: white;
        }
        
        QCheckBox::indicator {
            width: 16px;
            height: 16px;
            background-color: #404040;
            border: 1px solid #555;
            border-radius: 2px;
        }
        
        QCheckBox::indicator:checked {
            background-color: #42a5f5;
            border-color: #42a5f5;
        }
        
        QLabel {
            color: white;
        }
        
        QTextEdit {
            background-color: #1e1e1e;
            color: white;
            border: 1px solid #555;
            font-family: "Consolas", "Monaco", monospace;
        }
        
        QTableWidget {
            background-color: #2b2b2b;
            color: white;
            border: 1px solid #555;
            gridline-color: #555;
        }
        
        QTableWidget::item {
            padding: 4px;
        }
        
        QTableWidget::item:selected {
            background-color: #42a5f5;
        }
        
        QHeaderView::section {
            background-color: #3c3c3c;
            color: white;
            border: 1px solid #555;
            padding: 4px;
        }
    )";
    
    app.setStyleSheet(styleSheet);
    
    // 创建应用程序数据目录
    QString appDataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(appDataPath);
    
    // 设置日志
    QLoggingCategory::setFilterRules("*.debug=false");
    
    try {
        // 创建主窗口
        MainWindow window;
        window.show();
        
        // 运行应用程序
        return app.exec();
    }
    catch (const std::exception& e) {
        std::cerr << "Application error: " << e.what() << std::endl;
        return -1;
    }
    catch (...) {
        std::cerr << "Unknown application error" << std::endl;
        return -1;
    }
}
