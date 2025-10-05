#pragma once

#include <QMouseEvent>
#include <QPointF>
#include <QQuickItem>
#include <QSGFlatColorMaterial>
#include <QSGGeometry>
#include <QSGGeometryNode>
#include <QVector>
#include <QtGlobal>

// 自定义 OpenGL 绘图控件
class GLPlotItem : public QQuickItem {
  Q_OBJECT
  Q_PROPERTY(
      QVector<QPointF> points READ points WRITE setPoints NOTIFY pointsChanged)
  Q_PROPERTY(QQuickItem *background READ background WRITE setBackground NOTIFY
                 backgroundChanged)
  Q_PROPERTY(QPointF hoveredPoint READ hoveredPoint NOTIFY hoveredPointChanged)
  Q_PROPERTY(
      bool hasHoveredPoint READ hasHoveredPoint NOTIFY hoveredPointChanged)
  Q_PROPERTY(QPointF mouseDataPos READ mouseDataPos NOTIFY mousePositionChanged)

  Q_PROPERTY(
      int maxPoints READ maxPoints WRITE setMaxPoints NOTIFY maxPointsChanged)
  Q_PROPERTY(int targetSamples READ targetSamples WRITE setTargetSamples NOTIFY
                 targetSamplesChanged)
  Q_PROPERTY(
      int batchSize READ batchSize WRITE setBatchSize NOTIFY batchSizeChanged)
  Q_PROPERTY(bool showAllData READ showAllData WRITE setShowAllData NOTIFY
                 showAllDataChanged)

  Q_PROPERTY(bool showGrid READ showGrid WRITE setShowGrid NOTIFY
                 showGridChanged)  // 新增：显示网格线

  Q_PROPERTY(QVariantList xAxisTicks READ xAxisTicks NOTIFY axisTicksChanged)
  Q_PROPERTY(QVariantList yAxisTicks READ yAxisTicks NOTIFY axisTicksChanged)

 public:
  explicit GLPlotItem(QQuickItem *parent = nullptr);

  // 所有点数
  QVector<QPointF> points() const { return m_points; }
  void setPoints(const QVector<QPointF> &points);

  QQuickItem *background() const { return m_background; }
  void setBackground(QQuickItem *bg);

  QPointF hoveredPoint() const { return m_hoveredPoint; }
  bool hasHoveredPoint() const;

  QPointF mouseDataPos() const { return mouse_data_pos_; }

  int maxPoints() const { return m_maxPoints; }
  void setMaxPoints(int value);

  int targetSamples() const { return m_targetSamples; }
  void setTargetSamples(int value);

  int batchSize() const { return m_batchSize; }
  void setBatchSize(int value);

  bool showAllData() const { return m_showAllData; }
  void setShowAllData(bool value);

  bool showGrid() const { return m_showGrid; }
  void setShowGrid(bool show);

  QVariantList xAxisTicks() const { return m_xAxisTicks; }
  QVariantList yAxisTicks() const { return m_yAxisTicks; }

  Q_INVOKABLE void resetTransform();

 signals:
  void pointsChanged();
  void backgroundChanged();
  void hoveredPointChanged();
  void mousePositionChanged();
  void maxPointsChanged();
  void targetSamplesChanged();
  void batchSizeChanged();
  void showAllDataChanged();
  void showGridChanged();
  void axisTicksChanged();

 protected:
  // 绘制节点函数
  QSGNode *updatePaintNode(QSGNode *oldNode,
                           UpdatePaintNodeData *data) override;
  void mousePressEvent(QMouseEvent *event) override;
  void mouseMoveEvent(QMouseEvent *event) override;
  void mouseReleaseEvent(QMouseEvent *event) override;
  void wheelEvent(QWheelEvent *event) override;

  void hoverMoveEvent(QHoverEvent *event) override;
  void hoverEnterEvent(QHoverEvent *event) override;
  void hoverLeaveEvent(QHoverEvent *event) override;

 private:
  void drawAxisTicks(QSGNode *parent);

  QPointF findNearestPointOnCurve(const QPointF &mousePos, qreal maxDist,
                                  bool &found);

  // 内存优化方法
  void updateSampledPoints();
  QVector<QPointF> getVisiblePoints() const;
  int calculateOptimalSampleCount() const;

  void drawAxes(QSGNode *parent);
  void drawAxisLabels(QSGNode *parent);
  QString formatAxisValue(qreal value) const;

  void updateAxisTicks();
  // 计算合适的刻度间隔
  qreal calculateNiceTickSpacing(qreal range, int targetTicks = 8) const;
  qreal calculateDataRange() const;

 private:
  QVector<QPointF> m_points;
  QPointF m_lastMousePos;
  bool m_panning = false;
  qreal m_scaleX = 1.0;
  qreal m_scaleY = 1.0;
  qreal m_offsetX = 0.0;
  qreal m_offsetY = 0.0;

  bool m_showGrid = true;    // 是否显示网格线
  qreal m_scaleXOnly = 1.0;  // 横轴单独缩放比例（shift+滚轮控制）

  QQuickItem *m_background = nullptr;
  QPointF m_hoveredPoint{qQNaN(), qQNaN()};  // 悬停最近点
  QPointF mouse_data_pos_{qQNaN(), qQNaN()};

  // 屏幕坐标，用于精确绘制十字（直接使用鼠标位置，避免反算误差）
  QPointF m_mouseScreenPos{qQNaN(), qQNaN()};
  int m_maxPoints = 1000000;   // 保存的最大点数
  int m_targetSamples = 4000;  // 目标采样点数
  int m_batchSize = 200;       // 批处理大小
  bool m_showAllData = true;   // 是否显示所有历史数据

  QVector<QPointF> m_sampledPoints;  // 采样后的点
  bool m_needsResample = true;       // 是否需要重新采样
  qreal m_lastViewportScale = 1.0;   // 上次采样时的缩放比例

  QVariantList m_xAxisTicks;
  QVariantList m_yAxisTicks;
};
