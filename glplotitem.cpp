#include "glplotitem.h"

#include <GL/gl.h>

#include <QSGFlatColorMaterial>
#include <QSGGeometry>
#include <QSGGeometryNode>
#include <QtMath>

GLPlotItem::GLPlotItem(QQuickItem *parent) : QQuickItem(parent) {
  setFlag(ItemHasContents, true);
  setAcceptedMouseButtons(Qt::AllButtons);  // 接受所有 button 操作
  setAcceptHoverEvents(true);               // 接受悬浮事件
}

void GLPlotItem::setPoints(const QVector<QPointF> &points) {
  if (m_points == points) return;
  m_points = points;
  m_needsResample = true;  // 标记需要重新采样
  emit pointsChanged();
  update();
}

void GLPlotItem::setBackground(QQuickItem *bg) {
  if (m_background == bg) return;
  if (m_background) {
    m_background->setParentItem(nullptr);
  }
  m_background = bg;
  if (m_background) {
    m_background->setParentItem(this);
    // 可选：调整背景大小以填充
    m_background->setWidth(width());
    m_background->setHeight(height());
  }
  emit backgroundChanged();
}

bool GLPlotItem::hasHoveredPoint() const {
  return !qIsNaN(m_hoveredPoint.x()) && !qIsNaN(m_hoveredPoint.y());
}

void GLPlotItem::setMaxPoints(int value) {
  if (m_maxPoints != value && value > 0) {
    m_maxPoints = value;
    emit maxPointsChanged();
  }
}

void GLPlotItem::setTargetSamples(int value) {
  if (m_targetSamples != value && value > 0) {
    m_targetSamples = value;
    update();
    emit targetSamplesChanged();
  }
}

void GLPlotItem::setBatchSize(int value) {
  if (m_batchSize != value && value > 0) {
    m_batchSize = value;
    emit batchSizeChanged();
  }
}

void GLPlotItem::setShowAllData(bool value) {
  if (m_showAllData != value) {
    m_showAllData = value;
    update();
    emit showAllDataChanged();
  }
}

void GLPlotItem::setShowGrid(bool show) {
  if (m_showGrid != show) {
    m_showGrid = show;
    update();
    emit showGridChanged();
  }
}

void GLPlotItem::resetTransform() {
  m_scaleX = 1.0;
  m_scaleY = 1.0;
  m_offsetX = 0.0;
  m_offsetY = 0.0;
  update();
}

QSGNode *GLPlotItem::updatePaintNode(QSGNode *oldNode,
                                     QQuickItem::UpdatePaintNodeData *data) {
  Q_UNUSED(data);

  QSGNode *root = oldNode;
  QSGClipNode *clipNode = nullptr;
  QSGGeometryNode *lineNode = nullptr;
  QSGGeometryNode *crossNode = nullptr;
  QSGGeometryNode *baselineNode = nullptr;
  QSGNode *gridNode = nullptr;
  QSGGeometryNode *hoverPointNode = nullptr;

  if (!root) {
    root = new QSGNode;

    // 创建裁剪节点，限制绘制范围在控件边界内
    clipNode = new QSGClipNode;
    clipNode->setIsRectangular(true);
    clipNode->setClipRect(QRectF(0, 0, width(), height()));
    root->appendChildNode(clipNode);

    // 所有绘制节点都作为裁剪节点的子节点
    // 1. 网格节点（第0个子节点）
    gridNode = new QSGNode;
    // root->appendChildNode(gridNode);
    clipNode->appendChildNode(gridNode);

    // 2. 基准线节点（第1个子节点）
    baselineNode = new QSGGeometryNode;
    auto *baseGeom =
        new QSGGeometry(QSGGeometry::defaultAttributes_Point2D(), 2);
    baseGeom->setDrawingMode(GL_LINES);
    baselineNode->setGeometry(baseGeom);
    baselineNode->setFlag(QSGNode::OwnsGeometry);
    auto *baseMat = new QSGFlatColorMaterial;
    baseMat->setColor(QColor(200, 200, 200));
    baselineNode->setMaterial(baseMat);
    baselineNode->setFlag(QSGNode::OwnsMaterial);
    // root->appendChildNode(baselineNode);
    clipNode->appendChildNode(baselineNode);

    // 3. 主曲线节点（第2个子节点）
    lineNode = new QSGGeometryNode;
    auto *lineGeom =
        new QSGGeometry(QSGGeometry::defaultAttributes_Point2D(), 0);
    lineGeom->setLineWidth(2.0f);
    lineGeom->setDrawingMode(GL_LINE_STRIP);
    lineNode->setGeometry(lineGeom);
    lineNode->setFlag(QSGNode::OwnsGeometry);
    auto *lineMat = new QSGFlatColorMaterial;
    lineMat->setColor(Qt::blue);
    lineNode->setMaterial(lineMat);
    lineNode->setFlag(QSGNode::OwnsMaterial);
    // root->appendChildNode(lineNode);
    clipNode->appendChildNode(lineNode);

    // 4. 悬停点标记（第3个子节点）
    hoverPointNode = new QSGGeometryNode;
    auto *hoverGeom =
        new QSGGeometry(QSGGeometry::defaultAttributes_Point2D(), 0);
    hoverGeom->setDrawingMode(GL_LINES);
    hoverPointNode->setGeometry(hoverGeom);
    hoverPointNode->setFlag(QSGNode::OwnsGeometry);
    auto *hoverMat = new QSGFlatColorMaterial;
    hoverMat->setColor(Qt::yellow);
    hoverPointNode->setMaterial(hoverMat);
    hoverPointNode->setFlag(QSGNode::OwnsMaterial);
    // root->appendChildNode(hoverPointNode);
    clipNode->appendChildNode(hoverPointNode);

    // 5. 十字线节点（第4个子节点）
    crossNode = new QSGGeometryNode;
    auto *crossGeom =
        new QSGGeometry(QSGGeometry::defaultAttributes_Point2D(), 0);
    crossGeom->setDrawingMode(GL_LINES);
    crossNode->setGeometry(crossGeom);
    crossNode->setFlag(QSGNode::OwnsGeometry);
    auto *crossMat = new QSGFlatColorMaterial;
    crossMat->setColor(Qt::red);
    crossNode->setMaterial(crossMat);
    crossNode->setFlag(QSGNode::OwnsMaterial);
    root->appendChildNode(crossNode);  // root 不受裁剪限制

  } else {
    // 安全地恢复子节点
    if (root->childCount() >= 2) {
      clipNode = static_cast<QSGClipNode *>(root->childAtIndex(0));
      crossNode = static_cast<QSGGeometryNode *>(root->childAtIndex(1));
      // 更新裁剪矩形大小，适应窗口变化
      if (clipNode) {
        clipNode->setClipRect(QRectF(0, 0, width(), height()));

        // 从裁剪节点获取子节点
        if (clipNode->childCount() >= 4) {
          gridNode = clipNode->childAtIndex(0);
          baselineNode =
              static_cast<QSGGeometryNode *>(clipNode->childAtIndex(1));
          lineNode = static_cast<QSGGeometryNode *>(clipNode->childAtIndex(2));
          hoverPointNode =
              static_cast<QSGGeometryNode *>(clipNode->childAtIndex(3));
        }
      }
    }

    // // 更新裁剪矩形
    // if (clipNode) {
    //   clipNode->setClipRect(QRectF(0, 0, width(), height()));
    // }
    // 如果节点结构损坏，重新创建
    if (!clipNode || !gridNode || !baselineNode || !lineNode ||
        !hoverPointNode || !crossNode) {
      qWarning("GLPlotItem: Node structure corrupted, recreating...");
      delete root;
      return updatePaintNode(nullptr, data);
    }
  }

  // 清除并重建网格（安全检查）
  if (gridNode) {
    QSGNode *child;
    while ((child = gridNode->firstChild())) {
      gridNode->removeChildNode(child);
      delete child;
    }

    if (m_showGrid) {
      drawAxisTicks(gridNode);
    }
  }

  // 更新基准线 y=0
  if (baselineNode && baselineNode->geometry()) {
    qreal y0 = height() - (0.0 + m_offsetY) * m_scaleY;
    auto *bg = baselineNode->geometry();

    // 基准线现在被裁剪节点限制，可以安全绘制
    bg->allocate(2);
    auto *bv = bg->vertexDataAsPoint2D();
    if (bv) {
      bv[0].x = -width();  // 扩展绘制范围，让裁剪节点处理边界
      bv[0].y = y0;
      bv[1].x = width() * 2;
      bv[1].y = y0;
    }
    baselineNode->markDirty(QSGNode::DirtyGeometry);
  }

  // 更新主曲线
  if (lineNode && lineNode->geometry()) {
    auto *lineGeom = lineNode->geometry();
    int n = m_points.size();

    if (n == 0) {
      lineGeom->allocate(0);
    } else {
      // 限制最大绘制点数，避免内存问题
      int maxRenderPoints = qMin(n, 20000);
      int step = qMax(1, n / maxRenderPoints);
      int actualPoints = (n + step - 1) / step;

      if (actualPoints > 0) {
        lineGeom->allocate(actualPoints);
        auto *vertices = lineGeom->vertexDataAsPoint2D();

        if (vertices) {
          int vi = 0;
          for (int i = 0; i < n && vi < actualPoints; i += step) {
            qreal x = (m_points[i].x() + m_offsetX) * m_scaleX * m_scaleXOnly;
            qreal y = height() - (m_points[i].y() + m_offsetY) * m_scaleY;

            // 现在可以绘制任意范围的点，裁剪节点会处理边界
            vertices[vi].x = x;
            vertices[vi].y = y;
            ++vi;
          }

          // 如果实际使用的点数少于分配的，重新调整
          if (vi < actualPoints) {
            lineGeom->allocate(vi);
          }
        }
      }
    }
    lineNode->markDirty(QSGNode::DirtyGeometry);
  }

  // 更新悬停点标记（安全检查）
  if (hoverPointNode && hoverPointNode->geometry()) {
    auto *hg = hoverPointNode->geometry();
    bool showHover = !qIsNaN(m_hoveredPoint.x()) && !qIsNaN(m_hoveredPoint.y());
    if (showHover) {
      qreal sx = (m_hoveredPoint.x() + m_offsetX) * m_scaleX * m_scaleXOnly;
      qreal sy = height() - (m_hoveredPoint.y() + m_offsetY) * m_scaleY;
      const qreal r = 6.0;

      hg->allocate(4);  // 简化为十字，避免复杂几何
      auto *hv = hg->vertexDataAsPoint2D();
      if (hv) {
        hv[0].x = sx - r;
        hv[0].y = sy;
        hv[1].x = sx + r;
        hv[1].y = sy;
        hv[2].x = sx;
        hv[2].y = sy - r;
        hv[3].x = sx;
        hv[3].y = sy + r;
      }
    } else {
      hg->allocate(0);
    }
    hoverPointNode->markDirty(QSGNode::DirtyGeometry);
  }

  // 更新十字线（不受裁剪限制，可以跨越整个控件）
  if (crossNode && crossNode->geometry()) {
    auto *crossGeom = crossNode->geometry();
    if (!qIsNaN(m_mouseScreenPos.x()) && !qIsNaN(m_mouseScreenPos.y())) {
      crossGeom->allocate(4);
      auto *vertices = crossGeom->vertexDataAsPoint2D();
      if (vertices) {
        // 水平线
        vertices[0].x = 0;
        vertices[0].y = m_mouseScreenPos.y();
        vertices[1].x = width();
        vertices[1].y = m_mouseScreenPos.y();
        // 垂直线
        vertices[2].x = m_mouseScreenPos.x();
        vertices[2].y = 0;
        vertices[3].x = m_mouseScreenPos.x();
        vertices[3].y = height();
      }
    } else {
      crossGeom->allocate(0);
    }
    crossNode->markDirty(QSGNode::DirtyGeometry);
  }

  updateAxisTicks();
  return root;
}

void GLPlotItem::mousePressEvent(QMouseEvent *event) {
  if (event->button() == Qt::LeftButton) {
    m_lastMousePos = event->position();
    m_panning = true;
  }
  QQuickItem::mousePressEvent(event);
}

void GLPlotItem::mouseMoveEvent(QMouseEvent *event) {
  if (m_panning) {
    QPointF delta = event->position() - m_lastMousePos;
    m_lastMousePos = event->position();

    // 计算拖拽偏移
    qreal deltaX = delta.x() / (m_scaleX * m_scaleXOnly);
    qreal deltaY = delta.y() / m_scaleY;

    // 判断是否按住Shift键，只在X轴方向平移
    if (event->modifiers() & Qt::ShiftModifier) {
      m_offsetX += deltaX;
    } else {
      // 正常平移，同时在X和Y轴方向
      m_offsetX += deltaX;
      m_offsetY -= deltaY;  // Y轴方向相反（屏幕坐标系转数据坐标系）
    }

    // 标记需要重新采样
    m_needsResample = true;
    update();
  }

  // 更新鼠标数据位置
  mouse_data_pos_.setX(event->position().x() / (m_scaleX * m_scaleXOnly) -
                       m_offsetX);
  mouse_data_pos_.setY((height() - event->position().y()) / m_scaleY -
                       m_offsetY);
  m_mouseScreenPos = event->position();

  // 更新十字线
  bool found;
  m_hoveredPoint = findNearestPointOnCurve(event->position(), 10, found);
  emit hoveredPointChanged();
  emit mousePositionChanged();

  QQuickItem::mouseMoveEvent(event);
}

void GLPlotItem::mouseReleaseEvent(QMouseEvent *event) {
  if (event->button() == Qt::LeftButton) {
    m_panning = false;
  }
  QQuickItem::mouseReleaseEvent(event);
}

void GLPlotItem::wheelEvent(QWheelEvent *event) {
  const qreal delta = event->angleDelta().y();
  if (qFuzzyIsNull(delta)) return;

  // Check if Shift key is pressed - do horizontal panning
  if (event->modifiers() & Qt::ShiftModifier) {
    // Pan left or right based on wheel direction
    qreal panStep = width() * 0.05 / (m_scaleX * m_scaleXOnly);

    if (delta > 0)
      m_offsetX -= panStep;
    else
      m_offsetX += panStep;
  } else {
    // Normal zooming behavior
    qreal factor = delta > 0 ? 1.1 : 0.9;
    const qreal minScale = 0.1;
    const qreal maxScale = 100.0;

    QPointF pos = event->position();
    qreal dataX_before = pos.x() / (m_scaleX * m_scaleXOnly) - m_offsetX;
    qreal dataY_before = (height() - pos.y()) / m_scaleY - m_offsetY;

    // Scale both axes
    m_scaleX *= factor;
    m_scaleY *= factor;
    m_scaleX = qBound(minScale, m_scaleX, maxScale);
    m_scaleY = qBound(minScale, m_scaleY, maxScale);

    // Keep mouse position unchanged
    m_offsetX = pos.x() / (m_scaleX * m_scaleXOnly) - dataX_before;
    m_offsetY = (height() - pos.y()) / m_scaleY - dataY_before;
  }

  // 标记需要重新采样
  m_needsResample = true;
  update();
}

void GLPlotItem::hoverEnterEvent(QHoverEvent *event) {
  Q_UNUSED(event);
  // 开始悬停时可初始化
}

// void GLPlotItem::hoverLeaveEvent(QHoverEvent *event) {
//   Q_UNUSED(event);
//   // 清除悬停点（用 NaN 表示无效）
//   m_hoveredPoint = QPointF(qQNaN(), qQNaN());
//   emit hoveredPointChanged();
// }

void GLPlotItem::hoverLeaveEvent(QHoverEvent *event) {
  Q_UNUSED(event);
  // 清除鼠标数据坐标与悬停点
  mouse_data_pos_ = QPointF(qQNaN(), qQNaN());
  emit mousePositionChanged();

  m_hoveredPoint = QPointF(qQNaN(), qQNaN());
  emit hoveredPointChanged();
  update();
}

void GLPlotItem::hoverMoveEvent(QHoverEvent *event) {
  QPointF mousePos = event->position();  // 使用 position() 而不是 pos()
  m_mouseScreenPos = mousePos;

  // 实时鼠标对应数据坐标
  qreal dataX = mousePos.x() / (m_scaleX * m_scaleXOnly) - m_offsetX;
  qreal dataY = (height() - mousePos.y()) / m_scaleY - m_offsetY;
  QPointF newMouseDataPos(dataX, dataY);

  if (qIsNaN(mouse_data_pos_.x()) || newMouseDataPos != mouse_data_pos_) {
    mouse_data_pos_ = newMouseDataPos;
    emit mousePositionChanged();
    update();
  }

  // 使用改进的最近点查找
  bool found = false;
  const qreal thresh = 20.0;  // 增大阈值，让悬停点更容易被找到
  QPointF nearest = findNearestPointOnCurve(mousePos, thresh, found);

  if (found) {
    if (qIsNaN(m_hoveredPoint.x()) || nearest != m_hoveredPoint) {
      m_hoveredPoint = nearest;
      emit hoveredPointChanged();
      update();
    }
  } else {
    if (!qIsNaN(m_hoveredPoint.x()) || !qIsNaN(m_hoveredPoint.y())) {
      m_hoveredPoint = QPointF(qQNaN(), qQNaN());
      emit hoveredPointChanged();
      update();
    }
  }
}

void GLPlotItem::drawAxisTicks(QSGNode *parent) {
  if (!parent || width() <= 0 || height() <= 0) return;

  const qreal margin = 40;  // 为坐标轴标签留出空间
  QColor gridColor(120, 120, 120, 80);
  QColor axisColor(200, 200, 200, 200);

  // 计算可见数据范围
  qreal leftDataX = -m_offsetX;
  qreal rightDataX = width() / (m_scaleX * m_scaleXOnly) - m_offsetX;
  qreal bottomDataY = -(height() - margin) / m_scaleY - m_offsetY;
  qreal topDataY = -margin / m_scaleY - m_offsetY;

  // 计算合适的刻度间隔
  qreal xRange = rightDataX - leftDataX;
  qreal yRange = topDataY - bottomDataY;
  qreal xTickSpacing = calculateNiceTickSpacing(xRange, 12);  // 增加刻度密度
  qreal yTickSpacing = calculateNiceTickSpacing(yRange, 8);

  // 绘制主要坐标轴
  // X轴 (y=0 基准线)
  qreal zeroY = height() - (0.0 + m_offsetY) * m_scaleY;
  if (zeroY >= margin && zeroY <= height() - margin) {
    QSGGeometryNode *xAxisNode = new QSGGeometryNode;
    QSGGeometry *xAxisGeom =
        new QSGGeometry(QSGGeometry::defaultAttributes_Point2D(), 2);
    xAxisGeom->setDrawingMode(GL_LINES);
    xAxisGeom->setLineWidth(2.0f);

    auto *xAxisVertices = xAxisGeom->vertexDataAsPoint2D();
    xAxisVertices[0].x = margin;
    xAxisVertices[0].y = zeroY;
    xAxisVertices[1].x = width() - margin;
    xAxisVertices[1].y = zeroY;

    QSGFlatColorMaterial *xAxisMaterial = new QSGFlatColorMaterial;
    xAxisMaterial->setColor(axisColor);
    xAxisNode->setGeometry(xAxisGeom);
    xAxisNode->setMaterial(xAxisMaterial);
    xAxisNode->setFlag(QSGNode::OwnsGeometry);
    xAxisNode->setFlag(QSGNode::OwnsMaterial);
    parent->appendChildNode(xAxisNode);
  }

  // Y轴 (x=0)
  qreal zeroX = (0.0 + m_offsetX) * m_scaleX * m_scaleXOnly;
  if (zeroX >= margin && zeroX <= width() - margin) {
    QSGGeometryNode *yAxisNode = new QSGGeometryNode;
    QSGGeometry *yAxisGeom =
        new QSGGeometry(QSGGeometry::defaultAttributes_Point2D(), 2);
    yAxisGeom->setDrawingMode(GL_LINES);
    yAxisGeom->setLineWidth(2.0f);

    auto *yAxisVertices = yAxisGeom->vertexDataAsPoint2D();
    yAxisVertices[0].x = zeroX;
    yAxisVertices[0].y = margin;
    yAxisVertices[1].x = zeroX;
    yAxisVertices[1].y = height() - margin;

    QSGFlatColorMaterial *yAxisMaterial = new QSGFlatColorMaterial;
    yAxisMaterial->setColor(axisColor);
    yAxisNode->setGeometry(yAxisGeom);
    yAxisNode->setMaterial(yAxisMaterial);
    yAxisNode->setFlag(QSGNode::OwnsGeometry);
    yAxisNode->setFlag(QSGNode::OwnsMaterial);
    parent->appendChildNode(yAxisNode);
  }

  // 绘制X轴刻度和网格线
  qreal xStart = qFloor(leftDataX / xTickSpacing) * xTickSpacing;
  for (qreal x = xStart; x <= rightDataX + xTickSpacing; x += xTickSpacing) {
    qreal screenX = (x + m_offsetX) * m_scaleX * m_scaleXOnly;
    if (screenX < margin || screenX > width() - margin) continue;

    // 垂直网格线
    QSGGeometryNode *vLineNode = new QSGGeometryNode;
    QSGGeometry *vLineGeom =
        new QSGGeometry(QSGGeometry::defaultAttributes_Point2D(), 2);
    vLineGeom->setDrawingMode(GL_LINES);
    vLineGeom->setLineWidth(1.0f);

    auto *vertices = vLineGeom->vertexDataAsPoint2D();
    vertices[0].x = screenX;
    vertices[0].y = margin;
    vertices[1].x = screenX;
    vertices[1].y = height() - margin;

    QSGFlatColorMaterial *material = new QSGFlatColorMaterial;
    material->setColor(gridColor);
    vLineNode->setGeometry(vLineGeom);
    vLineNode->setMaterial(material);
    vLineNode->setFlag(QSGNode::OwnsGeometry);
    vLineNode->setFlag(QSGNode::OwnsMaterial);
    parent->appendChildNode(vLineNode);
  }

  // 绘制Y轴刻度和网格线
  qreal yStart = qFloor(bottomDataY / yTickSpacing) * yTickSpacing;
  for (qreal y = yStart; y <= topDataY + yTickSpacing; y += yTickSpacing) {
    qreal screenY = height() - (y + m_offsetY) * m_scaleY;
    if (screenY < margin || screenY > height() - margin) continue;

    // 水平网格线
    QSGGeometryNode *hLineNode = new QSGGeometryNode;
    QSGGeometry *hLineGeom =
        new QSGGeometry(QSGGeometry::defaultAttributes_Point2D(), 2);
    hLineGeom->setDrawingMode(GL_LINES);
    hLineGeom->setLineWidth(1.0f);

    auto *vertices = hLineGeom->vertexDataAsPoint2D();
    vertices[0].x = margin;
    vertices[0].y = screenY;
    vertices[1].x = width() - margin;
    vertices[1].y = screenY;

    QSGFlatColorMaterial *material = new QSGFlatColorMaterial;
    material->setColor(gridColor);
    hLineNode->setGeometry(hLineGeom);
    hLineNode->setMaterial(material);
    hLineNode->setFlag(QSGNode::OwnsGeometry);
    hLineNode->setFlag(QSGNode::OwnsMaterial);
    parent->appendChildNode(hLineNode);
  }
}

QPointF GLPlotItem::findNearestPointOnCurve(const QPointF &mousePos,
                                            qreal maxDist, bool &found) {
  found = false;
  if (m_points.isEmpty()) return QPointF(qQNaN(), qQNaN());  // 添加缺失的return

  // 屏幕坐标转换到数据坐标
  qreal dataX = mousePos.x() / (m_scaleX * m_scaleXOnly) - m_offsetX;

  // 使用二分查找寻找附近的点
  int n = m_points.size();
  int left = 0, right = n - 1;
  while (left < right) {
    int mid = (left + right) / 2;
    if (m_points[mid].x() < dataX)
      left = mid + 1;
    else
      right = mid;
  }

  // 找到插入位置后，检查前后范围内的一些点
  const int checkRange = 50;
  int start = qMax(0, left - checkRange);
  int end = qMin(n - 1, left + checkRange);

  qreal minDist = maxDist * maxDist;
  QPointF nearest(qQNaN(), qQNaN());
  int bestIdx = -1;

  // 检查点与鼠标位置的距离
  for (int i = start; i <= end; i++) {
    // 将数据点转换为屏幕坐标
    qreal screenX = (m_points[i].x() + m_offsetX) * m_scaleX * m_scaleXOnly;
    qreal screenY = height() - (m_points[i].y() + m_offsetY) * m_scaleY;

    qreal dx = screenX - mousePos.x();
    qreal dy = screenY - mousePos.y();
    qreal dist2 = dx * dx + dy * dy;

    if (dist2 < minDist) {
      minDist = dist2;
      nearest = m_points[i];
      bestIdx = i;
    }
  }

  // 检查是否找到合适的点
  if (bestIdx >= 0) {
    found = true;
  }

  return nearest;
}

// 计算最优采样数量
int GLPlotItem::calculateOptimalSampleCount() const {
  // 基于屏幕宽度和像素密度计算
  int screenWidth = static_cast<int>(width());
  int pixelDensity = 2;  // 每像素2个点已经足够平滑
  int optimalCount = screenWidth * pixelDensity;

  // 限制最大采样数量以控制内存
  return qMin(optimalCount, 10000);
}

// 获取可见区域的点
QVector<QPointF> GLPlotItem::getVisiblePoints() const {
  if (m_points.isEmpty()) return QVector<QPointF>();

  // 计算可见区域的数据范围
  qreal leftDataX = -m_offsetX;
  qreal rightDataX = width() / (m_scaleX * m_scaleXOnly) - m_offsetX;

  // 找到可见范围内的点
  QVector<QPointF> visiblePoints;
  visiblePoints.reserve(m_points.size() / 4);  // 预分配空间

  for (const QPointF &point : m_points) {
    if (point.x() >= leftDataX && point.x() <= rightDataX) {
      visiblePoints.append(point);
    }
  }

  return visiblePoints;
}

// 更新采样点
void GLPlotItem::updateSampledPoints() {
  if (!m_needsResample && qAbs(m_scaleX - m_lastViewportScale) < 0.1) {
    return;  // 视口变化不大，无需重新采样
  }

  QVector<QPointF> visiblePoints = getVisiblePoints();
  int targetCount = calculateOptimalSampleCount();

  if (visiblePoints.size() <= targetCount) {
    m_sampledPoints = visiblePoints;
  } else {
    // 执行智能采样
    m_sampledPoints.clear();
    m_sampledPoints.reserve(targetCount);

    // 使用均匀采样
    qreal step = static_cast<qreal>(visiblePoints.size()) / targetCount;
    for (int i = 0; i < targetCount; ++i) {
      int index = static_cast<int>(i * step);
      if (index < visiblePoints.size()) {
        m_sampledPoints.append(visiblePoints[index]);
      }
    }
  }

  m_needsResample = false;
  m_lastViewportScale = m_scaleX;
}

// 计算合适的刻度间隔
qreal GLPlotItem::calculateNiceTickSpacing(qreal range, int targetTicks) const {
  if (range <= 0) return 1.0;

  qreal roughSpacing = range / targetTicks;
  qreal magnitude = qPow(10, qFloor(qLn(roughSpacing) / qLn(10)));
  qreal normalizedSpacing = roughSpacing / magnitude;

  qreal niceSpacing;
  if (normalizedSpacing <= 1.0) {
    niceSpacing = 1.0;
  } else if (normalizedSpacing <= 2.0) {
    niceSpacing = 2.0;
  } else if (normalizedSpacing <= 5.0) {
    niceSpacing = 5.0;
  } else {
    niceSpacing = 10.0;
  }

  return niceSpacing * magnitude;
}

QString GLPlotItem::formatAxisValue(qreal value) const {
  // 根据数值大小选择合适的格式
  if (qAbs(value) < 0.01) {
    return QString::number(value, 'e', 2);
  } else if (qAbs(value) < 1000) {
    return QString::number(value, 'f', 2);
  } else {
    return QString::number(value, 'e', 2);
  }
}

void GLPlotItem::updateAxisTicks() {
  const qreal margin = 40;

  // 计算可见数据范围
  qreal leftDataX = -m_offsetX;
  qreal rightDataX = width() / (m_scaleX * m_scaleXOnly) - m_offsetX;
  qreal bottomDataY = -(height() - margin) / m_scaleY - m_offsetY;
  qreal topDataY = -margin / m_scaleY - m_offsetY;

  // 更新X轴刻度 - 确保标签在基准线位置
  m_xAxisTicks.clear();
  qreal xRange = rightDataX - leftDataX;
  qreal xTickSpacing = calculateNiceTickSpacing(xRange, 12);
  qreal xStart = qFloor(leftDataX / xTickSpacing) * xTickSpacing;

  // X轴基准线的屏幕Y坐标
  qreal baselineY = height() - (0.0 + m_offsetY) * m_scaleY;
  baselineY = qBound(margin, baselineY, height() - margin);

  for (qreal x = xStart; x <= rightDataX + xTickSpacing; x += xTickSpacing) {
    qreal screenX = (x + m_offsetX) * m_scaleX * m_scaleXOnly;
    if (screenX >= margin && screenX <= width() - margin) {
      QVariantMap tick;
      tick["position"] = screenX;
      tick["yPosition"] = baselineY + 15;  // 在基准线下方15像素显示标签
      tick["label"] = formatAxisValue(x);
      m_xAxisTicks.append(tick);
    }
  }

  // 更新Y轴刻度 - 确保标签在Y轴位置
  m_yAxisTicks.clear();
  qreal yRange = topDataY - bottomDataY;
  qreal yTickSpacing = calculateNiceTickSpacing(yRange, 8);
  qreal yStart = qFloor(bottomDataY / yTickSpacing) * yTickSpacing;

  // Y轴的屏幕X坐标
  qreal yAxisX = (0.0 + m_offsetX) * m_scaleX * m_scaleXOnly;
  yAxisX = qBound(margin, yAxisX, width() - margin);

  for (qreal y = yStart; y <= topDataY + yTickSpacing; y += yTickSpacing) {
    qreal screenY = height() - (y + m_offsetY) * m_scaleY;
    if (screenY >= margin && screenY <= height() - margin) {
      QVariantMap tick;
      tick["position"] = screenY;
      tick["xPosition"] = yAxisX - 35;  // 在Y轴左侧35像素显示标签
      tick["label"] = formatAxisValue(y);
      m_yAxisTicks.append(tick);
    }
  }

  emit axisTicksChanged();
}
