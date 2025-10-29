#include "openglwidget.h"
#include "car.h"
#include "road.h"
#include <QtMath>
#include <QOpenGLShader>
#include <QMouseEvent>

OpenGLWidget::OpenGLWidget(QWidget *parent)
    : QOpenGLWidget(parent)
    , m_car(nullptr)
    , m_road(nullptr)
    , m_zoom(1.0f)
    , m_pan(0, 0)
    , m_mousePressed(false)
    , m_basicShader(nullptr)
    , m_lineShader(nullptr)
    , m_gridShader(nullptr)
    , m_showGrid(true)
    , m_showSensors(true)
    , m_showSensorRays(true)
    , m_showCoordinates(false)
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
    delete m_basicShader;
    delete m_lineShader;
    delete m_gridShader;
    doneCurrent();
}

void OpenGLWidget::setCar(Car* car)
{
    m_car = car;
    update();
}

void OpenGLWidget::setRoad(Road* road)
{
    m_road = road;
    update();
}

void OpenGLWidget::resetView()
{
    m_zoom = 1.0f;
    m_pan = QPointF(0, 0);
    update();
}

void OpenGLWidget::zoomIn()
{
    m_zoom *= 1.2f;
    m_zoom = qBound(0.1f, m_zoom, 10.0f);
    update();
}

void OpenGLWidget::zoomOut()
{
    m_zoom /= 1.2f;
    m_zoom = qBound(0.1f, m_zoom, 10.0f);
    update();
}

void OpenGLWidget::fitToScreen()
{
    if (!m_car && !m_road) {
        return;
    }
    
    // 计算场景边界
    QRectF sceneBounds;
    
    if (m_road && m_road->getCenterLine().size() > 0) {
        QPolygonF centerLine = m_road->getCenterLine();
        for (const QPointF& point : centerLine) {
            sceneBounds = sceneBounds.united(QRectF(point, point));
        }
    }
    
    if (m_car) {
        QPointF carPos = m_car->getPosition();
        float carSize = qMax(m_car->getWidth(), m_car->getHeight());
        QRectF carBounds(carPos.x() - carSize, carPos.y() - carSize, 
                        carSize * 2, carSize * 2);
        sceneBounds = sceneBounds.united(carBounds);
    }
    
    if (sceneBounds.isValid()) {
        // 计算合适的缩放比例
        float scaleX = width() / sceneBounds.width();
        float scaleY = height() / sceneBounds.height();
        m_zoom = qMin(scaleX, scaleY) * 0.8f; // 留一些边距
        
        // 居中显示
        m_pan = -sceneBounds.center();
        update();
    }
}

void OpenGLWidget::initializeGL()
{
    initializeOpenGLFunctions();
    
    // 设置背景颜色
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    
    // 启用混合
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    // 创建着色器
    createShaders();
}

void OpenGLWidget::resizeGL(int w, int h)
{
    glViewport(0, 0, w, h);
    
    // 更新投影矩阵
    m_projectionMatrix.setToIdentity();
    m_projectionMatrix.ortho(-w/2, w/2, -h/2, h/2, -1, 1);
}

void OpenGLWidget::paintGL()
{
    glClear(GL_COLOR_BUFFER_BIT);
    
    // 设置视图矩阵
    m_viewMatrix.setToIdentity();
    m_viewMatrix.scale(m_zoom);
    m_viewMatrix.translate(m_pan.x(), m_pan.y(), 0);
    
    // 渲染场景
    if (m_showGrid) {
        renderGrid();
    }
    
    if (m_road) {
        renderRoad();
    }
    
    if (m_car) {
        renderCar();
        
        if (m_showSensors) {
            renderSensors();
        }
        
        if (m_showSensorRays) {
            renderSensorRays();
        }
    }
    
    if (m_showCoordinates) {
        renderCoordinates();
    }
    
    emit frameRendered();
}

void OpenGLWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        m_mousePressed = true;
        m_lastMousePos = event->pos();
        setCursor(Qt::ClosedHandCursor);
    }
}

void OpenGLWidget::mouseMoveEvent(QMouseEvent* event)
{
    if (m_mousePressed) {
        QPointF currentPos = event->pos();
        QPointF delta = currentPos - m_lastMousePos;
        
        // 平移视图
        m_pan += delta / m_zoom;
        
        m_lastMousePos = currentPos;
        update();
    }
}

void OpenGLWidget::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        m_mousePressed = false;
        setCursor(Qt::ArrowCursor);
    }
}

void OpenGLWidget::wheelEvent(QWheelEvent* event)
{
    float delta = event->angleDelta().y() / 120.0f;
    
    if (delta > 0) {
        zoomIn();
    } else {
        zoomOut();
    }
}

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
    m_animationSpeed = qMax(0.1f, speed);
}

void OpenGLWidget::createShaders()
{
    setupBasicShader();
    setupLineShader();
    setupGridShader();
}

void OpenGLWidget::setupBasicShader()
{
    m_basicShader = new QOpenGLShaderProgram(this);
    
    const char* vertexShaderSource = R"(
        #version 330 core
        layout (location = 0) in vec3 aPos;
        uniform mat4 projection;
        uniform mat4 view;
        uniform mat4 model;
        void main()
        {
            gl_Position = projection * view * model * vec4(aPos, 1.0);
        }
    )";
    
    const char* fragmentShaderSource = R"(
        #version 330 core
        uniform vec4 color;
        out vec4 FragColor;
        void main()
        {
            FragColor = color;
        }
    )";
    
    m_basicShader->addShaderFromSourceCode(QOpenGLShader::Vertex, vertexShaderSource);
    m_basicShader->addShaderFromSourceCode(QOpenGLShader::Fragment, fragmentShaderSource);
    m_basicShader->link();
}

void OpenGLWidget::setupLineShader()
{
    m_lineShader = new QOpenGLShaderProgram(this);
    
    const char* vertexShaderSource = R"(
        #version 330 core
        layout (location = 0) in vec3 aPos;
        uniform mat4 projection;
        uniform mat4 view;
        uniform mat4 model;
        void main()
        {
            gl_Position = projection * view * model * vec4(aPos, 1.0);
        }
    )";
    
    const char* fragmentShaderSource = R"(
        #version 330 core
        uniform vec4 color;
        out vec4 FragColor;
        void main()
        {
            FragColor = color;
        }
    )";
    
    m_lineShader->addShaderFromSourceCode(QOpenGLShader::Vertex, vertexShaderSource);
    m_lineShader->addShaderFromSourceCode(QOpenGLShader::Fragment, fragmentShaderSource);
    m_lineShader->link();
}

void OpenGLWidget::setupGridShader()
{
    m_gridShader = new QOpenGLShaderProgram(this);
    
    const char* vertexShaderSource = R"(
        #version 330 core
        layout (location = 0) in vec3 aPos;
        uniform mat4 projection;
        uniform mat4 view;
        void main()
        {
            gl_Position = projection * view * vec4(aPos, 1.0);
        }
    )";
    
    const char* fragmentShaderSource = R"(
        #version 330 core
        uniform vec4 color;
        out vec4 FragColor;
        void main()
        {
            FragColor = color;
        }
    )";
    
    m_gridShader->addShaderFromSourceCode(QOpenGLShader::Vertex, vertexShaderSource);
    m_gridShader->addShaderFromSourceCode(QOpenGLShader::Fragment, fragmentShaderSource);
    m_gridShader->link();
}

void OpenGLWidget::renderGrid()
{
    if (!m_gridShader) return;
    
    m_gridShader->bind();
    
    // 设置矩阵
    m_modelMatrix.setToIdentity();
    setUniformMatrix(m_gridShader, "projection", m_projectionMatrix);
    setUniformMatrix(m_gridShader, "view", m_viewMatrix);
    setUniformMatrix(m_gridShader, "model", m_modelMatrix);
    
    // 设置网格颜色
    setUniformColor(m_gridShader, "color", QColor(60, 60, 60));
    
    // 绘制网格线
    float gridSize = 50.0f;
    int gridCount = 20;
    
    glBegin(GL_LINES);
    for (int i = -gridCount; i <= gridCount; ++i) {
        float pos = i * gridSize;
        
        // 垂直线
        glVertex3f(pos, -gridCount * gridSize, 0);
        glVertex3f(pos, gridCount * gridSize, 0);
        
        // 水平线
        glVertex3f(-gridCount * gridSize, pos, 0);
        glVertex3f(gridCount * gridSize, pos, 0);
    }
    glEnd();
    
    m_gridShader->release();
}

void OpenGLWidget::renderRoad()
{
    if (!m_road || !m_basicShader) return;
    
    m_basicShader->bind();
    
    // 设置矩阵
    m_modelMatrix.setToIdentity();
    setUniformMatrix(m_basicShader, "projection", m_projectionMatrix);
    setUniformMatrix(m_basicShader, "view", m_viewMatrix);
    setUniformMatrix(m_basicShader, "model", m_modelMatrix);
    
    // 绘制道路表面
    setUniformColor(m_basicShader, "color", QColor(80, 80, 80));
    
    QVector<QPointF> roadVertices = m_road->getRoadVertices();
    if (roadVertices.size() >= 3) {
        glBegin(GL_TRIANGLE_FAN);
        for (const QPointF& vertex : roadVertices) {
            glVertex3f(vertex.x(), vertex.y(), 0);
        }
        glEnd();
    }
    
    // 绘制中心线
    if (m_lineShader) {
        m_lineShader->bind();
        setUniformMatrix(m_lineShader, "projection", m_projectionMatrix);
        setUniformMatrix(m_lineShader, "view", m_viewMatrix);
        setUniformMatrix(m_lineShader, "model", m_modelMatrix);
        setUniformColor(m_lineShader, "color", QColor(255, 255, 0));
        
        QVector<QPointF> lineVertices = m_road->getLineVertices();
        if (lineVertices.size() >= 2) {
            glBegin(GL_LINE_STRIP);
            for (const QPointF& vertex : lineVertices) {
                glVertex3f(vertex.x(), vertex.y(), 0);
            }
            glEnd();
        }
        
        m_lineShader->release();
    }
    
    // 绘制障碍物
    setUniformColor(m_basicShader, "color", QColor(255, 0, 0));
    QVector<QPointF> obstacleVertices = m_road->getObstacleVertices();
    int obstacleCount = m_road->getObstacles().size();
    
    int vertexIndex = 0;
    for (int i = 0; i < obstacleCount; ++i) {
        glBegin(GL_TRIANGLE_FAN);
        for (int j = 0; j < 20; ++j) {
            if (vertexIndex < obstacleVertices.size()) {
                glVertex3f(obstacleVertices[vertexIndex].x(), 
                          obstacleVertices[vertexIndex].y(), 0);
                vertexIndex++;
            }
        }
        glEnd();
    }
    
    m_basicShader->release();
}

void OpenGLWidget::renderCar()
{
    if (!m_car || !m_basicShader) return;
    
    m_basicShader->bind();
    
    // 设置小车变换矩阵
    m_modelMatrix = m_car->getTransformMatrix();
    setUniformMatrix(m_basicShader, "projection", m_projectionMatrix);
    setUniformMatrix(m_basicShader, "view", m_viewMatrix);
    setUniformMatrix(m_basicShader, "model", m_modelMatrix);
    
    // 绘制小车主体
    setUniformColor(m_basicShader, "color", QColor(0, 100, 200));
    
    float width = m_car->getWidth();
    float height = m_car->getHeight();
    
    glBegin(GL_QUADS);
    // 小车矩形
    glVertex3f(-width/2, -height/2, 0);
    glVertex3f(width/2, -height/2, 0);
    glVertex3f(width/2, height/2, 0);
    glVertex3f(-width/2, height/2, 0);
    glEnd();
    
    // 绘制车轮
    setUniformColor(m_basicShader, "color", QColor(50, 50, 50));
    float wheelWidth = 3.0f;
    float wheelHeight = 6.0f;
    
    // 左前轮
    glBegin(GL_QUADS);
    glVertex3f(width/4 - wheelWidth/2, -height/2 - wheelHeight, 0);
    glVertex3f(width/4 + wheelWidth/2, -height/2 - wheelHeight, 0);
    glVertex3f(width/4 + wheelWidth/2, -height/2, 0);
    glVertex3f(width/4 - wheelWidth/2, -height/2, 0);
    glEnd();
    
    // 右前轮
    glBegin(GL_QUADS);
    glVertex3f(width/4 - wheelWidth/2, height/2, 0);
    glVertex3f(width/4 + wheelWidth/2, height/2, 0);
    glVertex3f(width/4 + wheelWidth/2, height/2 + wheelHeight, 0);
    glVertex3f(width/4 - wheelWidth/2, height/2 + wheelHeight, 0);
    glEnd();
    
    // 左后轮
    glBegin(GL_QUADS);
    glVertex3f(-width/4 - wheelWidth/2, -height/2 - wheelHeight, 0);
    glVertex3f(-width/4 + wheelWidth/2, -height/2 - wheelHeight, 0);
    glVertex3f(-width/4 + wheelWidth/2, -height/2, 0);
    glVertex3f(-width/4 - wheelWidth/2, -height/2, 0);
    glEnd();
    
    // 右后轮
    glBegin(GL_QUADS);
    glVertex3f(-width/4 - wheelWidth/2, height/2, 0);
    glVertex3f(-width/4 + wheelWidth/2, height/2, 0);
    glVertex3f(-width/4 + wheelWidth/2, height/2 + wheelHeight, 0);
    glVertex3f(-width/4 - wheelWidth/2, height/2 + wheelHeight, 0);
    glEnd();
    
    m_basicShader->release();
}

void OpenGLWidget::renderSensors()
{
    if (!m_car || !m_basicShader) return;
    
    m_basicShader->bind();
    
    // 获取小车的变换矩阵
    QMatrix4x4 carTransform = m_car->getTransformMatrix();
    
    // 绘制传感器
    const auto& sensors = m_car->getSensors();
    for (const Sensor* sensor : sensors) {
        if (!sensor) continue;
        
        // 传感器位置
        QPointF localPos = sensor->getLocalPosition();
        QMatrix4x4 sensorTransform = carTransform;
        sensorTransform.translate(localPos.x(), localPos.y(), 0);
        
        m_modelMatrix = sensorTransform;
        setUniformMatrix(m_basicShader, "projection", m_projectionMatrix);
        setUniformMatrix(m_basicShader, "view", m_viewMatrix);
        setUniformMatrix(m_basicShader, "model", m_modelMatrix);
        
        // 根据传感器类型设置颜色
        QColor sensorColor;
        switch (sensor->getType()) {
        case Sensor::LINE_FOLLOWER:
            sensorColor = QColor(255, 255, 0); // 黄色
            break;
        case Sensor::DISTANCE:
            sensorColor = QColor(0, 255, 0); // 绿色
            break;
        case Sensor::COLOR:
            sensorColor = QColor(255, 0, 255); // 紫色
            break;
        case Sensor::GYROSCOPE:
            sensorColor = QColor(0, 255, 255); // 青色
            break;
        }
        
        // 如果传感器激活，使用更亮的颜色
        if (sensor->isActive()) {
            sensorColor = sensorColor.lighter(150);
        }
        
        setUniformColor(m_basicShader, "color", sensorColor);
        
        // 绘制传感器点
        glBegin(GL_POINTS);
        glVertex3f(0, 0, 0);
        glEnd();
    }
    
    m_basicShader->release();
}

void OpenGLWidget::renderSensorRays()
{
    if (!m_car || !m_lineShader) return;
    
    m_lineShader->bind();
    
    // 设置矩阵
    m_modelMatrix.setToIdentity();
    setUniformMatrix(m_lineShader, "projection", m_projectionMatrix);
    setUniformMatrix(m_lineShader, "view", m_viewMatrix);
    setUniformMatrix(m_lineShader, "model", m_modelMatrix);
    
    // 获取小车位置和方向
    QPointF carPos = m_car->getPosition();
    float carRotation = m_car->getRotation();
    
    // 绘制传感器射线
    const auto& sensors = m_car->getSensors();
    for (const Sensor* sensor : sensors) {
        if (!sensor) continue;
        
        // 计算传感器世界位置
        QPointF localPos = sensor->getLocalPosition();
        float cosAngle = qCos(carRotation);
        float sinAngle = qSin(carRotation);
        
        float worldX = localPos.x() * cosAngle - localPos.y() * sinAngle + carPos.x();
        float worldY = localPos.x() * sinAngle + localPos.y() * cosAngle + carPos.y();
        
        QPointF sensorWorldPos(worldX, worldY);
        
        // 计算射线终点
        float sensorAngle = carRotation + sensor->getAngle();
        float range = sensor->getRange();
        QPointF rayEnd = sensorWorldPos + QPointF(qCos(sensorAngle) * range, qSin(sensorAngle) * range);
        
        // 设置射线颜色
        QColor rayColor = QColor(255, 255, 255, 100); // 半透明白色
        if (sensor->isActive()) {
            rayColor = QColor(0, 255, 0, 150); // 半透明绿色
        }
        
        setUniformColor(m_lineShader, "color", rayColor);
        
        // 绘制射线
        glBegin(GL_LINES);
        glVertex3f(sensorWorldPos.x(), sensorWorldPos.y(), 0);
        glVertex3f(rayEnd.x(), rayEnd.y(), 0);
        glEnd();
    }
    
    m_lineShader->release();
}

void OpenGLWidget::renderCoordinates()
{
    if (!m_lineShader) return;
    
    m_lineShader->bind();
    
    // 设置矩阵
    m_modelMatrix.setToIdentity();
    setUniformMatrix(m_lineShader, "projection", m_projectionMatrix);
    setUniformMatrix(m_lineShader, "view", m_viewMatrix);
    setUniformMatrix(m_lineShader, "model", m_modelMatrix);
    
    // 绘制坐标轴
    float axisLength = 100.0f;
    
    // X轴 - 红色
    setUniformColor(m_lineShader, "color", QColor(255, 0, 0));
    glBegin(GL_LINES);
    glVertex3f(0, 0, 0);
    glVertex3f(axisLength, 0, 0);
    glEnd();
    
    // Y轴 - 绿色
    setUniformColor(m_lineShader, "color", QColor(0, 255, 0));
    glBegin(GL_LINES);
    glVertex3f(0, 0, 0);
    glVertex3f(0, axisLength, 0);
    glEnd();
    
    m_lineShader->release();
}

void OpenGLWidget::setUniformMatrix(QOpenGLShaderProgram* shader, const char* name, const QMatrix4x4& matrix)
{
    shader->setUniformValue(name, matrix);
}

void OpenGLWidget::setUniformVector(QOpenGLShaderProgram* shader, const char* name, const QVector3D& vector)
{
    shader->setUniformValue(name, vector);
}

void OpenGLWidget::setUniformColor(QOpenGLShaderProgram* shader, const char* name, const QColor& color)
{
    shader->setUniformValue(name, color.redF(), color.greenF(), color.blueF(), color.alphaF());
}

void OpenGLWidget::setUniformFloat(QOpenGLShaderProgram* shader, const char* name, float value)
{
    shader->setUniformValue(name, value);
}
