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

// QSGNode *GLPlotItem::updatePaintNode(QSGNode *oldNode,
//                                      QQuickItem::UpdatePaintNodeData *data) {
//   Q_UNUSED(data);

//   QSGGeometryNode *node = static_cast<QSGGeometryNode *>(oldNode);
//   if (!node) {
//     node = new QSGGeometryNode;
//     auto *geometry = new
//     QSGGeometry(QSGGeometry::defaultAttributes_Point2D(),
//                                      m_points.size());
//     geometry->setLineWidth(2.0f);
//     geometry->setDrawingMode(GL_LINE_STRIP);
//     node->setGeometry(geometry);
//     node->setFlag(QSGNode::OwnsGeometry);

//     auto *material = new QSGFlatColorMaterial;
//     material->setColor(Qt::blue);
//     node->setMaterial(material);
//     node->setFlag(QSGNode::OwnsMaterial);
//   }

//   auto *geometry = node->geometry();
//   geometry->allocate(m_points.size());
//   auto *vertices = geometry->vertexDataAsPoint2D();

//   // 坐标变换（缩放 + 平移）
//   for (int i = 0; i < m_points.size(); ++i) {
//     qreal x = (m_points[i].x() + m_offsetX) * m_scaleX;
//     qreal y = height() - (m_points[i].y() + m_offsetY) * m_scaleY;
//     vertices[i].x = x;
//     vertices[i].y = y;
//   }

//   node->markDirty(QSGNode::DirtyGeometry);
//   return node;
// }

QSGNode *GLPlotItem::updatePaintNode(QSGNode *oldNode,
                                     QQuickItem::UpdatePaintNodeData *data) {
  Q_UNUSED(data);

  QSGNode *root = oldNode;
  QSGGeometryNode *lineNode = nullptr;        // 主曲线
  QSGGeometryNode *crossNode = nullptr;       // 十字交叉线
  QSGGeometryNode *baselineNode = nullptr;    // 基础曲线
  QSGNode *gridNode = nullptr;                // 新增：网格节点
  QSGGeometryNode *hoverPointNode = nullptr;  // 新增：悬停点标记

  if (!root) {
    root = new QSGNode;
    // 网格节点（作为容器）
    gridNode = new QSGNode;
    root->appendChildNode(gridNode);

    // baseline 节点 (y=0), 2 顶点
    baselineNode = new QSGGeometryNode;
    auto *baseGeom =
        new QSGGeometry(QSGGeometry::defaultAttributes_Point2D(), 2);
    baseGeom->setDrawingMode(GL_LINES);
    baselineNode->setGeometry(baseGeom);
    baselineNode->setFlag(QSGNode::OwnsGeometry);
    auto *baseMat = new QSGFlatColorMaterial;
    baseMat->setColor(QColor(200, 200, 200));  // 浅灰线
    baselineNode->setMaterial(baseMat);
    baselineNode->setFlag(QSGNode::OwnsMaterial);
    root->appendChildNode(baselineNode);

    // 主曲线节点
    lineNode = new QSGGeometryNode;
    auto *lineGeom = new QSGGeometry(QSGGeometry::defaultAttributes_Point2D(),
                                     m_points.size());
    lineGeom->setLineWidth(2.0f);
    lineGeom->setDrawingMode(GL_LINE_STRIP);
    lineNode->setGeometry(lineGeom);
    lineNode->setFlag(QSGNode::OwnsGeometry);
    auto *lineMat = new QSGFlatColorMaterial;
    lineMat->setColor(Qt::blue);
    lineNode->setMaterial(lineMat);
    lineNode->setFlag(QSGNode::OwnsMaterial);
    root->appendChildNode(lineNode);

    // 悬停点标记（小圆点或十字）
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
    root->appendChildNode(hoverPointNode);

    // // 十字（crosshair）节点：两条线 -> 4 顶点 (GL_LINES)
    // crossNode = new QSGGeometryNode;
    // auto *crossGeom =
    //     new QSGGeometry(QSGGeometry::defaultAttributes_Point2D(), 4);
    // crossGeom->setDrawingMode(GL_LINES);
    // // 初始不绘制：分配 0 顶点
    // crossGeom->allocate(0);
    // crossNode->setGeometry(crossGeom);
    // crossNode->setFlag(QSGNode::OwnsGeometry);
    // auto *crossMat = new QSGFlatColorMaterial;
    // crossMat->setColor(Qt::red);
    // crossNode->setMaterial(crossMat);
    // crossNode->setFlag(QSGNode::OwnsMaterial);
    // // crossNode->setEnabled(false);  // 初始隐藏
    // root->appendChildNode(crossNode);
    // 十字线（鼠标位置）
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
    root->appendChildNode(crossNode);

  } else {
    // // 从 root 的子节点恢复
    // lineNode = static_cast<QSGGeometryNode *>(root->firstChild());
    // // baseline 位于 second child（在创建时顺序为 line, baseline, cross）
    // QSGNode *second = lineNode ? lineNode->nextSibling() : nullptr;
    // if (second) baselineNode = static_cast<QSGGeometryNode *>(second);
    // if (lineNode) {
    //   QSGNode *next = lineNode->nextSibling();
    //   if (next) crossNode = static_cast<QSGGeometryNode *>(next);
    //   // next 指向 baseline 或 cross，cross 在 third
    //   if (next) {
    //     // next 为 baseline，baseline 的 next 为 cross
    //     QSGNode *third = next->nextSibling();
    //     if (third) crossNode = static_cast<QSGGeometryNode *>(third);
    //   }
    // }
    // // 如果结构被破坏，简单返回 oldNode（防御性）
    // if (!lineNode) return root;
    // 从已有节点获取子节点
    gridNode = root->childAtIndex(0);
    baselineNode = static_cast<QSGGeometryNode *>(root->childAtIndex(1));
    lineNode = static_cast<QSGGeometryNode *>(root->childAtIndex(2));
    hoverPointNode = static_cast<QSGGeometryNode *>(root->childAtIndex(3));
    crossNode = static_cast<QSGGeometryNode *>(root->childAtIndex(4));
  }

  // auto *lineGeom = lineNode->geometry();
  // // 下采样策略：依据像素宽度决定采样数量，目标约为 2 个采样/像素
  // int pixelW = qMax(1, int(width()));
  // int targetSamples = pixelW * 2;  // 每像素约2个点，保持曲线平滑
  // int n = m_points.size();
  // if (n == 0) {
  //   lineGeom->allocate(0);
  // } else {
  //   // 选择绘制最近的一段历史数据（显示尾部 recent）
  //   int maxWant = qMax(1, targetSamples);
  //   int start = qMax(0, n - maxWant);
  //   int range = n - start;
  //   int step = 1;
  //   if (range > targetSamples)
  //     step = (range + targetSamples - 1) / targetSamples;

  //   // 计算实际样本数
  //   int samples = 0;
  //   for (int idx = start; idx < n; idx += step) ++samples;

  //   lineGeom->allocate(samples);
  //   auto *vertices = lineGeom->vertexDataAsPoint2D();
  //   int vi = 0;
  //   for (int idx = start; idx < n; idx += step) {
  //     qreal x = (m_points[idx].x() + m_offsetX) * m_scaleX;
  //     qreal y = height() - (m_points[idx].y() + m_offsetY) * m_scaleY;
  //     vertices[vi].x = x;
  //     vertices[vi].y = y;
  //     ++vi;
  //   }
  // }
  // lineNode->markDirty(QSGNode::DirtyGeometry);

  // 清除并重建网格
  if (gridNode) {
    QSGNode *child;
    while ((child = gridNode->firstChild())) delete child;

    // 如果启用网格，绘制坐标刻度
    if (m_showGrid) {
      drawAxisTicks(gridNode);
    }
  }

  // // 改进：显示所有历史数据，而不仅是最新点
  // auto *lineGeom = lineNode->geometry();
  // int n = m_points.size();
  // if (n == 0) {
  //   lineGeom->allocate(0);
  // } else {
  //   // 根据当前缩放计算最佳的采样策略
  //   int pixelW = qMax(1, int(width()));
  //   int targetSamples = m_targetSamples;

  //   // 确定数据范围 - 改进：按当前视图范围采样（全部历史 or 最近）
  //   int start = 0, end = n;

  //   // m_showAllData=false 时只显示最新的部分数据
  //   if (!m_showAllData) {
  //     start = qMax(0, n - targetSamples);
  //   }

  //   int range = end - start;
  //   int step = 1;

  //   // 如果点太多，按比例下采样
  //   if (range > targetSamples) {
  //     step = (range + targetSamples - 1) / targetSamples;
  //   }

  //   // 计算实际需要采样的点数
  //   int samples = 0;
  //   for (int idx = start; idx < end; idx += step) samples++;

  //   // 分配顶点缓冲，这里使用 VBO 优化大量点绘制
  //   lineGeom->allocate(samples);
  //   auto *vertices = lineGeom->vertexDataAsPoint2D();

  //   // 填充顶点数据
  //   int vi = 0;
  //   for (int idx = start; idx < end; idx += step) {
  //     qreal x = (m_points[idx].x() + m_offsetX) * m_scaleX;
  //     qreal y = height() - (m_points[idx].y() + m_offsetY) * m_scaleY;
  //     vertices[vi].x = x;
  //     vertices[vi].y = y;
  //     ++vi;
  //   }
  // }
  // lineNode->markDirty(QSGNode::DirtyGeometry);

  // // 更新 baseline（y=0）
  // if (baselineNode) {
  //   qreal y0 = height() - (0.0 + m_offsetY) * m_scaleY;
  //   auto *bg = baselineNode->geometry();
  //   bg->allocate(2);
  //   auto *bv = bg->vertexDataAsPoint2D();
  //   bv[0].x = 0;
  //   bv[0].y = y0;
  //   bv[1].x = width();
  //   bv[1].y = y0;
  //   baselineNode->markDirty(QSGNode::DirtyGeometry);
  // }

  // 更新基准线 y=0
  if (baselineNode) {
    qreal y0 = height() - (0.0 + m_offsetY) * m_scaleY;
    auto *bg = baselineNode->geometry();
    bg->allocate(2);
    auto *bv = bg->vertexDataAsPoint2D();
    bv[0].x = 0;
    bv[0].y = y0;
    bv[1].x = width();
    bv[1].y = y0;
    baselineNode->markDirty(QSGNode::DirtyGeometry);
  }

  // 更新 crosshair：如果鼠标在 item 内（mouseDataPos 有效），绘制十字
  // if (crossNode) {
  //   bool showCross =
  //       !qIsNaN(mouse_data_pos_.x()) && !qIsNaN(mouse_data_pos_.y());
  //   crossNode->setEnabled(showCross);
  //   if (showCross) {
  //     // cross 位置采用鼠标屏幕坐标（更直观跟随鼠标）
  //     // 将数据坐标映射回屏幕坐标（反变换）
  //     qreal sx = (mouse_data_pos_.x() + m_offsetX) * m_scaleX;
  //     qreal sy = height() - (mouse_data_pos_.y() + m_offsetY) * m_scaleY;

  //     auto *crossGeom = crossNode->geometry();
  //     crossGeom->allocate(4);
  //     auto *cv = crossGeom->vertexDataAsPoint2D();
  //     // 垂直线
  //     cv[0].x = sx;
  //     cv[0].y = 0;
  //     cv[1].x = sx;
  //     cv[1].y = height();
  //     // 水平线
  //     cv[2].x = 0;
  //     cv[2].y = sy;
  //     cv[3].x = width();
  //     cv[3].y = sy;
  //     crossNode->markDirty(QSGNode::DirtyGeometry);
  //   }
  // }

  // if (crossNode) {
  //   bool showCross =
  //       !qIsNaN(mouse_data_pos_.x()) && !qIsNaN(mouse_data_pos_.y());
  //   if (showCross) {
  //     // cross 位置采用鼠标屏幕坐标（更直观跟随鼠标）
  //     qreal sx = (mouse_data_pos_.x() + m_offsetX) * m_scaleX;
  //     qreal sy = height() - (mouse_data_pos_.y() + m_offsetY) * m_scaleY;

  //     auto *crossGeom = crossNode->geometry();
  //     crossGeom->allocate(4);
  //     auto *cv = crossGeom->vertexDataAsPoint2D();
  //     // 垂直线
  //     cv[0].x = sx;
  //     cv[0].y = 0;
  //     cv[1].x = sx;
  //     cv[1].y = height();
  //     // 水平线
  //     cv[2].x = 0;
  //     cv[2].y = sy;
  //     cv[3].x = width();
  //     cv[3].y = sy;
  //     crossNode->markDirty(QSGNode::DirtyGeometry);
  //   } else {
  //     // 隐藏时把几何顶点数设为 0
  //     auto *crossGeom = crossNode->geometry();
  //     if (crossGeom) {
  //       crossGeom->allocate(0);
  //       crossNode->markDirty(QSGNode::DirtyGeometry);
  //     }
  //   }
  // }
  // if (crossNode) {
  //   bool showCross =
  //       !qIsNaN(m_mouseScreenPos.x()) && !qIsNaN(m_mouseScreenPos.y());
  //   if (showCross) {
  //     qreal sx = m_mouseScreenPos.x();
  //     qreal sy = m_mouseScreenPos.y();
  //     auto *cg = crossNode->geometry();
  //     cg->allocate(4);
  //     auto *cv = cg->vertexDataAsPoint2D();
  //     // 垂直线
  //     cv[0].x = sx;
  //     cv[0].y = 0;
  //     cv[1].x = sx;
  //     cv[1].y = height();
  //     // 水平线
  //     cv[2].x = 0;
  //     cv[2].y = sy;
  //     cv[3].x = width();
  //     cv[3].y = sy;
  //     crossNode->markDirty(QSGNode::DirtyGeometry);
  //   } else {
  //     auto *cg = crossNode->geometry();
  //     if (cg) {
  //       cg->allocate(0);
  //       crossNode->markDirty(QSGNode::DirtyGeometry);
  //     }
  //   }
  // }

  // // 更新 crosshair
  // if (crossNode) {
  //   bool showCross =
  //       !qIsNaN(m_mouseScreenPos.x()) && !qIsNaN(m_mouseScreenPos.y());
  //   if (showCross) {
  //     qreal sx = m_mouseScreenPos.x();
  //     qreal sy = m_mouseScreenPos.y();
  //     auto *cg = crossNode->geometry();
  //     cg->allocate(4);
  //     auto *cv = cg->vertexDataAsPoint2D();
  //     // 垂直线
  //     cv[0].x = sx;
  //     cv[0].y = 0;
  //     cv[1].x = sx;
  //     cv[1].y = height();
  //     // 水平线
  //     cv[2].x = 0;
  //     cv[2].y = sy;
  //     cv[3].x = width();
  //     cv[3].y = sy;
  //     crossNode->markDirty(QSGNode::DirtyGeometry);
  //   } else {
  //     auto *cg = crossNode->geometry();
  //     if (cg) {
  //       cg->allocate(0);
  //       crossNode->markDirty(QSGNode::DirtyGeometry);
  //     }
  //   }
  // }

  // // hovered 点标记（如果有）
  // if (hoverNode) {
  //   bool showHover = !qIsNaN(m_hoveredPoint.x()) &&
  //   !qIsNaN(m_hoveredPoint.y()); if (showHover) {
  //     // 将 hovered 数据点映射到屏幕坐标
  //     qreal sx = (m_hoveredPoint.x() + m_offsetX) * m_scaleX;
  //     qreal sy = height() - (m_hoveredPoint.y() + m_offsetY) * m_scaleY;
  //     const qreal r = 6.0;  // 标记半径
  //     auto *hg = hoverNode->geometry();
  //     hg->allocate(4);
  //     auto *hv = hg->vertexDataAsPoint2D();
  //     // 小十字
  //     hv[0].x = sx - r;
  //     hv[0].y = sy;
  //     hv[1].x = sx + r;
  //     hv[1].y = sy;
  //     hv[2].x = sx;
  //     hv[2].y = sy - r;
  //     hv[3].x = sx;
  //     hv[3].y = sy + r;
  //     hoverNode->markDirty(QSGNode::DirtyGeometry);
  //   } else {
  //     auto *hg = hoverNode->geometry();
  //     if (hg) {
  //       hg->allocate(0);
  //       hoverNode->markDirty(QSGNode::DirtyGeometry);
  //     }
  //   }
  // }
  // 更新主曲线（使用新的缩放因子m_scaleXOnly）
  auto *lineGeom = lineNode->geometry();
  int n = m_points.size();
  if (n == 0) {
    lineGeom->allocate(0);
  } else {
    // 根据当前缩放计算采样
    int pixelW = qMax(1, int(width()));
    int targetSamples = m_targetSamples;

    int start = 0, end = n;

    if (!m_showAllData) {
      start = qMax(0, n - targetSamples);
    }

    int range = end - start;
    int step = 1;

    if (range > targetSamples) {
      step = (range + targetSamples - 1) / targetSamples;
    }

    int samples = 0;
    for (int idx = start; idx < end; idx += step) samples++;

    lineGeom->allocate(samples);
    auto *vertices = lineGeom->vertexDataAsPoint2D();

    int vi = 0;
    for (int idx = start; idx < end; idx += step) {
      qreal x = (m_points[idx].x() + m_offsetX) * m_scaleX *
                m_scaleXOnly;  // 应用X轴单独缩放
      qreal y = height() - (m_points[idx].y() + m_offsetY) * m_scaleY;
      vertices[vi].x = x;
      vertices[vi].y = y;
      ++vi;
    }
  }
  lineNode->markDirty(QSGNode::DirtyGeometry);

  // 更新悬停点标记（小十字或圆点）
  if (hoverPointNode) {
    bool showHover = !qIsNaN(m_hoveredPoint.x()) && !qIsNaN(m_hoveredPoint.y());
    if (showHover) {
      qreal sx = (m_hoveredPoint.x() + m_offsetX) * m_scaleX * m_scaleXOnly;
      qreal sy = height() - (m_hoveredPoint.y() + m_offsetY) * m_scaleY;

      const qreal r = 6.0;  // 标记大小
      auto *hg = hoverPointNode->geometry();
      hg->allocate(8);  // 十字 + 小圆（近似）
      auto *hv = hg->vertexDataAsPoint2D();

      // 十字
      hv[0].x = sx - r;
      hv[0].y = sy;
      hv[1].x = sx + r;
      hv[1].y = sy;
      hv[2].x = sx;
      hv[2].y = sy - r;
      hv[3].x = sx;
      hv[3].y = sy + r;

      // 小圆（用4条短线近似，也可以添加更多线段做更平滑的圆）
      hv[4].x = sx - r / 2;
      hv[4].y = sy - r / 2;
      hv[5].x = sx + r / 2;
      hv[5].y = sy - r / 2;

      hv[6].x = sx + r / 2;
      hv[6].y = sy - r / 2;
      hv[7].x = sx + r / 2;
      hv[7].y = sy + r / 2;

      hoverPointNode->markDirty(QSGNode::DirtyGeometry);
    } else {
      auto *hg = hoverPointNode->geometry();
      hg->allocate(0);
      hoverPointNode->markDirty(QSGNode::DirtyGeometry);
    }
  }

  // 更新鼠标十字线
  if (crossNode) {
    bool showCross =
        !qIsNaN(m_mouseScreenPos.x()) && !qIsNaN(m_mouseScreenPos.y());
    if (showCross) {
      qreal sx = m_mouseScreenPos.x();
      qreal sy = m_mouseScreenPos.y();
      auto *cg = crossNode->geometry();
      cg->allocate(4);
      auto *cv = cg->vertexDataAsPoint2D();
      // 垂直线
      cv[0].x = sx;
      cv[0].y = 0;
      cv[1].x = sx;
      cv[1].y = height();
      // 水平线
      cv[2].x = 0;
      cv[2].y = sy;
      cv[3].x = width();
      cv[3].y = sy;
      crossNode->markDirty(QSGNode::DirtyGeometry);
    } else {
      auto *cg = crossNode->geometry();
      cg->allocate(0);
      crossNode->markDirty(QSGNode::DirtyGeometry);
    }
  }

  return root;
}

void GLPlotItem::mousePressEvent(QMouseEvent *event) {
  if (event->button() == Qt::LeftButton) {
    m_panning = true;
    m_lastMousePos = event->pos();
  }
}

void GLPlotItem::mouseMoveEvent(QMouseEvent *event) {
  // if (m_panning) {
  //   QPointF delta = event->pos() - m_lastMousePos;
  //   m_offsetX -= delta.x() / m_scaleX;
  //   m_offsetY += delta.y() / m_scaleY;
  //   m_lastMousePos = event->pos();
  //   update();
  // }
  if (m_panning) {
    QPointF delta = event->pos() - m_lastMousePos;
    // 修正：拖拽方向与鼠标移动一致（直觉式）
    m_offsetX += delta.x() / m_scaleX;
    m_offsetY += delta.y() / m_scaleY;
    m_lastMousePos = event->pos();
    update();
  }
}

void GLPlotItem::mouseReleaseEvent(QMouseEvent *event) {
  if (event->button() == Qt::LeftButton) {
    m_panning = false;
  }
}

void GLPlotItem::wheelEvent(QWheelEvent *event) {
  // 在鼠标位置为中心缩放，保持鼠标下的数据点位置不变
  const qreal delta = event->angleDelta().y();  // 正为向上滚轮
  if (qFuzzyIsNull(delta)) return;
  qreal factor = delta > 0 ? 1.1 : 0.9;

  // 限制缩放范围
  const qreal minScale = 0.1;
  const qreal maxScale = 100.0;

  QPointF pos = event->position();  // 屏幕坐标（item 内）
  // 计算鼠标下的数据坐标（缩放前）
  qreal dataX_before = pos.x() / m_scaleX - m_offsetX;
  qreal dataY_before = (height() - pos.y()) / m_scaleY - m_offsetY;

  // 检查Shift键是否按下 - 仅调整X轴缩放
  if (event->modifiers() & Qt::ShiftModifier) {
    m_scaleXOnly *= factor;
    m_scaleXOnly = qBound(minScale, m_scaleXOnly, maxScale);

    // 保持鼠标位置不变
    m_offsetX = pos.x() / (m_scaleX * m_scaleXOnly) - dataX_before;
  } else {
    // 同时缩放XY轴
    m_scaleX *= factor;
    m_scaleY *= factor;
    m_scaleX = qBound(minScale, m_scaleX, maxScale);
    m_scaleY = qBound(minScale, m_scaleY, maxScale);

    // 保持鼠标位置不变
    m_offsetX = pos.x() / (m_scaleX * m_scaleXOnly) - dataX_before;
    m_offsetY = (height() - pos.y()) / m_scaleY - dataY_before;
  }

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

// void GLPlotItem::hoverMoveEvent(QHoverEvent *event) {
//   QPointF mousePos = event->pos();
//   // 在屏幕空间找最近点（阈值以像素为单位）
//   const qreal thresh = 10.0;  // 像素阈值
//   qreal bestDist2 = std::numeric_limits<qreal>::infinity();
//   int bestIdx = -1;
//   for (int i = 0; i < m_points.size(); ++i) {
//     qreal sx = (m_points[i].x() + m_offsetX) * m_scaleX;
//     qreal sy = height() - (m_points[i].y() + m_offsetY) * m_scaleY;
//     qreal dx = sx - mousePos.x();
//     qreal dy = sy - mousePos.y();
//     qreal d2 = dx * dx + dy * dy;
//     if (d2 < bestDist2) {
//       bestDist2 = d2;
//       bestIdx = i;
//     }
//   }

//   if (bestIdx >= 0 && bestDist2 <= thresh * thresh) {
//     QPointF newHover = m_points[bestIdx];
//     // if (newHover != m_hoveredPoint) {
//     //   m_hoveredPoint = newHover;
//     //   emit hoveredPointChanged();
//     // }
//     if (qIsNaN(m_hoveredPoint.x()) || newHover != m_hoveredPoint) {
//       m_hoveredPoint = newHover;
//       emit hoveredPointChanged();
//     }
//   } else {
//     // if (!qFuzzyIsNull(m_hoveredPoint.x()) ||
//     //     !qFuzzyIsNull(m_hoveredPoint.y())) {
//     //   m_hoveredPoint = QPointF();
//     //   emit hoveredPointChanged();
//     // }
//     if (!qIsNaN(m_hoveredPoint.x()) || !qIsNaN(m_hoveredPoint.y())) {
//       m_hoveredPoint = QPointF(qQNaN(), qQNaN());
//       emit hoveredPointChanged();
//     }
//   }
// }

// void GLPlotItem::hoverMoveEvent(QHoverEvent *event) {
//   QPointF mousePos = event->pos();
//   // 记录屏幕位置用于 crosshair 绘制（直接用屏幕坐标）
//   m_mouseScreenPos = mousePos;

//   // 实时计算鼠标对应的数据坐标（无阈值限制）
//   qreal dataX = mousePos.x() / m_scaleX - m_offsetX;
//   qreal dataY = (height() - mousePos.y()) / m_scaleY - m_offsetY;
//   QPointF newMouseDataPos(dataX, dataY);
//   if (qIsNaN(mouse_data_pos_.x()) || newMouseDataPos != mouse_data_pos_) {
//     mouse_data_pos_ = newMouseDataPos;
//     emit mousePositionChanged();
//     update();  // 需要重绘 crosshair
//   }

//   // 同时按原来的逻辑寻找最近点（用于 hasHoveredPoint / hoveredPoint）
//   const qreal thresh = 10.0;  // 像素阈值
//   qreal bestDist2 = std::numeric_limits<qreal>::infinity();
//   int bestIdx = -1;
//   for (int i = 0; i < m_points.size(); ++i) {
//     qreal sx = (m_points[i].x() + m_offsetX) * m_scaleX;
//     qreal sy = height() - (m_points[i].y() + m_offsetY) * m_scaleY;
//     qreal dx = sx - mousePos.x();
//     qreal dy = sy - mousePos.y();
//     qreal d2 = dx * dx + dy * dy;
//     if (d2 < bestDist2) {
//       bestDist2 = d2;
//       bestIdx = i;
//     }
//   }

//   if (bestIdx >= 0 && bestDist2 <= thresh * thresh) {
//     QPointF newHover = m_points[bestIdx];
//     if (qIsNaN(m_hoveredPoint.x()) || newHover != m_hoveredPoint) {
//       m_hoveredPoint = newHover;
//       emit hoveredPointChanged();
//     }
//   } else {
//     if (!qIsNaN(m_hoveredPoint.x()) || !qIsNaN(m_hoveredPoint.y())) {
//       m_hoveredPoint = QPointF(qQNaN(), qQNaN());
//       emit hoveredPointChanged();
//     }
//   }
// }

// void GLPlotItem::hoverMoveEvent(QHoverEvent *event) {
//   QPointF mousePos = event->pos();
//   m_mouseScreenPos = mousePos;

//   // 实时鼠标对应数据坐标
//   qreal dataX = mousePos.x() / m_scaleX - m_offsetX;
//   qreal dataY = (height() - mousePos.y()) / m_scaleY - m_offsetY;
//   QPointF newMouseDataPos(dataX, dataY);
//   if (qIsNaN(mouse_data_pos_.x()) || newMouseDataPos != mouse_data_pos_) {
//     mouse_data_pos_ = newMouseDataPos;
//     emit mousePositionChanged();
//     update();
//   }

//   // 二分查找最近点（x 单调）
//   const qreal thresh = 10.0;  // 像素阈值
//   int n = m_points.size();
//   int bestIdx = -1;
//   if (n > 0) {
//     // 找第一个 >= dataX
//     int l = 0, r = n - 1;
//     while (l < r) {
//       int mid = (l + r) / 2;
//       if (m_points[mid].x() < dataX)
//         l = mid + 1;
//       else
//         r = mid;
//     }
//     bestIdx = l;
//     if (l > 0) {
//       if (qAbs(m_points[l - 1].x() - dataX) < qAbs(m_points[l].x() - dataX))
//         bestIdx = l - 1;
//     }
//     // 计算屏幕距离判定阈值
//     qreal sx = (m_points[bestIdx].x() + m_offsetX) * m_scaleX;
//     qreal sy = height() - (m_points[bestIdx].y() + m_offsetY) * m_scaleY;
//     qreal dx = sx - mousePos.x();
//     qreal dy = sy - mousePos.y();
//     qreal d2 = dx * dx + dy * dy;
//     if (!(d2 <= thresh * thresh)) bestIdx = -1;
//   }

//   if (bestIdx >= 0) {
//     QPointF newHover = m_points[bestIdx];
//     if (qIsNaN(m_hoveredPoint.x()) || newHover != m_hoveredPoint) {
//       m_hoveredPoint = newHover;
//       emit hoveredPointChanged();
//       update();
//     }
//   } else {
//     if (!qIsNaN(m_hoveredPoint.x()) || !qIsNaN(m_hoveredPoint.y())) {
//       m_hoveredPoint = QPointF(qQNaN(), qQNaN());
//       emit hoveredPointChanged();
//       update();
//     }
//   }
// }

void GLPlotItem::hoverMoveEvent(QHoverEvent *event) {
  QPointF mousePos = event->pos();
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

// void GLPlotItem::drawAxisTicks(QSGNode *parent) {
//   if (!parent) return;

//   const int numXTicks = 10;  // X轴刻度数量
//   const int numYTicks = 5;   // Y轴刻度数量

//   // 计算范围
//   qreal minX = m_offsetX;
//   qreal maxX = minX + width() / (m_scaleX * m_scaleXOnly);
//   qreal minY = m_offsetY;
//   qreal maxY = minY + height() / m_scaleY;

//   // X轴刻度范围计算
//   qreal xRange = maxX - minX;
//   qreal xStep = xRange / numXTicks;
//   // 美化步长，使用更友好的数字（1, 2, 5, 10等）
//   qreal powerX = qPow(10, qFloor(qLn(xStep) / qLn(10)));
//   xStep = qRound(xStep / powerX) * powerX;
//   if (xStep <= 0) xStep = 1.0;

//   // Y轴刻度同理
//   qreal yRange = maxY - minY;
//   qreal yStep = yRange / numYTicks;
//   qreal powerY = qPow(10, qFloor(qLn(yStep) / qLn(10)));
//   yStep = qRound(yStep / powerY) * powerY;
//   if (yStep <= 0) yStep = 1.0;

//   // 开始X位置：向下取整到最接近的步长倍数
//   qreal xStart = qFloor(minX / xStep) * xStep;
//   qreal yStart = qFloor(minY / yStep) * yStep;

//   // 创建刻度线节点
//   QSGGeometryNode *ticksNode = new QSGGeometryNode;
//   // 估算需要的线条数量
//   int xTickCount = qCeil((maxX - xStart) / xStep) + 1;
//   int yTickCount = qCeil((maxY - yStart) / yStep) + 1;
//   int totalLines = xTickCount + yTickCount;

//   auto *ticksGeom =
//       new QSGGeometry(QSGGeometry::defaultAttributes_Point2D(), totalLines *
//       2);
//   ticksGeom->setDrawingMode(GL_LINES);
//   ticksNode->setGeometry(ticksGeom);
//   ticksNode->setFlag(QSGNode::OwnsGeometry);

//   auto *ticksMat = new QSGFlatColorMaterial;
//   ticksMat->setColor(QColor(120, 120, 120, 180));  // 半透明灰色
//   ticksNode->setMaterial(ticksMat);
//   ticksNode->setFlag(QSGNode::OwnsMaterial);

//   // 绘制刻度线
//   auto *vertices = ticksGeom->vertexDataAsPoint2D();
//   int vIdx = 0;

//   // X轴刻度（垂直线）
//   for (int i = 0; i < xTickCount && vIdx < totalLines * 2; i++) {
//     qreal x = xStart + i * xStep;
//     qreal screenX = (x + m_offsetX) * m_scaleX * m_scaleXOnly;

//     if (screenX >= 0 && screenX <= width()) {
//       vertices[vIdx].x = screenX;
//       vertices[vIdx].y = 0;
//       vIdx++;

//       vertices[vIdx].x = screenX;
//       vertices[vIdx].y = height();
//       vIdx++;
//     }
//   }

//   // Y轴刻度（水平线）
//   for (int i = 0; i < yTickCount && vIdx < totalLines * 2; i++) {
//     qreal y = yStart + i * yStep;
//     qreal screenY = height() - (y + m_offsetY) * m_scaleY;

//     if (screenY >= 0 && screenY <= height()) {
//       vertices[vIdx].x = 0;
//       vertices[vIdx].y = screenY;
//       vIdx++;

//       vertices[vIdx].x = width();
//       vertices[vIdx].y = screenY;
//       vIdx++;
//     }
//   }

//   // 如果实际使用的顶点数少于分配的数量，重新调整大小
//   if (vIdx < totalLines * 2) {
//     ticksGeom->allocate(vIdx);
//   }

//   parent->appendChildNode(ticksNode);
// }
void GLPlotItem::drawAxisTicks(QSGNode *parent) {
  if (!parent) return;

  const int numXTicks = 10;  // X轴刻度数量
  const int numYTicks = 5;   // Y轴刻度数量

  // 计算范围（添加安全检查，避免除零）
  qreal minX = m_offsetX;
  qreal maxX =
      minX + width() / qMax(1e-10, m_scaleX * m_scaleXOnly);  // 避免除零
  qreal minY = m_offsetY;
  qreal maxY = minY + height() / qMax(1e-10, m_scaleY);  // 避免除零

  // X轴刻度范围计算（添加安全检查）
  qreal xRange = maxX - minX;
  if (xRange <= 0) xRange = 1.0;  // 确保正值
  qreal xStep = xRange / numXTicks;
  // 美化步长，使用更友好的数字（1, 2, 5, 10等），添加安全检查
  if (xStep > 0) {
    qreal powerX = qPow(10, qFloor(qLn(xStep) / qLn(10)));
    xStep = qRound(xStep / powerX) * powerX;
  }
  xStep = qMax(1e-10, xStep);  // 最小步长，避免0

  // Y轴刻度同理
  qreal yRange = maxY - minY;
  if (yRange <= 0) yRange = 1.0;  // 确保正值
  qreal yStep = yRange / numYTicks;
  if (yStep > 0) {
    qreal powerY = qPow(10, qFloor(qLn(yStep) / qLn(10)));
    yStep = qRound(yStep / powerY) * powerY;
  }
  yStep = qMax(1e-10, yStep);  // 最小步长，避免0

  // 开始位置：向下取整到最接近的步长倍数
  qreal xStart = qFloor(minX / xStep) * xStep;
  qreal yStart = qFloor(minY / yStep) * yStep;

  // 计算刻度数量（确保至少1个，避免消失）
  int xTickCount = qMax(1, qCeil((maxX - xStart) / xStep) + 1);
  int yTickCount = qMax(1, qCeil((maxY - yStart) / yStep) + 1);
  int totalLines = xTickCount + yTickCount;

  // 创建刻度线节点
  QSGGeometryNode *ticksNode = new QSGGeometryNode;
  auto *ticksGeom =
      new QSGGeometry(QSGGeometry::defaultAttributes_Point2D(), totalLines * 2);
  ticksGeom->setDrawingMode(GL_LINES);
  ticksNode->setGeometry(ticksGeom);
  ticksNode->setFlag(QSGNode::OwnsGeometry);

  auto *ticksMat = new QSGFlatColorMaterial;
  ticksMat->setColor(QColor(120, 120, 120, 180));  // 半透明灰色
  ticksNode->setMaterial(ticksMat);
  ticksNode->setFlag(QSGNode::OwnsMaterial);

  // 绘制刻度线
  auto *vertices = ticksGeom->vertexDataAsPoint2D();
  int vIdx = 0;

  // X轴刻度（垂直线）
  for (int i = 0; i < xTickCount && vIdx < totalLines * 2; i++) {
    qreal x = xStart + i * xStep;
    qreal screenX = (x + m_offsetX) * m_scaleX * m_scaleXOnly;

    // 只绘制可见范围内的线
    if (screenX >= -10 && screenX <= width() + 10) {  // 稍微扩展范围
      vertices[vIdx].x = screenX;
      vertices[vIdx].y = 0;
      vIdx++;
      vertices[vIdx].x = screenX;
      vertices[vIdx].y = height();
      vIdx++;
    }
  }

  // Y轴刻度（水平线）
  for (int i = 0; i < yTickCount && vIdx < totalLines * 2; i++) {
    qreal y = yStart + i * yStep;
    qreal screenY = height() - (y + m_offsetY) * m_scaleY;

    // 只绘制可见范围内的线
    if (screenY >= -10 && screenY <= height() + 10) {  // 稍微扩展范围
      vertices[vIdx].x = 0;
      vertices[vIdx].y = screenY;
      vIdx++;
      vertices[vIdx].x = width();
      vertices[vIdx].y = screenY;
      vIdx++;
    }
  }

  // 调整实际顶点数（避免浪费内存）
  if (vIdx < totalLines * 2 && vIdx > 0) {
    ticksGeom->allocate(vIdx);
  } else if (vIdx == 0) {
    // 如果没有有效顶点，至少绘制一条中心线（避免完全消失）
    ticksGeom->allocate(4);
    vertices[0].x = width() / 2;
    vertices[0].y = 0;
    vertices[1].x = width() / 2;
    vertices[1].y = height();
    vertices[2].x = 0;
    vertices[2].y = height() / 2;
    vertices[3].x = width();
    vertices[3].y = height() / 2;
  }

  parent->appendChildNode(ticksNode);
}

QPointF GLPlotItem::findNearestPointOnCurve(const QPointF &mousePos,
                                            qreal maxDist, bool &found) {
  found = false;
  if (m_points.isEmpty()) return QPointF(qQNaN(), qQNaN());

  // 屏幕坐标转换到数据坐标
  qreal dataX = mousePos.x() / (m_scaleX * m_scaleXOnly) - m_offsetX;

  // 使用二分查找寻找附近的点
  int n = m_points.size();
  int left = 0, right = n - 1;
  while (left < right) {
    int mid = left + (right - left) / 2;
    if (m_points[mid].x() < dataX)
      left = mid + 1;
    else
      right = mid;
  }

  // 找到插入位置后，检查前后范围内的一些点
  const int checkRange = 50;  // 检查范围
  int start = qMax(0, left - checkRange);
  int end = qMin(n - 1, left + checkRange);

  qreal minDist = maxDist * maxDist;  // 平方距离阈值
  QPointF nearest(qQNaN(), qQNaN());
  int bestIdx = -1;

  // 检查点与线段的距离
  for (int i = start; i < end; i++) {
    // 先检查直接点距离
    qreal sx = (m_points[i].x() + m_offsetX) * m_scaleX * m_scaleXOnly;
    qreal sy = height() - (m_points[i].y() + m_offsetY) * m_scaleY;
    qreal dx = sx - mousePos.x();
    qreal dy = sy - mousePos.y();
    qreal dist2 = dx * dx + dy * dy;

    if (dist2 < minDist) {
      minDist = dist2;
      bestIdx = i;
      nearest = m_points[i];
    }

    // 如果有下一个点，计算线段距离
    if (i < end - 1) {
      qreal sx2 = (m_points[i + 1].x() + m_offsetX) * m_scaleX * m_scaleXOnly;
      qreal sy2 = height() - (m_points[i + 1].y() + m_offsetY) * m_scaleY;

      // 计算点到线段距离（向量投影方法）
      QPointF p1(sx, sy);
      QPointF p2(sx2, sy2);
      QPointF mp(mousePos);

      QPointF segment = p2 - p1;
      qreal segmentLen2 = segment.x() * segment.x() + segment.y() * segment.y();

      if (segmentLen2 > 0) {
        qreal t = QPointF::dotProduct(mp - p1, segment) / segmentLen2;
        if (t >= 0 && t <= 1) {
          // 鼠标在线段投影上
          QPointF projection = p1 + t * segment;
          qreal projDist2 =
              (projection.x() - mp.x()) * (projection.x() - mp.x()) +
              (projection.y() - mp.y()) * (projection.y() - mp.y());

          if (projDist2 < minDist) {
            minDist = projDist2;
            // 线性插值找出对应数据点
            qreal dataT = t;
            qreal interpX = m_points[i].x() +
                            dataT * (m_points[i + 1].x() - m_points[i].x());
            qreal interpY = m_points[i].y() +
                            dataT * (m_points[i + 1].y() - m_points[i].y());
            nearest = QPointF(interpX, interpY);
            bestIdx = i;
          }
        }
      }
    }
  }

  // 检查是否找到合适的点
  if (bestIdx >= 0) {
    found = true;
  }

  return nearest;
}
