#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QtQml>

#include "datasource.h"
#include "glplotitem.h"

int main(int argc, char *argv[]) {
  QGuiApplication app(argc, argv);

  qmlRegisterType<DataSource>("MyModule", 1, 0, "DataSource");
  qmlRegisterType<GLPlotItem>("MyModule", 1, 0, "GLPlotItem");

  QQmlApplicationEngine engine;
  const QUrl url(QStringLiteral("qrc:/quickchart/main.qml"));
  QObject::connect(
      &engine, &QQmlApplicationEngine::objectCreated, &app,
      [url](QObject *obj, const QUrl &objUrl) {
        if (!obj && url == objUrl) QCoreApplication::exit(-1);
      },
      Qt::QueuedConnection);
  engine.load(url);

  return app.exec();
}
