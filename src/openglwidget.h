#ifndef OPENGLWIDGET_H
#define OPENGLWIDGET_H

#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QTimer>
#include <QMouseEvent>
#include <QWheelEvent>

class Car;
class Road;
class BaseRenderer;
class Renderer2D;
class Renderer3D;

/**
 * OpenGLWidget - 渲染器管理器
 * 负责在2D和3D渲染器之间切换，并将事件分发给当前激活的渲染器
 */
class OpenGLWidget : public QOpenGLWidget, protected QOpenGLFunctions
{
    Q_OBJECT

public:
    explicit OpenGLWidget(QWidget *parent = nullptr);
    ~OpenGLWidget();
    
    // 场景对象
    void setCar(Car* car);
    void setRoad(Road* road);
    
    // 视图控制
    void resetView();
    void zoomIn();
    void zoomOut();
    void fitToScreen();
    
    // 渲染选项
    void setShowGrid(bool show);
    void setShowSensors(bool show);
    void setShowSensorRays(bool show);
    void setShowCoordinates(bool show);
    
    bool getShowGrid() const;
    bool getShowSensors() const;
    bool getShowSensorRays() const;
    bool getShowCoordinates() const;
    
    // 3D模式切换
    void set3DMode(bool enabled);
    bool is3DMode() const { return m_3DMode; }
    void reset3DView();

protected:
    // OpenGL事件
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;
    
    // 鼠标事件
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    
    // 键盘事件
    void keyPressEvent(QKeyEvent* event) override;

public slots:
    void startAnimation();
    void stopAnimation();
    void setAnimationSpeed(float speed);

signals:
    void frameRendered();

private:
    // 场景对象
    Car* m_car;
    Road* m_road;
    
    // 渲染器（2D和3D完全独立）
    Renderer2D* m_renderer2D;
    Renderer3D* m_renderer3D;
    BaseRenderer* m_currentRenderer;  // 当前激活的渲染器
    
    // 模式标志
    bool m_3DMode;
    
    // 动画
    QTimer* m_animationTimer;
    float m_animationSpeed;
    
    // 获取当前激活的渲染器
    BaseRenderer* getActiveRenderer();
    BaseRenderer* getActiveRenderer() const;
};

#endif // OPENGLWIDGET_H
