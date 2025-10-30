#include "openglwidget.h"
#include "car.h"
#include "road.h"
#include <QtMath>
#include <QOpenGLShader>
#include <QMouseEvent>
#include <QKeyEvent>

OpenGLWidget::OpenGLWidget(QWidget *parent)
    : QOpenGLWidget(parent)
    , m_car(nullptr)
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
    m_zoom *= 1.5f;
    m_zoom = std::max(0.001f, m_zoom); // 只设置最小缩放限制，无上限
    update();
}

void OpenGLWidget::zoomOut()
{
    m_zoom /= 1.5f;
    m_zoom = std::max(0.001f, m_zoom); // 只设置最小缩放限制，无上限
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
        QPointF mousePos = event->pos();
        
        // 检查是否点击小车（不需要Ctrl键）
        if (m_car) {
            QPointF carPos = m_car->getPosition();
            
            // 将小车世界坐标转换为屏幕坐标
            QMatrix4x4 mvp = m_projectionMatrix * m_viewMatrix;
            QVector3D carWorld(carPos.x(), carPos.y(), 0);
            QVector3D carScreen = mvp.map(carWorld);
            
            // 转换到窗口坐标系
            float carScreenX = (carScreen.x() + 1.0f) * width() / 2.0f;
            float carScreenY = (1.0f - carScreen.y()) * height() / 2.0f;
            
            // 计算鼠标与小车在屏幕上的像素距离
            float screenDistance = qSqrt(qPow(mousePos.x() - carScreenX, 2) + 
                                        qPow(mousePos.y() - carScreenY, 2));
            
            // 使用固定的屏幕像素范围（50像素），不受缩放影响
            float clickRangePixels = 50.0f;
            
            if (screenDistance <= clickRangePixels) {
                // 选中小车
                m_carSelected = true;
                m_draggingCar = true;
                
                // 将鼠标坐标转换为世界坐标
                QVector3D screenPos(mousePos.x() - width()/2, height()/2 - mousePos.y(), 0);
                QVector3D worldPos = screenToWorld(screenPos);
                QPointF worldPoint(worldPos.x(), worldPos.y());
                
                // 记录拖动偏移
                m_carDragOffset = worldPoint - carPos;
                m_lastMousePos = mousePos;
                
                setCursor(Qt::ClosedHandCursor);
                update(); // 刷新显示选中状态
                return;
            }
        }
        
        // 点击空白处，取消选中
        m_carSelected = false;
        update();
        
        // 否则开始平移视图
        m_mousePressed = true;
        m_lastMousePos = mousePos;
        setCursor(Qt::ClosedHandCursor);
    }
}

void OpenGLWidget::mouseMoveEvent(QMouseEvent* event)
{
    QPointF currentPos = event->pos();
    
    if (m_draggingCar && m_car) {
        // 拖拽小车 - 使用简单直接的delta计算，完全跟手
        QPointF delta = currentPos - m_lastMousePos;
        
        // 将屏幕像素差转换为世界坐标差
        // 屏幕坐标：Y向下为正
        // 世界坐标：Y向上为正（OpenGL标准）
        // 所以Y需要反向，X不变
        QPointF worldDelta(delta.x() / m_zoom, -delta.y() / m_zoom);
        
        // 直接更新小车位置
        QPointF currentCarPos = m_car->getPosition();
        m_car->setPosition(currentCarPos + worldDelta);
        
        m_lastMousePos = currentPos;
        update();
    } else if (m_mousePressed) {
        // 平移视图 - Y轴同样需要反向
        QPointF delta = currentPos - m_lastMousePos;
        m_pan += QPointF(delta.x() / m_zoom, -delta.y() / m_zoom);
        m_lastMousePos = currentPos;
        update();
    }
}

void OpenGLWidget::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        m_mousePressed = false;
        m_draggingCar = false;
        
        // 如果小车被选中，显示手型光标
        if (m_carSelected) {
            setCursor(Qt::OpenHandCursor);
        } else {
            setCursor(Qt::ArrowCursor);
        }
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

void OpenGLWidget::keyPressEvent(QKeyEvent* event)
{
    if (!m_car || !m_carSelected) {
        QOpenGLWidget::keyPressEvent(event);
        return;
    }
    
    QPointF pos = m_car->getPosition();
    float rotationRadians = m_car->getRotation();
    float rotationDegrees = qRadiansToDegrees(rotationRadians);
    bool needUpdate = true;
    
    // 移动步长：细调1单位，粗调5单位
    float moveStep = (event->modifiers() & Qt::ShiftModifier) ? 5.0f : 1.0f;
    // 旋转步长：细调1度，粗调5度
    float rotateStepDegrees = (event->modifiers() & Qt::ShiftModifier) ? 5.0f : 1.0f;
    
    switch (event->key()) {
    case Qt::Key_Up:        // 上箭头：向前移动
    case Qt::Key_W:
        pos.setY(pos.y() + moveStep);
        break;
        
    case Qt::Key_Down:      // 下箭头：向后移动
    case Qt::Key_S:
        pos.setY(pos.y() - moveStep);
        break;
        
    case Qt::Key_Left:      // 左箭头：向左移动
    case Qt::Key_A:
        pos.setX(pos.x() - moveStep);
        break;
        
    case Qt::Key_Right:     // 右箭头：向右移动
    case Qt::Key_D:
        pos.setX(pos.x() + moveStep);
        break;
        
    case Qt::Key_Q:         // Q键：逆时针旋转
        rotationDegrees -= rotateStepDegrees;
        if (rotationDegrees < 0.0f) rotationDegrees += 360.0f;
        rotationRadians = qDegreesToRadians(rotationDegrees);
        break;
        
    case Qt::Key_E:         // E键：顺时针旋转
        rotationDegrees += rotateStepDegrees;
        if (rotationDegrees >= 360.0f) rotationDegrees -= 360.0f;
        rotationRadians = qDegreesToRadians(rotationDegrees);
        break;
        
    case Qt::Key_R:         // R键：重置角度为0
        rotationRadians = 0.0f;
        break;
        
    case Qt::Key_Escape:    // ESC键：取消选中
        m_carSelected = false;
        setCursor(Qt::ArrowCursor);
        break;
        
    default:
        needUpdate = false;
        QOpenGLWidget::keyPressEvent(event);
        break;
    }
    
    if (needUpdate && event->key() != Qt::Key_Escape) {
        m_car->setPosition(pos);
        m_car->setRotation(rotationRadians);
        update();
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
    
    // 绘制中心线（加粗线条）
    if (m_lineShader) {
        m_lineShader->bind();
        setUniformMatrix(m_lineShader, "projection", m_projectionMatrix);
        setUniformMatrix(m_lineShader, "view", m_viewMatrix);
        setUniformMatrix(m_lineShader, "model", m_modelMatrix);
        setUniformColor(m_lineShader, "color", QColor(255, 255, 0));
        
        QVector<QPointF> lineVertices = m_road->getLineVertices();
        if (lineVertices.size() >= 2) {
            // 绘制粗线条（使用三角形带绘制真正的粗线）
            float lineWidth = 2.5f; // 2.5cm宽的线条，符合真实比例
            
            glBegin(GL_TRIANGLE_STRIP);
            for (int i = 0; i < lineVertices.size(); ++i) {
                QPointF current = lineVertices[i];
                
                if (i == 0) {
                    // 第一个点
                    QPointF next = lineVertices[i + 1];
                    QPointF dir = next - current;
                    QPointF normal(-dir.y(), dir.x());
                    normal /= qSqrt(normal.x() * normal.x() + normal.y() * normal.y());
                    
                    QPointF left = current + normal * (lineWidth / 2.0f);
                    QPointF right = current - normal * (lineWidth / 2.0f);
                    
                    glVertex3f(left.x(), left.y(), 0);
                    glVertex3f(right.x(), right.y(), 0);
                } else if (i == lineVertices.size() - 1) {
                    // 最后一个点
                    QPointF prev = lineVertices[i - 1];
                    QPointF dir = current - prev;
                    QPointF normal(-dir.y(), dir.x());
                    normal /= qSqrt(normal.x() * normal.x() + normal.y() * normal.y());
                    
                    QPointF left = current + normal * (lineWidth / 2.0f);
                    QPointF right = current - normal * (lineWidth / 2.0f);
                    
                    glVertex3f(left.x(), left.y(), 0);
                    glVertex3f(right.x(), right.y(), 0);
                } else {
                    // 中间点
                    QPointF prev = lineVertices[i - 1];
                    QPointF next = lineVertices[i + 1];
                    QPointF dir1 = current - prev;
                    QPointF dir2 = next - current;
                    
                    QPointF normal1(-dir1.y(), dir1.x());
                    QPointF normal2(-dir2.y(), dir2.x());
                    normal1 /= qSqrt(normal1.x() * normal1.x() + normal1.y() * normal1.y());
                    normal2 /= qSqrt(normal2.x() * normal2.x() + normal2.y() * normal2.y());
                    
                    QPointF avgNormal = (normal1 + normal2) / 2.0f;
                    avgNormal /= qSqrt(avgNormal.x() * avgNormal.x() + avgNormal.y() * avgNormal.y());
                    
                    QPointF left = current + avgNormal * (lineWidth / 2.0f);
                    QPointF right = current - avgNormal * (lineWidth / 2.0f);
                    
                    glVertex3f(left.x(), left.y(), 0);
                    glVertex3f(right.x(), right.y(), 0);
                }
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
    
    // 如果小车被选中，绘制选中框
    if (m_carSelected) {
        glLineWidth(3.0f);
        setUniformColor(m_basicShader, "color", QColor(255, 200, 0)); // 金黄色高亮
        
        float padding = 5.0f; // 选中框边距
        glBegin(GL_LINE_LOOP);
        glVertex3f(-width/2 - padding, -height/2 - padding, 0);
        glVertex3f(width/2 + padding, -height/2 - padding, 0);
        glVertex3f(width/2 + padding, height/2 + padding, 0);
        glVertex3f(-width/2 - padding, height/2 + padding, 0);
        glEnd();
        
        // 绘制四个角的标记
        float cornerSize = 8.0f;
        glLineWidth(4.0f);
        
        // 左上角
        glBegin(GL_LINES);
        glVertex3f(-width/2 - padding, height/2 + padding, 0);
        glVertex3f(-width/2 - padding + cornerSize, height/2 + padding, 0);
        glVertex3f(-width/2 - padding, height/2 + padding, 0);
        glVertex3f(-width/2 - padding, height/2 + padding - cornerSize, 0);
        glEnd();
        
        // 右上角
        glBegin(GL_LINES);
        glVertex3f(width/2 + padding, height/2 + padding, 0);
        glVertex3f(width/2 + padding - cornerSize, height/2 + padding, 0);
        glVertex3f(width/2 + padding, height/2 + padding, 0);
        glVertex3f(width/2 + padding, height/2 + padding - cornerSize, 0);
        glEnd();
        
        // 左下角
        glBegin(GL_LINES);
        glVertex3f(-width/2 - padding, -height/2 - padding, 0);
        glVertex3f(-width/2 - padding + cornerSize, -height/2 - padding, 0);
        glVertex3f(-width/2 - padding, -height/2 - padding, 0);
        glVertex3f(-width/2 - padding, -height/2 - padding + cornerSize, 0);
        glEnd();
        
        // 右下角
        glBegin(GL_LINES);
        glVertex3f(width/2 + padding, -height/2 - padding, 0);
        glVertex3f(width/2 + padding - cornerSize, -height/2 - padding, 0);
        glVertex3f(width/2 + padding, -height/2 - padding, 0);
        glVertex3f(width/2 + padding, -height/2 - padding + cornerSize, 0);
        glEnd();
        
        glLineWidth(1.0f); // 恢复默认线宽
    }
    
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
        
        // 绘制传感器（合适的大小，避免重叠）
        float sensorSize = 0.4f; // 0.4cm的传感器尺寸，调小一半
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(0, 0, 0); // 中心点
        int segments = 8;
        for (int i = 0; i <= segments; ++i) {
            float angle = 2.0f * M_PI * i / segments;
            glVertex3f(qCos(angle) * sensorSize, qSin(angle) * sensorSize, 0);
        }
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

QVector3D OpenGLWidget::screenToWorld(const QVector3D& screenPos) const
{
    // 简化的坐标转换：直接使用视图变换的逆变换
    QMatrix4x4 inverseView = m_viewMatrix.inverted();
    
    // 屏幕坐标转视图坐标（考虑缩放和平移）
    QVector4D viewPos(
        (screenPos.x() - width()/2.0f) / m_zoom - m_pan.x(),
        (-screenPos.y() + height()/2.0f) / m_zoom - m_pan.y(),
        screenPos.z(),
        1.0f
    );
    
    // 视图坐标转世界坐标
    QVector4D world = inverseView * viewPos;
    
    return QVector3D(world.x(), world.y(), world.z());
}
