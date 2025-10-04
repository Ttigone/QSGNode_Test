#include "datasource.h"

#include <QRandomGenerator>
#include <QtMath>

DataSource::DataSource(QObject *parent) : QObject(parent) {
  connect(&m_timer, &QTimer::timeout, this, &DataSource::generateData);
  m_timer.setInterval(33);  // 30 FPS
}

void DataSource::start() { m_timer.start(); }

void DataSource::stop() { m_timer.stop(); }

void DataSource::reset() {
  m_points.clear();
  m_time = 0;
  emit pointsChanged();
}

void DataSource::setMaxPoints(int value) {
  if (m_maxPoints != value && value > 0) {
    m_maxPoints = value;
    emit maxPointsChanged();
  }
}

void DataSource::setBatchSize(int value) {
  if (m_batchSize != value && value > 0) {
    m_batchSize = value;
    emit batchSizeChanged();
  }
}

void DataSource::setAmplitude(qreal value) {
  if (!qFuzzyCompare(m_amplitude, value) && value > 0) {
    m_amplitude = value;
    emit amplitudeChanged();
  }
}

// void DataSource::generateData() {
//   // 分块生成数据
//   const int batchSize = 200;
//   const qreal dt = 0.01;
//   if (m_points.capacity() < m_maxPoints) m_points.reserve(m_maxPoints);

//   // for (int i = 0; i < batchSize; ++i) {
//   //   qreal x = m_time;
//   //   // 连续浮点噪声，避免点整值重合
//   //   qreal jitter = QRandomGenerator::global()->generateDouble() * 40.0
//   //   - 20.0; qreal y = qSin(x) * 100 + jitter; m_points.append(QPointF(x,
//   y));
//   //   m_time += dt;
//   // }

//   for (int i = 0; i < batchSize; ++i) {
//     qreal x = m_time;  // 起始时间
//     // qreal y = qSin(x) * 100.0;
//     qreal y = qSin(x);
//     // 可选微扰（取消注释以恢复抖动）
//     // qreal jitter = QRandomGenerator::global()->generateDouble() * 2.0
//     - 1.0;
//     // y += jitter;
//     m_points.append(QPointF(x, y));
//     m_time += dt;
//   }

//   if (m_points.size() > m_maxPoints) {
//     int removeCount = m_points.size() - m_maxPoints;  // 移除所点数, 重新绘制
//     m_points.remove(0, removeCount);
//   }

//   emit pointsChanged();
// }

void DataSource::generateData() {
  // 分块生成数据
  const qreal dt = 0.01;
  if (m_points.capacity() < m_maxPoints) m_points.reserve(m_maxPoints);

  for (int i = 0; i < m_batchSize; ++i) {
    qreal x = m_time;

    // 混合正弦信号，让其更有变化
    qreal y = qSin(x) * m_amplitude + qSin(x * 0.3) * m_amplitude * 0.3 +
              qSin(x * 3.7) * m_amplitude * 0.1;

    // 添加随机噪声（使曲线不那么完美，更自然）
    qreal jitter =
        QRandomGenerator::global()->generateDouble() * m_amplitude * 0.05;
    y += jitter;

    m_points.append(QPointF(x, y));
    m_time += dt;
  }

  // 当超出最大点数时，移除旧的点
  if (m_points.size() > m_maxPoints) {
    int removeCount = m_points.size() - m_maxPoints;
    m_points.remove(0, removeCount);
  }

  emit pointsChanged();
}
