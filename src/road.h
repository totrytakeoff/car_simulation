#ifndef ROAD_H
#define ROAD_H

#include <QObject>
#include <QPointF>
#include <QPolygonF>
#include <QVector>
#include <QColor>

class Road : public QObject
{
    Q_OBJECT

public:
    explicit Road(QObject *parent = nullptr);
    
    // 道路几何
    QPolygonF getCenterLine() const { return m_centerLine; }
    float getWidth() const { return m_width; }
    void setCenterLine(const QPolygonF& centerLine);
    void setWidth(float width) { m_width = width; }
    
    // 循线点结构
    struct LinePoint {
        QPointF position;
        float direction;
        float curvature;
        float speedLimit;
    };
    
    QVector<LinePoint> getLinePoints() const { return m_linePoints; }
    
    // 道路边界
    QPolygonF getLeftBoundary() const;
    QPolygonF getRightBoundary() const;
    
    // 线条检测
    struct LineInfo {
        bool detected;
        float distance;      // 到线的距离
        float angle;         // 线的角度
        QColor color;        // 线的颜色
        float confidence;    // 检测置信度
    };
    
    LineInfo detectLineAt(const QPointF& position, float sensorAngle, float range) const;
    
    // 道路类型
    enum RoadType {
        STRAIGHT,
        CURVE,
        INTERSECTION,
        PARKING_LOT
    };
    
    RoadType getType() const { return m_type; }
    void setType(RoadType type) { m_type = type; }
    
    // 预设道路
    void createStraightRoad(const QPointF& start, const QPointF& end, float width);
    void createCircularRoad(const QPointF& center, float radius, float width, float startAngle, float endAngle);
    void createSShapeRoad(const QPointF& start, const QPointF& end, float width, float amplitude);
    void createRectangularTrack(const QPointF& center, float width, float height, float roadWidth);
    
    // 新增：各种弯道赛道
    void createRightAngleTurn(const QPointF& start, float width, bool turnRight = true);
    void createUTurn(const QPointF& start, float width, float radius, bool turnRight = true);
    void createSharpTurn(const QPointF& start, float width, float angle = 60.0f, bool turnRight = true);
    void createMultipleSCurve(const QPointF& start, const QPointF& end, float width, int numCurves = 3);
    void createOvalTrack(const QPointF& center, float length, float width, float trackWidth);
    void createComplexTrack(const QPointF& start, float trackWidth);
    void createZigzagTrack(const QPointF& start, float width, int segments = 5, float amplitude = 50.0f);
    
    // 障碍物
    struct Obstacle {
        QPointF position;
        float radius;
        QColor color;
    };
    
    void addObstacle(const QPointF& position, float radius, const QColor& color = Qt::red);
    void clearObstacles();
    QVector<Obstacle> getObstacles() const { return m_obstacles; }
    
    // 检查碰撞
    bool checkCollision(const QPointF& position, float radius) const;
    bool isOnRoad(const QPointF& position) const;
    
    // 渲染数据
    QVector<QPointF> getRoadVertices() const;
    QVector<QPointF> getLineVertices() const;
    QVector<QPointF> getObstacleVertices() const;

signals:
    void roadChanged();

private:
    QPolygonF m_centerLine;    // 道路中心线
    float m_width;             // 道路宽度
    RoadType m_type;           // 道路类型
    
    QVector<Obstacle> m_obstacles;  // 障碍物列表
    QVector<LinePoint> m_linePoints; // 循线点列表
    
    // 内部计算方法
    void updateBoundaries() const;
    QPolygonF calculateBoundary(const QPolygonF& centerLine, float offset) const;
    float distanceToLine(const QPointF& point, const QPointF& lineStart, const QPointF& lineEnd) const;
    QPointF closestPointOnLine(const QPointF& point, const QPointF& lineStart, const QPointF& lineEnd) const;
    bool lineIntersection(const QPointF& p1, const QPointF& p2, const QPointF& p3, const QPointF& p4, QPointF& intersection) const;
    
    // 缓存的边界
    mutable QPolygonF m_leftBoundary;
    mutable QPolygonF m_rightBoundary;
    mutable bool m_boundariesDirty;
    
    // 循线点生成
    void createLineFollowingPoints();
    void createObstacleAvoidancePoints();
};

#endif // ROAD_H
