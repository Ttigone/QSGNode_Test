#include "datasource.h"

#include <QRandomGenerator>
#include <QtMath>

DataSource::DataSource(QObject *parent) : QObject(parent) {
  // 定时生成输出模拟数据
  connect(&timer_, &QTimer::timeout, this, &DataSource::generateData);
  timer_.setInterval(20);  // 50 FPS
}

void DataSource::start() { timer_.start(); }

void DataSource::stop() { timer_.stop(); }

void DataSource::reset() {
  points_.clear();
  time_ = 0;
  emit pointsChanged();
}

void DataSource::setMaxPoints(int value) {
  if (max_points_ != value && value > 0) {
    max_points_ = value;
    emit maxPointsChanged();
  }
}

void DataSource::setBatchSize(int value) {
  if (batch_size_ != value && value > 0) {
    batch_size_ = value;
    emit batchSizeChanged();
  }
}

void DataSource::setAmplitude(qreal value) {
  if (!qFuzzyCompare(amplitude_, value) && value > 0) {
    amplitude_ = value;
    emit amplitudeChanged();
  }
}

void DataSource::generateData() {
  const qreal dt = 0.01;

  if (points_.capacity() < max_points_) {
    points_.reserve(max_points_);
  }

  for (int i = 0; i < batch_size_; ++i) {
    qreal x = time_;
    // 根据不同的振幅生成不同的波形
    qreal y;
    if (amplitude_ == 100) {
      y = qSin(x) * amplitude_;  // 正弦波
    } else {
      y = qCos(x * 0.5) * amplitude_;  // 余弦波，频率稍低
    }

    points_.append(QPointF(x, y));
    time_ += dt;
  }

  if (points_.size() > max_points_) {
    int removeCount = points_.size() - max_points_;
    points_.remove(0, removeCount);
  }

  emit pointsChanged();
}