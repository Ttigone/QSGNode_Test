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

  QVector<QPointF> points() const { return m_points; }

  int maxPoints() const { return m_maxPoints; }
  void setMaxPoints(int value);

  int batchSize() const { return m_batchSize; }
  void setBatchSize(int value);

  qreal amplitude() const { return m_amplitude; }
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
  QVector<QPointF> m_points;
  QTimer m_timer;
  qreal m_time = 0;
  int m_maxPoints = 10000000;  // 保存的最大点数
  int m_batchSize = 200;       // 每次生成批量
  qreal m_amplitude = 100.0;   // 信号幅度
};
