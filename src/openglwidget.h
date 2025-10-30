#ifndef OPENGLWIDGET_H
#define OPENGLWIDGET_H

#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QMatrix4x4>
#include <QTimer>
#include <QMouseEvent>
#include <QWheelEvent>

class Car;
class Road;

class OpenGLWidget : public QOpenGLWidget, protected QOpenGLFunctions
{
    Q_OBJECT

public:
    explicit OpenGLWidget(QWidget *parent = nullptr);
    ~OpenGLWidget();
    
    // 设置场景对象
    void setCar(Car* car);
    void setRoad(Road* road);
    
    // 视图控制
    void resetView();
    void zoomIn();
    void zoomOut();
    void fitToScreen();
    
    // 渲染选项
    void setShowGrid(bool show) { m_showGrid = show; update(); }
    void setShowSensors(bool show) { m_showSensors = show; update(); }
    void setShowSensorRays(bool show) { m_showSensorRays = show; update(); }
    void setShowCoordinates(bool show) { m_showCoordinates = show; update(); }
    
    bool getShowGrid() const { return m_showGrid; }
    bool getShowSensors() const { return m_showSensors; }
    bool getShowSensorRays() const { return m_showSensorRays; }
    bool getShowCoordinates() const { return m_showCoordinates; }

protected:
    // OpenGL 事件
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
    
    // 相机参数
    QMatrix4x4 m_projectionMatrix;
    QMatrix4x4 m_viewMatrix;
    QMatrix4x4 m_modelMatrix;
    float m_zoom;
    QPointF m_pan;
    QPointF m_lastMousePos;
    bool m_mousePressed;
    
    // 小车拖拽和选中
    bool m_draggingCar;
    QPointF m_carDragOffset;
    bool m_carSelected;  // 小车是否被选中
    
    // 着色器程序
    QOpenGLShaderProgram* m_basicShader;
    QOpenGLShaderProgram* m_lineShader;
    QOpenGLShaderProgram* m_gridShader;
    
    // 渲染选项
    bool m_showGrid;
    bool m_showSensors;
    bool m_showSensorRays;
    bool m_showCoordinates;
    
    // 动画
    QTimer* m_animationTimer;
    float m_animationSpeed;
    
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
    void drawPolygon(const QVector<QVector3D>& vertices, const QColor& color);
    
    // 坐标转换
    QVector3D worldToScreen(const QVector3D& worldPos) const;
    QVector3D screenToWorld(const QVector3D& screenPos) const;
    
    // 着色器工具
    void setUniformMatrix(QOpenGLShaderProgram* shader, const char* name, const QMatrix4x4& matrix);
    void setUniformVector(QOpenGLShaderProgram* shader, const char* name, const QVector3D& vector);
    void setUniformColor(QOpenGLShaderProgram* shader, const char* name, const QColor& color);
    void setUniformFloat(QOpenGLShaderProgram* shader, const char* name, float value);
};

#endif // OPENGLWIDGET_H
