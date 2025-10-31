#ifndef BASERENDERER_H
#define BASERENDERER_H

#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QMatrix4x4>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>

class Car;
class Road;

// 渲染器基类接口
class BaseRenderer : protected QOpenGLFunctions
{
public:
    virtual ~BaseRenderer() = default;
    
    // 初始化
    virtual void initialize() = 0;
    virtual void cleanup() = 0;
    
    // 渲染
    virtual void render(int width, int height) = 0;
    virtual void resize(int width, int height) = 0;
    
    // 鼠标事件
    virtual void mousePressEvent(QMouseEvent* event, int width, int height) = 0;
    virtual void mouseMoveEvent(QMouseEvent* event, int width, int height) = 0;
    virtual void mouseReleaseEvent(QMouseEvent* event, int width, int height) = 0;
    virtual void wheelEvent(QWheelEvent* event) = 0;
    
    // 键盘事件
    virtual void keyPressEvent(QKeyEvent* event) = 0;
    
    // 场景对象
    virtual void setCar(Car* car) = 0;
    virtual void setRoad(Road* road) = 0;
    
    // 视图控制
    virtual void resetView() = 0;
    virtual void zoomIn() = 0;
    virtual void zoomOut() = 0;
    virtual void fitToScreen() = 0;
    
    // 渲染选项
    virtual void setShowGrid(bool show) = 0;
    virtual void setShowSensors(bool show) = 0;
    virtual void setShowSensorRays(bool show) = 0;
    virtual void setShowCoordinates(bool show) = 0;
    
    virtual bool getShowGrid() const = 0;
    virtual bool getShowSensors() const = 0;
    virtual bool getShowSensorRays() const = 0;
    virtual bool getShowCoordinates() const = 0;
};

#endif // BASERENDERER_H

