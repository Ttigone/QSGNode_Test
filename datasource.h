#pragma once

#include <QObject>
#include <QPointF>
#include <QTimer>
#include <QVector>

class DataSource : public QObject {
  Q_OBJECT
  Q_PROPERTY(QVector<QPointF> points READ points NOTIFY pointsChanged)
  Q_PROPERTY(
      int maxPoints READ maxPoints WRITE setMaxPoints NOTIFY maxPointsChanged)
  Q_PROPERTY(
      int batchSize READ batchSize WRITE setBatchSize NOTIFY batchSizeChanged)
  Q_PROPERTY(
      qreal amplitude READ amplitude WRITE setAmplitude NOTIFY amplitudeChanged)

 public:
  explicit DataSource(QObject *parent = nullptr);

  QVector<QPointF> points() const { return points_; }

  int maxPoints() const { return max_points_; }
  void setMaxPoints(int value);

  int batchSize() const { return batch_size_; }
  void setBatchSize(int value);

  qreal amplitude() const { return amplitude_; }
  void setAmplitude(qreal value);

 public slots:
  void start();
  void stop();
  void reset();

 signals:
  void pointsChanged();
  void maxPointsChanged();
  void batchSizeChanged();
  void amplitudeChanged();

 private slots:
  void generateData();

 private:
  QVector<QPointF> points_;
  QTimer timer_;
  qreal time_ = 0;
  int max_points_ = 10000000;  // 保存的最大点数, 1000 万
  int batch_size_ = 20000;     // 每次生成批量
  qreal amplitude_ = 100.0;    // 信号幅度, 振幅
};
