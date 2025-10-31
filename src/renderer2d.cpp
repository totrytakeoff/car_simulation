#include "renderer2d.h"
#include "car.h"
#include "road.h"
#include "sensor.h"
#include <QtMath>
#include <QOpenGLShader>
#include <QMouseEvent>
#include <QKeyEvent>

Renderer2D::Renderer2D()
    : m_car(nullptr)
    , m_road(nullptr)
    , m_zoom(1.0f)
    , m_pan(0, 0)
    , m_mousePressed(false)
    , m_draggingCar(false)
    , m_carSelected(false)
    , m_basicShader(nullptr)
    , m_lineShader(nullptr)
    , m_gridShader(nullptr)
    , m_showGrid(true)
    , m_showSensors(true)
    , m_showSensorRays(true)
    , m_showCoordinates(false)
{
}

Renderer2D::~Renderer2D()
{
    cleanup();
}

void Renderer2D::initialize()
{
    initializeOpenGLFunctions();
    
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    
    createShaders();
}

void Renderer2D::cleanup()
{
    delete m_basicShader;
    delete m_lineShader;
    delete m_gridShader;
    
    m_basicShader = nullptr;
    m_lineShader = nullptr;
    m_gridShader = nullptr;
}

void Renderer2D::createShaders()
{
    setupBasicShader();
    setupLineShader();
    setupGridShader();
}

void Renderer2D::setupBasicShader()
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

void Renderer2D::setupLineShader()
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

void Renderer2D::setupGridShader()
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

void Renderer2D::resize(int w, int h)
{
    m_projectionMatrix.setToIdentity();
    m_projectionMatrix.ortho(-w/2, w/2, -h/2, h/2, -1, 1);
}

void Renderer2D::render(int width, int height)
{
    glClear(GL_COLOR_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    
    // 设置2D视图矩阵
    m_viewMatrix.setToIdentity();
    m_viewMatrix.scale(m_zoom);
    m_viewMatrix.translate(m_pan.x(), m_pan.y(), 0);
    
    // 渲染2D场景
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
}

void Renderer2D::renderGrid()
{
    if (!m_gridShader) return;
    
    m_gridShader->bind();
    setUniformMatrix(m_gridShader, "mvpMatrix", m_projectionMatrix * m_viewMatrix);
    setUniformColor(m_gridShader, "color", QColor(50, 50, 50));
    
    glLineWidth(1.0f);
    
    float gridSize = 100.0f;
    int gridCount = 50;
    
    glBegin(GL_LINES);
    for (int i = -gridCount; i <= gridCount; ++i) {
        float pos = i * gridSize;
        glVertex3f(pos, -gridCount * gridSize, 0);
        glVertex3f(pos, gridCount * gridSize, 0);
        glVertex3f(-gridCount * gridSize, pos, 0);
        glVertex3f(gridCount * gridSize, pos, 0);
    }
    glEnd();
    
    m_gridShader->release();
}

void Renderer2D::renderRoad()
{
    if (!m_road || !m_basicShader) return;
    
    QPolygonF centerLine = m_road->getCenterLine();
    if (centerLine.size() < 2) return;
    
    float roadWidth = m_road->getWidth();
    
    m_basicShader->bind();
    setUniformMatrix(m_basicShader, "mvpMatrix", m_projectionMatrix * m_viewMatrix);
    
    // 绘制道路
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
        
        glVertex3f(corner1.x(), corner1.y(), 0);
        glVertex3f(corner2.x(), corner2.y(), 0);
        glVertex3f(corner3.x(), corner3.y(), 0);
        glVertex3f(corner4.x(), corner4.y(), 0);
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
        
        glVertex3f(p.x() - offset.x(), p.y() - offset.y(), 0.1f);
        glVertex3f(p.x() + offset.x(), p.y() + offset.y(), 0.1f);
    }
    glEnd();
    
    m_basicShader->release();
}

void Renderer2D::renderCar()
{
    if (!m_car || !m_basicShader) return;
    
    QPointF carPos = m_car->getPosition();
    float carRotation = m_car->getRotation();
    float carWidth = m_car->getWidth();
    float carHeight = m_car->getHeight();
    
    m_basicShader->bind();
    
    QMatrix4x4 modelMatrix;
    modelMatrix.translate(carPos.x(), carPos.y(), 0);
    modelMatrix.rotate(qRadiansToDegrees(carRotation), 0, 0, 1);
    
    QMatrix4x4 mvp = m_projectionMatrix * m_viewMatrix * modelMatrix;
    setUniformMatrix(m_basicShader, "mvpMatrix", mvp);
    
    // 绘制小车主体
    setUniformColor(m_basicShader, "color", QColor(70, 130, 220));
    
    float w = carWidth / 2.0f;
    float h = carHeight / 2.0f;
    
    glBegin(GL_QUADS);
    glVertex3f(-w, -h, 0);
    glVertex3f(w, -h, 0);
    glVertex3f(w, h, 0);
    glVertex3f(-w, h, 0);
    glEnd();
    
    // 绘制方向指示器
    setUniformColor(m_basicShader, "color", QColor(255, 200, 0));
    glBegin(GL_TRIANGLES);
    glVertex3f(0, h * 0.5f, 0);
    glVertex3f(-w * 0.3f, h, 0);
    glVertex3f(w * 0.3f, h, 0);
    glEnd();
    
    // 如果小车被选中，绘制高亮框
    if (m_carSelected) {
        setUniformColor(m_basicShader, "color", QColor(255, 215, 0));
        glLineWidth(3.0f);
        
        float margin = 5.0f;
        glBegin(GL_LINE_LOOP);
        glVertex3f(-w - margin, -h - margin, 0);
        glVertex3f(w + margin, -h - margin, 0);
        glVertex3f(w + margin, h + margin, 0);
        glVertex3f(-w - margin, h + margin, 0);
        glEnd();
        
        // L形角标记
        float cornerSize = 8.0f;
        glLineWidth(2.0f);
        glBegin(GL_LINES);
        // 左上角
        glVertex3f(-w - margin, h + margin, 0);
        glVertex3f(-w - margin + cornerSize, h + margin, 0);
        glVertex3f(-w - margin, h + margin, 0);
        glVertex3f(-w - margin, h + margin - cornerSize, 0);
        
        // 右上角
        glVertex3f(w + margin, h + margin, 0);
        glVertex3f(w + margin - cornerSize, h + margin, 0);
        glVertex3f(w + margin, h + margin, 0);
        glVertex3f(w + margin, h + margin - cornerSize, 0);
        
        // 左下角
        glVertex3f(-w - margin, -h - margin, 0);
        glVertex3f(-w - margin + cornerSize, -h - margin, 0);
        glVertex3f(-w - margin, -h - margin, 0);
        glVertex3f(-w - margin, -h - margin + cornerSize, 0);
        
        // 右下角
        glVertex3f(w + margin, -h - margin, 0);
        glVertex3f(w + margin - cornerSize, -h - margin, 0);
        glVertex3f(w + margin, -h - margin, 0);
        glVertex3f(w + margin, -h - margin + cornerSize, 0);
        glEnd();
    }
    
    m_basicShader->release();
}

void Renderer2D::renderSensors()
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
        
        QVector3D sensorWorldPos(worldX, worldY, 0);
        
        QColor sensorColor = sensor->isActive() ? QColor(0, 255, 0) : QColor(200, 200, 200);
        drawCircle(sensorWorldPos, 0.375f, sensorColor);  // 再缩小一半：0.75 / 2 = 0.375
    }
    
    m_basicShader->release();
}

void Renderer2D::renderSensorRays()
{
    if (!m_car || !m_lineShader) return;
    
    QPointF carPos = m_car->getPosition();
    float carRotation = m_car->getRotation();
    
    m_lineShader->bind();
    setUniformMatrix(m_lineShader, "mvpMatrix", m_projectionMatrix * m_viewMatrix);
    
    const auto& sensors = m_car->getSensors();
    for (const Sensor* sensor : sensors) {
        if (!sensor) continue;
        
        QPointF localPos = sensor->getLocalPosition();
        float sensorAngle = sensor->getAngle();
        
        float cosCarAngle = qCos(carRotation);
        float sinCarAngle = qSin(carRotation);
        
        float worldX = localPos.x() * cosCarAngle - localPos.y() * sinCarAngle + carPos.x();
        float worldY = localPos.x() * sinCarAngle + localPos.y() * cosCarAngle + carPos.y();
        
        float worldAngle = carRotation + sensorAngle;
        float rayLength = 50.0f;
        
        float endX = worldX + qCos(worldAngle) * rayLength;
        float endY = worldY + qSin(worldAngle) * rayLength;
        
        QColor rayColor = sensor->isActive() ? QColor(0, 255, 0, 100) : QColor(200, 200, 200, 100);
        setUniformColor(m_lineShader, "color", rayColor);
        
        glLineWidth(1.0f);
        glBegin(GL_LINES);
        glVertex3f(worldX, worldY, 0);
        glVertex3f(endX, endY, 0);
        glEnd();
    }
    
    m_lineShader->release();
}

void Renderer2D::renderCoordinates()
{
    if (!m_lineShader) return;
    
    m_lineShader->bind();
    setUniformMatrix(m_lineShader, "mvpMatrix", m_projectionMatrix * m_viewMatrix);
    
    glLineWidth(2.0f);
    
    // X轴（红色）
    setUniformColor(m_lineShader, "color", QColor(255, 0, 0));
    glBegin(GL_LINES);
    glVertex3f(0, 0, 0);
    glVertex3f(100, 0, 0);
    glEnd();
    
    // Y轴（绿色）
    setUniformColor(m_lineShader, "color", QColor(0, 255, 0));
    glBegin(GL_LINES);
    glVertex3f(0, 0, 0);
    glVertex3f(0, 100, 0);
    glEnd();
    
    m_lineShader->release();
}

void Renderer2D::drawCircle(const QVector3D& center, float radius, const QColor& color, int segments)
{
    setUniformMatrix(m_basicShader, "mvpMatrix", m_projectionMatrix * m_viewMatrix);
    setUniformColor(m_basicShader, "color", color);
    
    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(center.x(), center.y(), center.z());
    for (int i = 0; i <= segments; ++i) {
        float angle = 2.0f * M_PI * i / segments;
        float x = center.x() + qCos(angle) * radius;
        float y = center.y() + qSin(angle) * radius;
        glVertex3f(x, y, center.z());
    }
    glEnd();
}

void Renderer2D::drawLine(const QVector3D& start, const QVector3D& end, const QColor& color, float width)
{
    if (!m_lineShader) return;
    
    m_lineShader->bind();
    setUniformMatrix(m_lineShader, "mvpMatrix", m_projectionMatrix * m_viewMatrix);
    setUniformColor(m_lineShader, "color", color);
    
    glLineWidth(width);
    glBegin(GL_LINES);
    glVertex3f(start.x(), start.y(), start.z());
    glVertex3f(end.x(), end.y(), end.z());
    glEnd();
    
    m_lineShader->release();
}

void Renderer2D::drawRectangle(const QVector3D& center, float width, float height, const QColor& color)
{
    if (!m_basicShader) return;
    
    m_basicShader->bind();
    setUniformMatrix(m_basicShader, "mvpMatrix", m_projectionMatrix * m_viewMatrix);
    setUniformColor(m_basicShader, "color", color);
    
    float w = width / 2.0f;
    float h = height / 2.0f;
    
    glBegin(GL_QUADS);
    glVertex3f(center.x() - w, center.y() - h, center.z());
    glVertex3f(center.x() + w, center.y() - h, center.z());
    glVertex3f(center.x() + w, center.y() + h, center.z());
    glVertex3f(center.x() - w, center.y() + h, center.z());
    glEnd();
    
    m_basicShader->release();
}

// 鼠标事件处理
void Renderer2D::mousePressEvent(QMouseEvent* event, int width, int height)
{
    if (event->button() != Qt::LeftButton) return;
    
    QPointF mousePos = event->pos();
    m_lastMousePos = mousePos;
    
    // Ctrl + 点击小车：拖拽小车（避免误触）
    if ((event->modifiers() & Qt::ControlModifier) && m_car) {
        QPointF carPos = m_car->getPosition();
        
        // 将小车世界坐标转换为屏幕坐标
        QMatrix4x4 mvp = m_projectionMatrix * m_viewMatrix;
        QVector3D carWorld(carPos.x(), carPos.y(), 0);
        QVector3D carScreen = mvp.map(carWorld);
        
        // 转换到窗口坐标系
        float carScreenX = (carScreen.x() + 1.0f) * width / 2.0f;
        float carScreenY = (1.0f - carScreen.y()) * height / 2.0f;
        
        // 计算鼠标与小车在屏幕上的像素距离
        float screenDistance = qSqrt(qPow(mousePos.x() - carScreenX, 2) + 
                                    qPow(mousePos.y() - carScreenY, 2));
        
        // 使用固定的屏幕像素范围（50像素），不受缩放影响
        float clickRangePixels = 50.0f;
        
        if (screenDistance <= clickRangePixels) {
            // 选中小车
            m_carSelected = true;
            m_draggingCar = true;
            if (m_setCursorCallback) m_setCursorCallback(Qt::ClosedHandCursor);
            if (m_updateCallback) m_updateCallback();
            return;
        }
    }
    
    // 点击空白处，取消选中
    m_carSelected = false;
    if (m_updateCallback) m_updateCallback();
    
    // 否则开始平移视图
    m_mousePressed = true;
    if (m_setCursorCallback) m_setCursorCallback(Qt::ClosedHandCursor);
}

void Renderer2D::mouseMoveEvent(QMouseEvent* event, int width, int height)
{
    QPointF currentPos = event->pos();
    QPointF delta = currentPos - m_lastMousePos;
    
    // 拖拽小车
    if (m_draggingCar && m_car) {
        // 将屏幕像素差转换为世界坐标差
        // 屏幕坐标：Y向下为正
        // 世界坐标：Y向上为正（OpenGL标准）
        // 所以Y需要反向，X不变
        QPointF worldDelta(delta.x() / m_zoom, -delta.y() / m_zoom);
        
        // 直接更新小车位置
        QPointF currentCarPos = m_car->getPosition();
        m_car->setPosition(currentCarPos + worldDelta);
        
        m_lastMousePos = currentPos;
        if (m_updateCallback) m_updateCallback();
        return;
    }
    
    // 平移视图
    if (m_mousePressed) {
        // Y轴同样需要反向
        m_pan += QPointF(delta.x() / m_zoom, -delta.y() / m_zoom);
        m_lastMousePos = currentPos;
        if (m_updateCallback) m_updateCallback();
    }
}

void Renderer2D::mouseReleaseEvent(QMouseEvent* event, int width, int height)
{
    if (event->button() == Qt::LeftButton) {
        m_mousePressed = false;
        m_draggingCar = false;
        
        // 恢复光标
        if (m_carSelected) {
            if (m_setCursorCallback) m_setCursorCallback(Qt::OpenHandCursor);
        } else {
            if (m_setCursorCallback) m_setCursorCallback(Qt::ArrowCursor);
        }
    }
}

void Renderer2D::wheelEvent(QWheelEvent* event)
{
    float delta = event->angleDelta().y() / 120.0f;
    float zoomFactor = 1.1f;
    
    if (delta > 0) {
        m_zoom *= zoomFactor;
    } else {
        m_zoom /= zoomFactor;
    }
    
    m_zoom = qBound(0.1f, m_zoom, 10.0f);
    if (m_updateCallback) m_updateCallback();
}

void Renderer2D::keyPressEvent(QKeyEvent* event)
{
    if (!m_car || !m_carSelected) return;
    
    QPointF carPos = m_car->getPosition();
    float carRotation = m_car->getRotation();
    float moveStep = 10.0f;
    float rotateStep = qDegreesToRadians(5.0f);
    
    switch (event->key()) {
    case Qt::Key_Up:
    case Qt::Key_W:
        carPos.setY(carPos.y() + moveStep);
        break;
    case Qt::Key_Down:
    case Qt::Key_S:
        carPos.setY(carPos.y() - moveStep);
        break;
    case Qt::Key_Left:
    case Qt::Key_A:
        carPos.setX(carPos.x() - moveStep);
        break;
    case Qt::Key_Right:
    case Qt::Key_D:
        carPos.setX(carPos.x() + moveStep);
        break;
    case Qt::Key_Q:
        carRotation += rotateStep;
        m_car->setRotation(carRotation);
        break;
    case Qt::Key_E:
        carRotation -= rotateStep;
        m_car->setRotation(carRotation);
        break;
    case Qt::Key_R:
        m_car->setRotation(0);
        break;
    case Qt::Key_Escape:
        m_carSelected = false;
        if (m_setCursorCallback) m_setCursorCallback(Qt::ArrowCursor);
        break;
    default:
        return;
    }
    
    m_car->setPosition(carPos);
    if (m_updateCallback) m_updateCallback();
}

// 视图控制
void Renderer2D::resetView()
{
    m_zoom = 1.0f;
    m_pan = QPointF(0, 0);
    if (m_updateCallback) m_updateCallback();
}

void Renderer2D::zoomIn()
{
    m_zoom *= 1.2f;
    m_zoom = qMin(m_zoom, 10.0f);
    if (m_updateCallback) m_updateCallback();
}

void Renderer2D::zoomOut()
{
    m_zoom /= 1.2f;
    m_zoom = qMax(m_zoom, 0.1f);
    if (m_updateCallback) m_updateCallback();
}

void Renderer2D::fitToScreen()
{
    if (!m_road) return;
    
    QPolygonF centerLine = m_road->getCenterLine();
    if (centerLine.isEmpty()) return;
    
    QRectF bounds = centerLine.boundingRect();
    float roadWidth = m_road->getWidth();
    bounds.adjust(-roadWidth, -roadWidth, roadWidth, roadWidth);
    
    // 计算合适的缩放比例（留出边距）
    m_zoom = 0.8f;
    m_pan = QPointF(-bounds.center().x(), -bounds.center().y());
    
    if (m_updateCallback) m_updateCallback();
}

// 坐标转换
QVector3D Renderer2D::screenToWorld(const QVector3D& screenPos, int width, int height) const
{
    QMatrix4x4 mvp = m_projectionMatrix * m_viewMatrix;
    QMatrix4x4 invMvp = mvp.inverted();
    
    float x = (screenPos.x() / (width / 2.0f)) - 1.0f;
    float y = 1.0f - (screenPos.y() / (height / 2.0f));
    
    QVector4D clipPos(x, y, 0, 1);
    QVector4D worldPos = invMvp * clipPos;
    
    return QVector3D(worldPos.x(), worldPos.y(), worldPos.z());
}

// 着色器工具
void Renderer2D::setUniformMatrix(QOpenGLShaderProgram* shader, const char* name, const QMatrix4x4& matrix)
{
    if (shader) {
        shader->setUniformValue(name, matrix);
    }
}

void Renderer2D::setUniformColor(QOpenGLShaderProgram* shader, const char* name, const QColor& color)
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

