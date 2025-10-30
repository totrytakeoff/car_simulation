#include "road.h"
#include <QtMath>
#include <QLineF>
#include <QVector2D>
#include <algorithm>

Road::Road(QObject *parent)
    : QObject(parent)
    , m_width(50.0f)
    , m_type(STRAIGHT)
    , m_boundariesDirty(true)
{
}

void Road::setCenterLine(const QPolygonF& centerLine)
{
    m_centerLine = centerLine;
    m_boundariesDirty = true;
    emit roadChanged();
}

QPolygonF Road::getLeftBoundary() const
{
    if (m_boundariesDirty) {
        updateBoundaries();
    }
    return m_leftBoundary;
}

QPolygonF Road::getRightBoundary() const
{
    if (m_boundariesDirty) {
        updateBoundaries();
    }
    return m_rightBoundary;
}

Road::LineInfo Road::detectLineAt(const QPointF& position, float sensorAngle, float range) const
{
    LineInfo info;
    info.detected = false;
    info.distance = range;
    info.angle = 0.0f;
    info.color = Qt::white;
    info.confidence = 0.0f;
    
    if (m_centerLine.size() < 2) {
        return info;
    }
    
    // 循线传感器检测：找到距离传感器位置最近的中心线段
    // 线宽为2.5cm，传感器在线上或线附近时应该检测到
    float lineWidth = 2.5f; // 2.5cm线宽
    float minDistance = range;
    QPointF closestPoint;
    int closestSegmentIdx = -1;
    
    for (int i = 0; i < m_centerLine.size() - 1; ++i) {
        // 找到传感器位置到线段的最近点
        QPointF closest = closestPointOnLine(position, m_centerLine[i], m_centerLine[i + 1]);
        float dist = QLineF(position, closest).length();
        
        if (dist < minDistance) {
            minDistance = dist;
            closestPoint = closest;
            closestSegmentIdx = i;
        }
    }
    
    // 检查传感器是否在线宽范围内
    if (closestSegmentIdx >= 0 && minDistance <= lineWidth / 2.0f + range) {
        info.detected = true;
        info.distance = minDistance;
        
        // 计算线段方向
        QPointF lineDir = m_centerLine[closestSegmentIdx + 1] - m_centerLine[closestSegmentIdx];
        info.angle = qAtan2(lineDir.y(), lineDir.x());
        
        info.color = Qt::yellow; // 黄色线条
        
        // 置信度：距离线中心越近，置信度越高
        // 在线宽内（lineWidth/2范围内）置信度高
        if (minDistance <= lineWidth / 2.0f) {
            // 在线上
            info.confidence = 1.0f - (minDistance / (lineWidth / 2.0f)) * 0.3f; // 0.7-1.0
        } else {
            // 在线外但在检测范围内
            float extraRange = range;
            info.confidence = qMax(0.0f, 0.3f * (1.0f - (minDistance - lineWidth / 2.0f) / extraRange));
        }
    }
    
    return info;
}

void Road::createStraightRoad(const QPointF& start, const QPointF& end, float width)
{
    m_width = width;
    m_type = STRAIGHT;
    
    QPolygonF centerLine;
    centerLine << start << end;
    setCenterLine(centerLine);
    
    // 创建循线点（5cm宽的黄线）
    createLineFollowingPoints();
}

void Road::createLineFollowingPoints()
{
    m_linePoints.clear();
    
    if (m_centerLine.size() < 2) return;
    
    // 沿着中心线创建循线点，线宽2.5cm
    float lineWidth = 2.5f; // 2.5cm线宽
    float pointSpacing = 2.0f; // 每2cm一个点，减少点数
    float direction = 0.0f; // 方向
    float curvature = 0.0f; // 曲率
    
    for (int i = 0; i < m_centerLine.size() - 1; ++i) {
        QPointF start = m_centerLine[i];
        QPointF end = m_centerLine[i + 1];
        QLineF segment(start, end);
        float length = segment.length();
        
        // 计算线段方向
        direction = qAtan2(end.y() - start.y(), end.x() - start.x());
        
        int numPoints = static_cast<int>(length / pointSpacing);
        for (int j = 0; j <= numPoints; ++j) {
            float t = static_cast<float>(j) / numPoints;
            QPointF point = start + t * (end - start);
            
            LinePoint linePoint;
            linePoint.position = point;
            linePoint.direction = direction;
            linePoint.curvature = curvature;
            linePoint.speedLimit = 50.0; // 默认速度限制
            m_linePoints.append(linePoint);
        }
    }
}

void Road::createCircularRoad(const QPointF& center, float radius, float width, float startAngle, float endAngle)
{
    m_width = width;
    m_type = CURVE;
    
    QPolygonF centerLine;
    int segments = 50;
    float angleStep = (endAngle - startAngle) / segments;
    
    for (int i = 0; i <= segments; ++i) {
        float angle = startAngle + i * angleStep;
        QPointF point = center + QPointF(qCos(angle) * radius, qSin(angle) * radius);
        centerLine << point;
    }
    
    setCenterLine(centerLine);
}

void Road::createSShapeRoad(const QPointF& start, const QPointF& end, float width, float amplitude)
{
    m_width = width;
    m_type = CURVE;
    
    QPolygonF centerLine;
    int segments = 100;
    
    QPointF direction = end - start;
    float length = QLineF(start, end).length();
    float baseAngle = qAtan2(direction.y(), direction.x());
    
    for (int i = 0; i <= segments; ++i) {
        float t = float(i) / segments;
        float s = t * length;
        
        // S形曲线
        float offset = amplitude * qSin(M_PI * t * 2);
        
        QPointF basePoint = start + QPointF(qCos(baseAngle) * s, qSin(baseAngle) * s);
        QPointF perpendicular = QPointF(-qSin(baseAngle), qCos(baseAngle));
        QPointF point = basePoint + perpendicular * offset;
        
        centerLine << point;
    }
    
    setCenterLine(centerLine);
}

void Road::createRectangularTrack(const QPointF& center, float width, float height, float roadWidth)
{
    m_width = roadWidth;
    m_type = INTERSECTION;
    
    QPolygonF centerLine;
    float halfWidth = width / 2.0f;
    float halfHeight = height / 2.0f;
    
    // 矩形轨迹
    centerLine << QPointF(center.x() - halfWidth, center.y() - halfHeight);
    centerLine << QPointF(center.x() + halfWidth, center.y() - halfHeight);
    centerLine << QPointF(center.x() + halfWidth, center.y() + halfHeight);
    centerLine << QPointF(center.x() - halfWidth, center.y() + halfHeight);
    centerLine << QPointF(center.x() - halfWidth, center.y() - halfHeight);
    
    setCenterLine(centerLine);
}

// 新增赛道类型实现

// 直角弯道（90度转弯）
void Road::createRightAngleTurn(const QPointF& start, float width, bool turnRight)
{
    m_width = width;
    m_type = CURVE;
    
    QPolygonF centerLine;
    
    // 直线段长度
    float straightLength = 200.0f;
    
    // 弯道半径
    float radius = 80.0f;
    
    // 起点
    centerLine << start;
    
    // 第一段直线
    centerLine << QPointF(start.x() + straightLength, start.y());
    
    // 90度圆弧
    int arcSegments = 20;
    float startAngle = turnRight ? -M_PI / 2.0f : M_PI / 2.0f;
    float endAngle = turnRight ? 0.0f : M_PI;
    QPointF arcCenter = QPointF(start.x() + straightLength, 
                                start.y() + (turnRight ? radius : -radius));
    
    for (int i = 1; i <= arcSegments; ++i) {
        float t = float(i) / arcSegments;
        float angle = startAngle + t * (endAngle - startAngle);
        QPointF point = arcCenter + QPointF(qCos(angle) * radius, qSin(angle) * radius);
        centerLine << point;
    }
    
    // 第二段直线
    float endX = start.x() + straightLength + radius;
    float endY = start.y() + (turnRight ? radius : -radius);
    centerLine << QPointF(endX + straightLength, endY);
    
    setCenterLine(centerLine);
}

// U型弯道（180度掉头）
void Road::createUTurn(const QPointF& start, float width, float radius, bool turnRight)
{
    m_width = width;
    m_type = CURVE;
    
    QPolygonF centerLine;
    
    float straightLength = 200.0f; // 直道长度
    float trackWidth = 2 * radius;  // 跑道宽度（两条直道之间的距离）
    int arcSegments = 30;           // 圆弧分段数
    
    // 计算四个关键点（矩形的四个角）
    QPointF p1 = start; // 左下起点
    QPointF p2 = QPointF(start.x() + straightLength, start.y()); // 右下
    QPointF p3 = QPointF(start.x() + straightLength, start.y() + trackWidth); // 右上
    QPointF p4 = QPointF(start.x(), start.y() + trackWidth); // 左上
    
    // 第一段：底部直线（从左到右）
    centerLine << p1;
    
    // 添加底部直线的中间点，使线更平滑
    int straightSegments = 20;
    for (int i = 1; i < straightSegments; ++i) {
        float t = float(i) / straightSegments;
        QPointF point = p1 + (p2 - p1) * t;
        centerLine << point;
    }
    centerLine << p2;
    
    // 第二段：右侧半圆弧（从下到上，180度）
    QPointF rightArcCenter = QPointF(p2.x(), p2.y() + radius);
    for (int i = 1; i <= arcSegments; ++i) {
        float t = float(i) / arcSegments;
        float angle = -M_PI / 2.0f + t * M_PI; // 从-90度到90度
        QPointF point = rightArcCenter + QPointF(qCos(angle) * radius, qSin(angle) * radius);
        centerLine << point;
    }
    
    // 第三段：顶部直线（从右到左）
    for (int i = 1; i < straightSegments; ++i) {
        float t = float(i) / straightSegments;
        QPointF point = p3 + (p4 - p3) * t;
        centerLine << point;
    }
    centerLine << p4;
    
    // 第四段：左侧半圆弧（从上到下，180度）
    QPointF leftArcCenter = QPointF(p1.x(), p1.y() + radius);
    for (int i = 1; i <= arcSegments; ++i) {
        float t = float(i) / arcSegments;
        float angle = M_PI / 2.0f + t * M_PI; // 从90度到270度
        QPointF point = leftArcCenter + QPointF(qCos(angle) * radius, qSin(angle) * radius);
        centerLine << point;
    }
    
    // 闭合回到起点
    centerLine << p1;
    
    setCenterLine(centerLine);
}

// 急转弯道（可调角度）
void Road::createSharpTurn(const QPointF& start, float width, float angle, bool turnRight)
{
    m_width = width;
    m_type = CURVE;
    
    QPolygonF centerLine;
    
    float straightLength = 180.0f;
    float radius = 60.0f;
    
    centerLine << start;
    centerLine << QPointF(start.x() + straightLength, start.y());
    
    // 转弯圆弧
    float angleRad = qDegreesToRadians(angle);
    int arcSegments = 25;
    float startAngle = turnRight ? -M_PI / 2.0f : M_PI / 2.0f;
    float endAngle = turnRight ? (-M_PI / 2.0f + angleRad) : (M_PI / 2.0f - angleRad);
    
    QPointF arcCenter = QPointF(start.x() + straightLength, 
                                start.y() + (turnRight ? radius : -radius));
    
    for (int i = 1; i <= arcSegments; ++i) {
        float t = float(i) / arcSegments;
        float a = startAngle + t * (endAngle - startAngle);
        QPointF point = arcCenter + QPointF(qCos(a) * radius, qSin(a) * radius);
        centerLine << point;
    }
    
    // 出弯直线
    float lastAngle = endAngle;
    QPointF lastPoint = arcCenter + QPointF(qCos(lastAngle) * radius, qSin(lastAngle) * radius);
    QPointF direction = QPointF(qCos(lastAngle + M_PI / 2.0f), qSin(lastAngle + M_PI / 2.0f));
    centerLine << lastPoint + direction * 150.0f;
    
    setCenterLine(centerLine);
}

// 多重S弯道
void Road::createMultipleSCurve(const QPointF& start, const QPointF& end, float width, int numCurves)
{
    m_width = width;
    m_type = CURVE;
    
    QPolygonF centerLine;
    
    QPointF direction = end - start;
    float totalLength = QLineF(start, end).length();
    float baseAngle = qAtan2(direction.y(), direction.x());
    
    int segments = numCurves * 40;  // 每个S弯40个点
    
    for (int i = 0; i <= segments; ++i) {
        float t = float(i) / segments;
        float s = t * totalLength;
        
        // 多重正弦波形成连续S弯
        float amplitude = 60.0f;
        float frequency = numCurves * M_PI;
        float offset = amplitude * qSin(frequency * t);
        
        QPointF basePoint = start + QPointF(qCos(baseAngle) * s, qSin(baseAngle) * s);
        QPointF perpendicular = QPointF(-qSin(baseAngle), qCos(baseAngle));
        QPointF point = basePoint + perpendicular * offset;
        
        centerLine << point;
    }
    
    setCenterLine(centerLine);
}

// 椭圆赛道
void Road::createOvalTrack(const QPointF& center, float length, float width, float trackWidth)
{
    m_width = trackWidth;
    m_type = CURVE;
    
    QPolygonF centerLine;
    
    // 椭圆参数
    float a = length / 2.0f;  // 长半轴
    float b = width / 2.0f;   // 短半轴
    
    int segments = 100;
    for (int i = 0; i <= segments; ++i) {
        float angle = 2.0f * M_PI * i / segments;
        float x = center.x() + a * qCos(angle);
        float y = center.y() + b * qSin(angle);
        centerLine << QPointF(x, y);
    }
    
    setCenterLine(centerLine);
}

// 复杂综合赛道（包含多种弯道元素）
void Road::createComplexTrack(const QPointF& start, float trackWidth)
{
    m_width = trackWidth;
    m_type = CURVE;
    
    QPolygonF centerLine;
    
    QPointF current = start;
    
    // 1. 起点直线段
    centerLine << current;
    current = QPointF(current.x() + 150, current.y());
    centerLine << current;
    
    // 2. 右转90度
    float radius = 70.0f;
    for (int i = 1; i <= 15; ++i) {
        float angle = -M_PI / 2.0f + (M_PI / 2.0f) * i / 15.0f;
        centerLine << current + QPointF(radius * qCos(angle), 
                                       radius + radius * qSin(angle));
    }
    current = QPointF(current.x() + radius, current.y() + radius);
    
    // 3. 直线
    centerLine << QPointF(current.x(), current.y() + 100);
    current = QPointF(current.x(), current.y() + 100);
    
    // 4. S弯
    for (int i = 0; i <= 30; ++i) {
        float t = i / 30.0f;
        float offset = 40.0f * qSin(2 * M_PI * t);
        centerLine << QPointF(current.x() + offset, current.y() + t * 150);
    }
    current = QPointF(current.x(), current.y() + 150);
    
    // 5. 左转90度
    for (int i = 1; i <= 15; ++i) {
        float angle = M_PI / 2.0f - (M_PI / 2.0f) * i / 15.0f;
        centerLine << current + QPointF(-radius + radius * qCos(angle), 
                                       radius * qSin(angle));
    }
    current = QPointF(current.x() - radius, current.y() + radius);
    
    // 6. 终点直线
    centerLine << QPointF(current.x() - 150, current.y());
    
    setCenterLine(centerLine);
}

// 之字形赛道
void Road::createZigzagTrack(const QPointF& start, float width, int segments, float amplitude)
{
    m_width = width;
    m_type = CURVE;
    
    QPolygonF centerLine;
    
    centerLine << start;
    
    float segmentLength = 100.0f;
    QPointF current = start;
    
    for (int i = 0; i < segments; ++i) {
        // 交替左右
        float offset = (i % 2 == 0) ? amplitude : -amplitude;
        current = QPointF(current.x() + segmentLength, current.y() + offset);
        centerLine << current;
    }
    
    // 最后一段回到中线
    centerLine << QPointF(current.x() + segmentLength, start.y());
    
    setCenterLine(centerLine);
}

void Road::addObstacle(const QPointF& position, float radius, const QColor& color)
{
    Obstacle obstacle;
    obstacle.position = position;
    obstacle.radius = radius;
    obstacle.color = color;
    m_obstacles.append(obstacle);
    emit roadChanged();
}

void Road::clearObstacles()
{
    m_obstacles.clear();
    emit roadChanged();
}

bool Road::checkCollision(const QPointF& position, float radius) const
{
    // 检查与障碍物的碰撞
    for (const Obstacle& obstacle : m_obstacles) {
        float dist = QLineF(position, obstacle.position).length();
        if (dist < radius + obstacle.radius) {
            return true;
        }
    }
    
    // 检查是否在道路范围内
    if (!isOnRoad(position)) {
        return true;
    }
    
    return false;
}

bool Road::isOnRoad(const QPointF& position) const
{
    if (m_centerLine.size() < 2) {
        return false;
    }
    
    // 找到最近的中心线段
    float minDistance = m_width;
    
    for (int i = 0; i < m_centerLine.size() - 1; ++i) {
        float dist = distanceToLine(position, m_centerLine[i], m_centerLine[i + 1]);
        minDistance = qMin(minDistance, dist);
    }
    
    return minDistance <= m_width / 2.0f;
}

QVector<QPointF> Road::getRoadVertices() const
{
    QVector<QPointF> vertices;
    
    QPolygonF leftBoundary = getLeftBoundary();
    QPolygonF rightBoundary = getRightBoundary();
    
    // 添加道路边界顶点
    for (const QPointF& point : leftBoundary) {
        vertices << point;
    }
    
    for (int i = rightBoundary.size() - 1; i >= 0; --i) {
        vertices << rightBoundary[i];
    }
    
    return vertices;
}

QVector<QPointF> Road::getLineVertices() const
{
    QVector<QPointF> vertices;
    
    for (const QPointF& point : m_centerLine) {
        vertices << point;
    }
    
    return vertices;
}

QVector<QPointF> Road::getObstacleVertices() const
{
    QVector<QPointF> vertices;
    
    for (const Obstacle& obstacle : m_obstacles) {
        int segments = 20;
        for (int i = 0; i < segments; ++i) {
            float angle = 2.0f * M_PI * i / segments;
            QPointF point = obstacle.position + QPointF(qCos(angle) * obstacle.radius, qSin(angle) * obstacle.radius);
            vertices << point;
        }
    }
    
    return vertices;
}

void Road::updateBoundaries() const
{
    if (m_centerLine.size() < 2) {
        m_leftBoundary.clear();
        m_rightBoundary.clear();
        m_boundariesDirty = false;
        return;
    }
    
    m_leftBoundary = calculateBoundary(m_centerLine, m_width / 2.0f);
    m_rightBoundary = calculateBoundary(m_centerLine, -m_width / 2.0f);
    m_boundariesDirty = false;
}

QPolygonF Road::calculateBoundary(const QPolygonF& centerLine, float offset) const
{
    QPolygonF boundary;
    
    for (int i = 0; i < centerLine.size(); ++i) {
        QPointF point;
        
        if (i == 0) {
            // 第一个点
            QPointF direction = centerLine[1] - centerLine[0];
            float angle = qAtan2(direction.y(), direction.x()) + M_PI / 2.0f;
            point = centerLine[0] + QPointF(qCos(angle) * offset, qSin(angle) * offset);
        } else if (i == centerLine.size() - 1) {
            // 最后一个点
            QPointF direction = centerLine[i] - centerLine[i - 1];
            float angle = qAtan2(direction.y(), direction.x()) + M_PI / 2.0f;
            point = centerLine[i] + QPointF(qCos(angle) * offset, qSin(angle) * offset);
        } else {
            // 中间点：计算平均法线
            QPointF dir1 = centerLine[i] - centerLine[i - 1];
            QPointF dir2 = centerLine[i + 1] - centerLine[i];
            
            float angle1 = qAtan2(dir1.y(), dir1.x()) + M_PI / 2.0f;
            float angle2 = qAtan2(dir2.y(), dir2.x()) + M_PI / 2.0f;
            
            float avgAngle = (angle1 + angle2) / 2.0f;
            point = centerLine[i] + QPointF(qCos(avgAngle) * offset, qSin(avgAngle) * offset);
        }
        
        boundary << point;
    }
    
    return boundary;
}

float Road::distanceToLine(const QPointF& point, const QPointF& lineStart, const QPointF& lineEnd) const
{
    QLineF line(lineStart, lineEnd);
    QPointF closest = closestPointOnLine(point, lineStart, lineEnd);
    return QLineF(point, closest).length();
}

QPointF Road::closestPointOnLine(const QPointF& point, const QPointF& lineStart, const QPointF& lineEnd) const
{
    QLineF line(lineStart, lineEnd);
    QPointF closest;
    
    // 投影点到线段上
    float t = QPointF::dotProduct(point - lineStart, lineEnd - lineStart) / QPointF::dotProduct(lineEnd - lineStart, lineEnd - lineStart);
    t = qBound(0.0f, t, 1.0f);
    
    closest = lineStart + t * (lineEnd - lineStart);
    return closest;
}

bool Road::lineIntersection(const QPointF& p1, const QPointF& p2, const QPointF& p3, const QPointF& p4, QPointF& intersection) const
{
    float x1 = p1.x(), y1 = p1.y();
    float x2 = p2.x(), y2 = p2.y();
    float x3 = p3.x(), y3 = p3.y();
    float x4 = p4.x(), y4 = p4.y();
    
    float denom = (x1 - x2) * (y3 - y4) - (y1 - y2) * (x3 - x4);
    if (qAbs(denom) < 1e-10) {
        return false; // 平行线
    }
    
    float t = ((x1 - x3) * (y3 - y4) - (y1 - y3) * (x3 - x4)) / denom;
    float u = -((x1 - x2) * (y1 - y3) - (y1 - y2) * (x1 - x3)) / denom;
    
    if (t >= 0 && t <= 1 && u >= 0 && u <= 1) {
        intersection = QPointF(x1 + t * (x2 - x1), y1 + t * (y2 - y1));
        return true;
    }
    
    return false;
}
