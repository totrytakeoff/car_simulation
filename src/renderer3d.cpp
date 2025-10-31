#include "renderer3d.h"
#include "car.h"
#include "road.h"
#include "sensor.h"
#include <QtMath>
#include <QOpenGLShader>
#include <QMouseEvent>
#include <QKeyEvent>

Renderer3D::Renderer3D()
    : m_car(nullptr)
    , m_road(nullptr)
    , m_cameraDistance(800.0f)
    , m_cameraAngle(45.0f)
    , m_cameraRotation(0.0f)
    , m_cameraTarget(0, 0)
    , m_mousePressed(false)
    , m_draggingCar(false)
    , m_carSelected(false)
    , m_basicShader(nullptr)
    , m_lineShader(nullptr)
    , m_gridShader(nullptr)
    , m_showGrid(true)
    , m_showSensors(true)
    , m_showSensorRays(false)
    , m_showCoordinates(false)
{
}

Renderer3D::~Renderer3D()
{
    cleanup();
}

void Renderer3D::initialize()
{
    initializeOpenGLFunctions();
    
    glClearColor(0.05f, 0.05f, 0.1f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    createShaders();
}

void Renderer3D::cleanup()
{
    delete m_basicShader;
    delete m_lineShader;
    delete m_gridShader;
    
    m_basicShader = nullptr;
    m_lineShader = nullptr;
    m_gridShader = nullptr;
}

void Renderer3D::createShaders()
{
    setupBasicShader();
    setupLineShader();
    setupGridShader();
}

void Renderer3D::setupBasicShader()
{
    m_basicShader = new QOpenGLShaderProgram();
    
    const char* vertexShaderSource = R"(
        #version 330 core
        layout(location = 0) in vec3 position;
        uniform mat4 mvpMatrix;
        void main() {
            gl_Position = mvpMatrix * vec4(position, 1.0);
        }
    )";
    
    const char* fragmentShaderSource = R"(
        #version 330 core
        out vec4 FragColor;
        uniform vec4 color;
        void main() {
            FragColor = color;
        }
    )";
    
    m_basicShader->addShaderFromSourceCode(QOpenGLShader::Vertex, vertexShaderSource);
    m_basicShader->addShaderFromSourceCode(QOpenGLShader::Fragment, fragmentShaderSource);
    m_basicShader->link();
}

void Renderer3D::setupLineShader()
{
    m_lineShader = new QOpenGLShaderProgram();
    
    const char* vertexShaderSource = R"(
        #version 330 core
        layout(location = 0) in vec3 position;
        uniform mat4 mvpMatrix;
        void main() {
            gl_Position = mvpMatrix * vec4(position, 1.0);
        }
    )";
    
    const char* fragmentShaderSource = R"(
        #version 330 core
        out vec4 FragColor;
        uniform vec4 color;
        void main() {
            FragColor = color;
        }
    )";
    
    m_lineShader->addShaderFromSourceCode(QOpenGLShader::Vertex, vertexShaderSource);
    m_lineShader->addShaderFromSourceCode(QOpenGLShader::Fragment, fragmentShaderSource);
    m_lineShader->link();
}

void Renderer3D::setupGridShader()
{
    m_gridShader = new QOpenGLShaderProgram();
    
    const char* vertexShaderSource = R"(
        #version 330 core
        layout(location = 0) in vec3 position;
        uniform mat4 mvpMatrix;
        void main() {
            gl_Position = mvpMatrix * vec4(position, 1.0);
        }
    )";
    
    const char* fragmentShaderSource = R"(
        #version 330 core
        out vec4 FragColor;
        uniform vec4 color;
        void main() {
            FragColor = color;
        }
    )";
    
    m_gridShader->addShaderFromSourceCode(QOpenGLShader::Vertex, vertexShaderSource);
    m_gridShader->addShaderFromSourceCode(QOpenGLShader::Fragment, fragmentShaderSource);
    m_gridShader->link();
}

void Renderer3D::resize(int w, int h)
{
    m_projectionMatrix.setToIdentity();
    float aspect = static_cast<float>(w) / static_cast<float>(h > 0 ? h : 1);
    m_projectionMatrix.perspective(60.0f, aspect, 1.0f, 10000.0f);
}

void Renderer3D::setup3DCamera()
{
    m_viewMatrix.setToIdentity();
    
    // 根据角度和距离计算相机位置
    float horizontalDist = m_cameraDistance * qCos(qDegreesToRadians(m_cameraAngle));
    float verticalHeight = m_cameraDistance * qSin(qDegreesToRadians(m_cameraAngle));
    
    QVector3D cameraPos(
        m_cameraTarget.x() + qCos(qDegreesToRadians(m_cameraRotation)) * horizontalDist,
        m_cameraTarget.y() + qSin(qDegreesToRadians(m_cameraRotation)) * horizontalDist,
        verticalHeight
    );
    
    QVector3D target(m_cameraTarget.x(), m_cameraTarget.y(), 0);
    QVector3D up(0, 0, 1);
    
    m_viewMatrix.lookAt(cameraPos, target, up);
}

void Renderer3D::render(int width, int height)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    
    setup3DCamera();
    
    // 渲染3D场景
    if (m_showGrid) {
        renderGrid3D();
    }
    
    if (m_road) {
        renderRoad3D();
    }
    
    if (m_car) {
        renderCar3D();
        
        if (m_showSensors) {
            renderSensors3D();
        }
    }
}

void Renderer3D::renderGrid3D()
{
    if (!m_gridShader) return;
    
    m_gridShader->bind();
    setUniformMatrix(m_gridShader, "mvpMatrix", m_projectionMatrix * m_viewMatrix);
    setUniformColor(m_gridShader, "color", QColor(80, 80, 80, 100));
    
    glLineWidth(1.0f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    float gridSize = 2000.0f;
    float gridStep = 50.0f;
    
    glBegin(GL_LINES);
    for (float x = -gridSize; x <= gridSize; x += gridStep) {
        glVertex3f(x, -gridSize, 0);
        glVertex3f(x, gridSize, 0);
    }
    for (float y = -gridSize; y <= gridSize; y += gridStep) {
        glVertex3f(-gridSize, y, 0);
        glVertex3f(gridSize, y, 0);
    }
    glEnd();
    
    glDisable(GL_BLEND);
    m_gridShader->release();
}

void Renderer3D::renderRoad3D()
{
    if (!m_road || !m_basicShader) return;
    
    QPolygonF centerLine = m_road->getCenterLine();
    if (centerLine.size() < 2) return;
    
    float roadWidth = m_road->getWidth();
    float roadHeight = 2.0f;
    
    m_basicShader->bind();
    setUniformMatrix(m_basicShader, "mvpMatrix", m_projectionMatrix * m_viewMatrix);
    
    // 绘制道路表面
    setUniformColor(m_basicShader, "color", QColor(60, 60, 60));
    
    glBegin(GL_QUADS);
    for (int i = 0; i < centerLine.size() - 1; ++i) {
        QPointF p1 = centerLine[i];
        QPointF p2 = centerLine[i + 1];
        
        QPointF dir = p2 - p1;
        float len = qSqrt(dir.x() * dir.x() + dir.y() * dir.y());
        if (len < 0.001f) continue;
        
        QPointF perp(-dir.y() / len, dir.x() / len);
        QPointF offset = perp * (roadWidth / 2.0f);
        
        QPointF corner1 = p1 - offset;
        QPointF corner2 = p1 + offset;
        QPointF corner3 = p2 + offset;
        QPointF corner4 = p2 - offset;
        
        glVertex3f(corner1.x(), corner1.y(), roadHeight);
        glVertex3f(corner2.x(), corner2.y(), roadHeight);
        glVertex3f(corner3.x(), corner3.y(), roadHeight);
        glVertex3f(corner4.x(), corner4.y(), roadHeight);
    }
    glEnd();
    
    // 绘制道路侧面
    setUniformColor(m_basicShader, "color", QColor(40, 40, 40));
    
    glBegin(GL_QUADS);
    for (int i = 0; i < centerLine.size() - 1; ++i) {
        QPointF p1 = centerLine[i];
        QPointF p2 = centerLine[i + 1];
        
        QPointF dir = p2 - p1;
        float len = qSqrt(dir.x() * dir.x() + dir.y() * dir.y());
        if (len < 0.001f) continue;
        
        QPointF perp(-dir.y() / len, dir.x() / len);
        QPointF offset = perp * (roadWidth / 2.0f);
        
        QPointF corner1 = p1 - offset;
        QPointF corner2 = p1 + offset;
        QPointF corner3 = p2 + offset;
        QPointF corner4 = p2 - offset;
        
        // 左侧面
        glVertex3f(corner1.x(), corner1.y(), 0);
        glVertex3f(corner1.x(), corner1.y(), roadHeight);
        glVertex3f(corner4.x(), corner4.y(), roadHeight);
        glVertex3f(corner4.x(), corner4.y(), 0);
        
        // 右侧面
        glVertex3f(corner2.x(), corner2.y(), 0);
        glVertex3f(corner3.x(), corner3.y(), 0);
        glVertex3f(corner3.x(), corner3.y(), roadHeight);
        glVertex3f(corner2.x(), corner2.y(), roadHeight);
    }
    glEnd();
    
    m_basicShader->release();
    
    // 绘制中心线（使用三角形带绘制真正的粗线，符合物理比例）
    m_basicShader->bind();
    setUniformMatrix(m_basicShader, "mvpMatrix", m_projectionMatrix * m_viewMatrix);
    setUniformColor(m_basicShader, "color", QColor(255, 255, 0));
    
    float lineWidth = 2.5f; // 2.5单位宽的线条，符合真实比例
    
    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i < centerLine.size(); ++i) {
        QPointF p = centerLine[i];
        
        // 计算线段方向
        QPointF dir;
        if (i < centerLine.size() - 1) {
            dir = centerLine[i + 1] - p;
        } else if (i > 0) {
            dir = p - centerLine[i - 1];
        } else {
            dir = QPointF(1, 0);
        }
        
        float len = qSqrt(dir.x() * dir.x() + dir.y() * dir.y());
        if (len < 0.001f) len = 1.0f;
        
        QPointF perp(-dir.y() / len, dir.x() / len);
        QPointF offset = perp * (lineWidth / 2.0f);
        
        glVertex3f(p.x() - offset.x(), p.y() - offset.y(), roadHeight + 0.3f);
        glVertex3f(p.x() + offset.x(), p.y() + offset.y(), roadHeight + 0.3f);
    }
    glEnd();
    
    m_basicShader->release();
}

void Renderer3D::renderCar3D()
{
    if (!m_car || !m_basicShader) return;
    
    QPointF carPos = m_car->getPosition();
    float carRotation = m_car->getRotation();
    float carWidth = m_car->getWidth();
    float carLength = m_car->getHeight();
    
    m_basicShader->bind();
    
    QMatrix4x4 modelMatrix;
    modelMatrix.translate(carPos.x(), carPos.y(), 0);
    modelMatrix.rotate(qRadiansToDegrees(carRotation), 0, 0, 1);
    
    QMatrix4x4 mvp = m_projectionMatrix * m_viewMatrix * modelMatrix;
    setUniformMatrix(m_basicShader, "mvpMatrix", mvp);
    
    float w = carWidth / 2.0f;
    float l = carLength / 2.0f;
    float bodyHeight = 8.0f;
    float roofHeight = 12.0f;
    
    // 绘制车身
    setUniformColor(m_basicShader, "color", QColor(70, 130, 220));
    glBegin(GL_QUADS);
    
    // 前面
    glVertex3f(-w, l, 0);
    glVertex3f(-w, l, bodyHeight);
    glVertex3f(w, l, bodyHeight);
    glVertex3f(w, l, 0);
    
    // 后面
    glVertex3f(w, -l, 0);
    glVertex3f(w, -l, bodyHeight);
    glVertex3f(-w, -l, bodyHeight);
    glVertex3f(-w, -l, 0);
    
    // 左侧
    glVertex3f(-w, -l, 0);
    glVertex3f(-w, -l, bodyHeight);
    glVertex3f(-w, l, bodyHeight);
    glVertex3f(-w, l, 0);
    
    // 右侧
    glVertex3f(w, l, 0);
    glVertex3f(w, l, bodyHeight);
    glVertex3f(w, -l, bodyHeight);
    glVertex3f(w, -l, 0);
    
    // 顶部
    setUniformColor(m_basicShader, "color", QColor(80, 140, 230));
    glVertex3f(-w, -l, bodyHeight);
    glVertex3f(w, -l, bodyHeight);
    glVertex3f(w, l, bodyHeight);
    glVertex3f(-w, l, bodyHeight);
    
    glEnd();
    
    // 绘制车顶
    float roofW = w * 0.7f;
    float roofL = l * 0.6f;
    
    setUniformColor(m_basicShader, "color", QColor(90, 150, 240));
    glBegin(GL_QUADS);
    
    glVertex3f(-roofW, roofL * 0.8f, bodyHeight);
    glVertex3f(-roofW, roofL * 0.8f, roofHeight);
    glVertex3f(roofW, roofL * 0.8f, roofHeight);
    glVertex3f(roofW, roofL * 0.8f, bodyHeight);
    
    glVertex3f(roofW, -roofL, bodyHeight);
    glVertex3f(roofW, -roofL, roofHeight);
    glVertex3f(-roofW, -roofL, roofHeight);
    glVertex3f(-roofW, -roofL, bodyHeight);
    
    glVertex3f(-roofW, -roofL, bodyHeight);
    glVertex3f(-roofW, -roofL, roofHeight);
    glVertex3f(-roofW, roofL * 0.8f, roofHeight);
    glVertex3f(-roofW, roofL * 0.8f, bodyHeight);
    
    glVertex3f(roofW, roofL * 0.8f, bodyHeight);
    glVertex3f(roofW, roofL * 0.8f, roofHeight);
    glVertex3f(roofW, -roofL, roofHeight);
    glVertex3f(roofW, -roofL, bodyHeight);
    
    setUniformColor(m_basicShader, "color", QColor(100, 160, 250));
    glVertex3f(-roofW, -roofL, roofHeight);
    glVertex3f(roofW, -roofL, roofHeight);
    glVertex3f(roofW, roofL * 0.8f, roofHeight);
    glVertex3f(-roofW, roofL * 0.8f, roofHeight);
    
    glEnd();
    
    // 绘制轮子
    float wheelRadius = 4.0f;
    float wheelWidth = 3.0f;
    float wheelOffset = l * 0.7f;
    
    auto drawWheel = [&](float x, float y, float z, bool isFront) {
        setUniformColor(m_basicShader, "color", QColor(40, 40, 40));
        
        float yStart = isFront ? y : (y - wheelWidth);
        float yEnd = isFront ? (y + wheelWidth) : y;
        
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(x, yStart, z);
        for (int i = 0; i <= 16; ++i) {
            float angle = 2.0f * M_PI * i / 16.0f;
            glVertex3f(x + qCos(angle) * wheelRadius, yStart, z + qSin(angle) * wheelRadius);
        }
        glEnd();
        
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(x, yEnd, z);
        for (int i = 0; i <= 16; ++i) {
            float angle = 2.0f * M_PI * i / 16.0f;
            glVertex3f(x + qCos(angle) * wheelRadius, yEnd, z + qSin(angle) * wheelRadius);
        }
        glEnd();
        
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= 16; ++i) {
            float angle = 2.0f * M_PI * i / 16.0f;
            glVertex3f(x + qCos(angle) * wheelRadius, yStart, z + qSin(angle) * wheelRadius);
            glVertex3f(x + qCos(angle) * wheelRadius, yEnd, z + qSin(angle) * wheelRadius);
        }
        glEnd();
    };
    
    drawWheel(-w, wheelOffset, 3.0f, true);
    drawWheel(w, wheelOffset, 3.0f, true);
    drawWheel(-w, -wheelOffset, 3.0f, false);
    drawWheel(w, -wheelOffset, 3.0f, false);
    
    m_basicShader->release();
    
    // 绘制方向箭头
    m_lineShader->bind();
    setUniformMatrix(m_lineShader, "mvpMatrix", mvp);
    setUniformColor(m_lineShader, "color", QColor(255, 200, 0));
    
    glLineWidth(3.0f);
    glBegin(GL_LINES);
    glVertex3f(0, 0, roofHeight + 1);
    glVertex3f(0, l * 0.5f, roofHeight + 1);
    glVertex3f(0, l * 0.5f, roofHeight + 1);
    glVertex3f(-3, l * 0.3f, roofHeight + 1);
    glVertex3f(0, l * 0.5f, roofHeight + 1);
    glVertex3f(3, l * 0.3f, roofHeight + 1);
    glEnd();
    
    m_lineShader->release();
}

void Renderer3D::renderSensors3D()
{
    if (!m_car || !m_basicShader) return;
    
    QPointF carPos = m_car->getPosition();
    float carRotation = m_car->getRotation();
    
    m_basicShader->bind();
    
    const auto& sensors = m_car->getSensors();
    for (const Sensor* sensor : sensors) {
        if (!sensor) continue;
        
        QPointF localPos = sensor->getLocalPosition();
        float cosAngle = qCos(carRotation);
        float sinAngle = qSin(carRotation);
        
        float worldX = localPos.x() * cosAngle - localPos.y() * sinAngle + carPos.x();
        float worldY = localPos.x() * sinAngle + localPos.y() * cosAngle + carPos.y();
        
        QMatrix4x4 modelMatrix;
        modelMatrix.translate(worldX, worldY, 10.0f);
        
        QMatrix4x4 mvp = m_projectionMatrix * m_viewMatrix * modelMatrix;
        setUniformMatrix(m_basicShader, "mvpMatrix", mvp);
        
        QColor sensorColor = sensor->isActive() ? QColor(0, 255, 0) : QColor(200, 200, 200);
        setUniformColor(m_basicShader, "color", sensorColor);
        
        float radius = 0.375f;  // 再缩小一半：0.75 / 2 = 0.375，与2D保持一致
        int segments = 16;
        
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(0, 0, 0);
        for (int i = 0; i <= segments; ++i) {
            float angle = 2.0f * M_PI * i / segments;
            glVertex3f(qCos(angle) * radius, qSin(angle) * radius, 0);
        }
        glEnd();
        
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(0, 0, 0);
        for (int i = 0; i <= segments; ++i) {
            float angle = 2.0f * M_PI * i / segments;
            glVertex3f(qCos(angle) * radius, 0, qSin(angle) * radius);
        }
        glEnd();
    }
    
    m_basicShader->release();
}

// 鼠标事件
void Renderer3D::mousePressEvent(QMouseEvent* event, int width, int height)
{
    if (event->button() != Qt::LeftButton) return;
    
    QPointF mousePos = event->pos();
    m_lastMousePos = mousePos;
    
    // Ctrl + 点击小车：拖拽小车
    if ((event->modifiers() & Qt::ControlModifier) && m_car) {
        QPointF carPos = m_car->getPosition();
        
        QMatrix4x4 mvp = m_projectionMatrix * m_viewMatrix;
        QVector3D carWorld(carPos.x(), carPos.y(), 0);
        QVector3D carScreen = mvp.map(carWorld);
        
        float carScreenX = (carScreen.x() + 1.0f) * width / 2.0f;
        float carScreenY = (1.0f - carScreen.y()) * height / 2.0f;
        
        float screenDistance = qSqrt(qPow(mousePos.x() - carScreenX, 2) + 
                                    qPow(mousePos.y() - carScreenY, 2));
        
        if (screenDistance <= 50.0f) {
            m_carSelected = true;
            m_draggingCar = true;
            if (m_setCursorCallback) m_setCursorCallback(Qt::ClosedHandCursor);
            if (m_updateCallback) m_updateCallback();
            return;
        }
    }
    
    // 视角控制
    m_mousePressed = true;
    if (event->modifiers() & Qt::AltModifier) {
        if (m_setCursorCallback) m_setCursorCallback(Qt::SizeAllCursor);
    } else {
        if (m_setCursorCallback) m_setCursorCallback(Qt::ClosedHandCursor);
    }
}

void Renderer3D::mouseMoveEvent(QMouseEvent* event, int width, int height)
{
    QPointF currentPos = event->pos();
    QPointF delta = currentPos - m_lastMousePos;
    
    // 拖拽小车
    if (m_draggingCar && m_car) {
        float panSpeed = m_cameraDistance / 500.0f;
        float rotRad = qDegreesToRadians(m_cameraRotation);
        
        float rightX = -qSin(rotRad);
        float rightY = qCos(rotRad);
        float forwardX = -qCos(rotRad);
        float forwardY = -qSin(rotRad);
        
        // 修正拖动方向：向左拖小车向左，向右拖小车向右，向上拖小车向上，向下拖小车向下
        float moveRight = delta.x() * panSpeed;   // 移除取反
        float moveForward = -delta.y() * panSpeed;  // 移除取反
        
        QPointF currentCarPos = m_car->getPosition();
        float newX = currentCarPos.x() + moveRight * rightX + moveForward * forwardX;
        float newY = currentCarPos.y() + moveRight * rightY + moveForward * forwardY;
        m_car->setPosition(QPointF(newX, newY));
        
        m_lastMousePos = currentPos;
        if (m_updateCallback) m_updateCallback();
        return;
    }
    
    // 视角控制
    if (m_mousePressed) {
        if (event->modifiers() & Qt::AltModifier) {
            // 旋转
            m_cameraRotation += delta.x() * 0.5f;
            m_cameraAngle = qBound(10.0f, m_cameraAngle - delta.y() * 0.5f, 80.0f);
        } else {
            // 平移
            float rotRad = qDegreesToRadians(m_cameraRotation);
            
            float rightX = -qSin(rotRad);
            float rightY = qCos(rotRad);
            float forwardX = -qCos(rotRad);
            float forwardY = -qSin(rotRad);
            
            float panSpeed = m_cameraDistance / 500.0f;
            float moveRight = -delta.x() * panSpeed;
            float moveForward = delta.y() * panSpeed;
            
            m_cameraTarget.setX(m_cameraTarget.x() + moveRight * rightX + moveForward * forwardX);
            m_cameraTarget.setY(m_cameraTarget.y() + moveRight * rightY + moveForward * forwardY);
        }
        
        m_lastMousePos = currentPos;
        if (m_updateCallback) m_updateCallback();
    }
}

void Renderer3D::mouseReleaseEvent(QMouseEvent* event, int width, int height)
{
    if (event->button() == Qt::LeftButton) {
        m_mousePressed = false;
        m_draggingCar = false;
        
        if (m_carSelected) {
            if (m_setCursorCallback) m_setCursorCallback(Qt::OpenHandCursor);
        } else {
            if (m_setCursorCallback) m_setCursorCallback(Qt::ArrowCursor);
        }
    }
}

void Renderer3D::wheelEvent(QWheelEvent* event)
{
    float delta = event->angleDelta().y() / 120.0f;
    float zoomFactor = delta > 0 ? 0.9f : 1.1f;
    
    m_cameraDistance *= zoomFactor;
    m_cameraDistance = qBound(50.0f, m_cameraDistance, 5000.0f);
    
    if (m_updateCallback) m_updateCallback();
}

void Renderer3D::keyPressEvent(QKeyEvent* event)
{
    // 3D模式下不处理键盘小车控制
}

// 视图控制
void Renderer3D::resetView()
{
    m_cameraDistance = 800.0f;
    m_cameraAngle = 45.0f;
    m_cameraRotation = 0.0f;
    m_cameraTarget = QPointF(0, 0);
    if (m_updateCallback) m_updateCallback();
}

void Renderer3D::zoomIn()
{
    m_cameraDistance *= 0.8f;
    m_cameraDistance = qMax(m_cameraDistance, 50.0f);
    if (m_updateCallback) m_updateCallback();
}

void Renderer3D::zoomOut()
{
    m_cameraDistance *= 1.2f;
    m_cameraDistance = qMin(m_cameraDistance, 5000.0f);
    if (m_updateCallback) m_updateCallback();
}

void Renderer3D::fitToScreen()
{
    if (!m_road) return;
    
    QPolygonF centerLine = m_road->getCenterLine();
    if (centerLine.isEmpty()) return;
    
    QRectF bounds = centerLine.boundingRect();
    m_cameraTarget = bounds.center();
    m_cameraDistance = qMax(bounds.width(), bounds.height()) * 1.5f;
    
    if (m_updateCallback) m_updateCallback();
}

// 着色器工具
void Renderer3D::setUniformMatrix(QOpenGLShaderProgram* shader, const char* name, const QMatrix4x4& matrix)
{
    if (shader) {
        shader->setUniformValue(name, matrix);
    }
}

void Renderer3D::setUniformColor(QOpenGLShaderProgram* shader, const char* name, const QColor& color)
{
    if (shader) {
        shader->setUniformValue(name, QVector4D(
            color.redF(),
            color.greenF(),
            color.blueF(),
            color.alphaF()
        ));
    }
}

