#ifndef RENDERER2D_H
#define RENDERER2D_H

#include "baserenderer.h"
#include <QPointF>
#include <QVector3D>
#include <QColor>

class Car;
class Road;

// 2D渲染器 - 处理所有2D相关逻辑
class Renderer2D : public BaseRenderer
{
public:
    Renderer2D();
    ~Renderer2D() override;
    
    // 基类接口实现
    void initialize() override;
    void cleanup() override;
    void render(int width, int height) override;
    void resize(int width, int height) override;
    
    // 鼠标事件
    void mousePressEvent(QMouseEvent* event, int width, int height) override;
    void mouseMoveEvent(QMouseEvent* event, int width, int height) override;
    void mouseReleaseEvent(QMouseEvent* event, int width, int height) override;
    void wheelEvent(QWheelEvent* event) override;
    
    // 键盘事件
    void keyPressEvent(QKeyEvent* event) override;
    
    // 场景对象
    void setCar(Car* car) override { m_car = car; }
    void setRoad(Road* road) override { m_road = road; }
    
    // 视图控制
    void resetView() override;
    void zoomIn() override;
    void zoomOut() override;
    void fitToScreen() override;
    
    // 渲染选项
    void setShowGrid(bool show) override { m_showGrid = show; }
    void setShowSensors(bool show) override { m_showSensors = show; }
    void setShowSensorRays(bool show) override { m_showSensorRays = show; }
    void setShowCoordinates(bool show) override { m_showCoordinates = show; }
    
    bool getShowGrid() const override { return m_showGrid; }
    bool getShowSensors() const override { return m_showSensors; }
    bool getShowSensorRays() const override { return m_showSensorRays; }
    bool getShowCoordinates() const override { return m_showCoordinates; }
    
    // 光标设置回调
    void setCursorCallback(std::function<void(Qt::CursorShape)> callback) { m_setCursorCallback = callback; }
    void setUpdateCallback(std::function<void()> callback) { m_updateCallback = callback; }

private:
    // 场景对象
    Car* m_car;
    Road* m_road;
    
    // 相机参数
    QMatrix4x4 m_projectionMatrix;
    QMatrix4x4 m_viewMatrix;
    float m_zoom;
    QPointF m_pan;
    QPointF m_lastMousePos;
    bool m_mousePressed;
    
    // 小车拖拽
    bool m_draggingCar;
    bool m_carSelected;
    
    // 着色器
    QOpenGLShaderProgram* m_basicShader;
    QOpenGLShaderProgram* m_lineShader;
    QOpenGLShaderProgram* m_gridShader;
    
    // 渲染选项
    bool m_showGrid;
    bool m_showSensors;
    bool m_showSensorRays;
    bool m_showCoordinates;
    
    // 回调函数
    std::function<void(Qt::CursorShape)> m_setCursorCallback;
    std::function<void()> m_updateCallback;
    
    // 着色器方法
    void createShaders();
    void setupBasicShader();
    void setupLineShader();
    void setupGridShader();
    
    // 渲染方法
    void renderGrid();
    void renderRoad();
    void renderCar();
    void renderSensors();
    void renderSensorRays();
    void renderCoordinates();
    
    // 辅助方法
    void drawLine(const QVector3D& start, const QVector3D& end, const QColor& color, float width = 1.0f);
    void drawRectangle(const QVector3D& center, float width, float height, const QColor& color);
    void drawCircle(const QVector3D& center, float radius, const QColor& color, int segments = 32);
    
    // 坐标转换
    QVector3D screenToWorld(const QVector3D& screenPos, int width, int height) const;
    
    // 着色器工具
    void setUniformMatrix(QOpenGLShaderProgram* shader, const char* name, const QMatrix4x4& matrix);
    void setUniformColor(QOpenGLShaderProgram* shader, const char* name, const QColor& color);
};

#endif // RENDERER2D_H
