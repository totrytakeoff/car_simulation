#include "openglwidget.h"
#include "renderer2d.h"
#include "renderer3d.h"
#include "car.h"
#include "road.h"
#include <QKeyEvent>

OpenGLWidget::OpenGLWidget(QWidget *parent)
    : QOpenGLWidget(parent)
    , m_car(nullptr)
    , m_road(nullptr)
    , m_renderer2D(nullptr)
    , m_renderer3D(nullptr)
    , m_currentRenderer(nullptr)
    , m_3DMode(false)
    , m_animationTimer(new QTimer(this))
    , m_animationSpeed(1.0f)
{
    setFocusPolicy(Qt::StrongFocus);
    
    // 设置动画定时器
    connect(m_animationTimer, &QTimer::timeout, this, [this]() {
        update();
    });
}

OpenGLWidget::~OpenGLWidget()
{
    makeCurrent();
    delete m_renderer2D;
    delete m_renderer3D;
    doneCurrent();
}

void OpenGLWidget::initializeGL()
{
    initializeOpenGLFunctions();
    
    // 创建2D渲染器
    m_renderer2D = new Renderer2D();
    m_renderer2D->initialize();
    m_renderer2D->setCar(m_car);
    m_renderer2D->setRoad(m_road);
    
    // 设置回调函数
    m_renderer2D->setCursorCallback([this](Qt::CursorShape shape) {
        setCursor(shape);
    });
    m_renderer2D->setUpdateCallback([this]() {
        update();
    });
    
    // 创建3D渲染器
    m_renderer3D = new Renderer3D();
    m_renderer3D->initialize();
    m_renderer3D->setCar(m_car);
    m_renderer3D->setRoad(m_road);
    
    // 设置回调函数
    m_renderer3D->setCursorCallback([this](Qt::CursorShape shape) {
        setCursor(shape);
    });
    m_renderer3D->setUpdateCallback([this]() {
        update();
    });
    
    // 默认使用2D渲染器
    m_currentRenderer = m_renderer2D;
}

void OpenGLWidget::resizeGL(int w, int h)
{
    if (m_renderer2D) m_renderer2D->resize(w, h);
    if (m_renderer3D) m_renderer3D->resize(w, h);
}

void OpenGLWidget::paintGL()
{
    BaseRenderer* renderer = getActiveRenderer();
    if (renderer) {
        renderer->render(width(), height());
    }
    
    emit frameRendered();
}

// 场景对象
void OpenGLWidget::setCar(Car* car)
{
    m_car = car;
    if (m_renderer2D) m_renderer2D->setCar(car);
    if (m_renderer3D) m_renderer3D->setCar(car);
}

void OpenGLWidget::setRoad(Road* road)
{
    m_road = road;
    if (m_renderer2D) m_renderer2D->setRoad(road);
    if (m_renderer3D) m_renderer3D->setRoad(road);
}

// 视图控制
void OpenGLWidget::resetView()
{
    BaseRenderer* renderer = getActiveRenderer();
    if (renderer) renderer->resetView();
}

void OpenGLWidget::zoomIn()
{
    BaseRenderer* renderer = getActiveRenderer();
    if (renderer) renderer->zoomIn();
}

void OpenGLWidget::zoomOut()
{
    BaseRenderer* renderer = getActiveRenderer();
    if (renderer) renderer->zoomOut();
}

void OpenGLWidget::fitToScreen()
{
    BaseRenderer* renderer = getActiveRenderer();
    if (renderer) renderer->fitToScreen();
}

// 渲染选项
void OpenGLWidget::setShowGrid(bool show)
{
    if (m_renderer2D) m_renderer2D->setShowGrid(show);
    if (m_renderer3D) m_renderer3D->setShowGrid(show);
    update();
}

void OpenGLWidget::setShowSensors(bool show)
{
    if (m_renderer2D) m_renderer2D->setShowSensors(show);
    if (m_renderer3D) m_renderer3D->setShowSensors(show);
    update();
}

void OpenGLWidget::setShowSensorRays(bool show)
{
    if (m_renderer2D) m_renderer2D->setShowSensorRays(show);
    if (m_renderer3D) m_renderer3D->setShowSensorRays(show);
    update();
}

void OpenGLWidget::setShowCoordinates(bool show)
{
    if (m_renderer2D) m_renderer2D->setShowCoordinates(show);
    if (m_renderer3D) m_renderer3D->setShowCoordinates(show);
    update();
}

bool OpenGLWidget::getShowGrid() const
{
    BaseRenderer* renderer = getActiveRenderer();
    return renderer ? renderer->getShowGrid() : true;
}

bool OpenGLWidget::getShowSensors() const
{
    BaseRenderer* renderer = getActiveRenderer();
    return renderer ? renderer->getShowSensors() : true;
}

bool OpenGLWidget::getShowSensorRays() const
{
    BaseRenderer* renderer = getActiveRenderer();
    return renderer ? renderer->getShowSensorRays() : true;
}

bool OpenGLWidget::getShowCoordinates() const
{
    BaseRenderer* renderer = getActiveRenderer();
    return renderer ? renderer->getShowCoordinates() : false;
}

// 3D模式切换
void OpenGLWidget::set3DMode(bool enabled)
{
    m_3DMode = enabled;
    m_currentRenderer = enabled ? static_cast<BaseRenderer*>(m_renderer3D) 
                                 : static_cast<BaseRenderer*>(m_renderer2D);
    update();
}

void OpenGLWidget::reset3DView()
{
    if (m_renderer3D) {
        m_renderer3D->resetView();
    }
}

// 鼠标事件
void OpenGLWidget::mousePressEvent(QMouseEvent* event)
{
    BaseRenderer* renderer = getActiveRenderer();
    if (renderer) {
        renderer->mousePressEvent(event, width(), height());
    }
}

void OpenGLWidget::mouseMoveEvent(QMouseEvent* event)
{
    BaseRenderer* renderer = getActiveRenderer();
    if (renderer) {
        renderer->mouseMoveEvent(event, width(), height());
    }
}

void OpenGLWidget::mouseReleaseEvent(QMouseEvent* event)
{
    BaseRenderer* renderer = getActiveRenderer();
    if (renderer) {
        renderer->mouseReleaseEvent(event, width(), height());
    }
}

void OpenGLWidget::wheelEvent(QWheelEvent* event)
{
    BaseRenderer* renderer = getActiveRenderer();
    if (renderer) {
        renderer->wheelEvent(event);
    }
}

void OpenGLWidget::keyPressEvent(QKeyEvent* event)
{
    BaseRenderer* renderer = getActiveRenderer();
    if (renderer) {
        renderer->keyPressEvent(event);
    }
}

// 动画控制
void OpenGLWidget::startAnimation()
{
    m_animationTimer->start(16); // ~60 FPS
}

void OpenGLWidget::stopAnimation()
{
    m_animationTimer->stop();
}

void OpenGLWidget::setAnimationSpeed(float speed)
{
    m_animationSpeed = speed;
}

// 获取当前激活的渲染器
BaseRenderer* OpenGLWidget::getActiveRenderer()
{
    return m_currentRenderer;
}

// 兼容const版本
BaseRenderer* OpenGLWidget::getActiveRenderer() const
{
    return m_currentRenderer;
}
