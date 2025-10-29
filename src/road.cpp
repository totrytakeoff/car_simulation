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
    
    // 计算传感器射线的终点
    QPointF rayEnd = position + QPointF(qCos(sensorAngle) * range, qSin(sensorAngle) * range);
    
    // 检查与中心线的交点
    float minDistance = range;
    QPointF closestPoint;
    bool found = false;
    
    for (int i = 0; i < m_centerLine.size() - 1; ++i) {
        QPointF intersection;
        if (lineIntersection(position, rayEnd, m_centerLine[i], m_centerLine[i + 1], intersection)) {
            float dist = QLineF(position, intersection).length();
            if (dist < minDistance) {
                minDistance = dist;
                closestPoint = intersection;
                found = true;
            }
        }
    }
    
    if (found) {
        info.detected = true;
        info.distance = minDistance;
        info.angle = qAtan2(closestPoint.y() - position.y(), closestPoint.x() - position.x());
        info.color = Qt::yellow; // 默认线条颜色
        info.confidence = qMax(0.0f, 1.0f - (minDistance / range));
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
