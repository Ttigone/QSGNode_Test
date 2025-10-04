import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import MyModule 1.0

ApplicationWindow {
    visible: true
    width: 1200
    height: 800
    title: "QML + OpenGL 高性能绘图示例"

    DataSource {
        id: dataSource
        maxPoints: 1000000 // 百万点数据
        batchSize: 200 // 每次生成200个点
        amplitude: 100 // 振幅
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 10
            spacing: 10

            Button {
                text: "开始"
                onClicked: dataSource.start()
            }
            Button {
                text: "暂停"
                onClicked: dataSource.stop()
            }
            Button {
                text: "重置"
                onClicked: {
                    dataSource.reset()
                    plot.resetTransform()
                }
            }

            CheckBox {
                text: "显示全部历史数据"
                checked: plot.showAllData
                onCheckedChanged: plot.showAllData = checked
            }

            CheckBox {
                text: "显示网格线"
                checked: plot.showGrid
                onCheckedChanged: plot.showGrid = checked
            }

            Text {
                text: "采样数量："
            }

            Slider {
                from: 1000
                to: 10000
                value: plot.targetSamples
                onValueChanged: plot.targetSamples = value
            }

            Text {
                text: "总点数: " + dataSource.points.length
            }

        }

        Rectangle {
            id: plotContainer
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: "black"

            GLPlotItem {
                id: plot
                anchors.fill: parent
                points: dataSource.points
                targetSamples: 4000 // 默认采样数量
                showAllData: true // 显示全部历史数据
                
                Rectangle {
                    id: coordPanel
                    anchors.top: parent.top
                    anchors.right: parent.right
                    anchors.margins: 12
                    color: "#80000000"
                    radius: 4
                    width: 280 // 调整宽度适应更多文字
                    height: 80 // 增加高度显示更多信息

                    Column {
                        anchors.fill: parent
                        anchors.margins: 6
                        spacing: 2
                        Text {
                            text: "鼠标: "
                                  + (isNaN(
                                         plot.mouseDataPos.x) ? "--" : plot.mouseDataPos.x.toFixed(
                                                                    3)) + ", "
                                  + (isNaN(
                                         plot.mouseDataPos.y) ? "--" : plot.mouseDataPos.y.toFixed(
                                                                    3))
                            color: "white"
                            font.pixelSize: 12
                            elide: Text.ElideRight
                        }
                        Text {
                            text: "最近点: " + (plot.hasHoveredPoint ? plot.hoveredPoint.x.toFixed(
                                                                        3) + ", "
                                                                    + plot.hoveredPoint.y.toFixed(
                                                                        3) : "无")
                            color: "yellow" // 与悬停点标记颜色匹配
                            font.pixelSize: 12
                        }
                        Text {
                            text: "点数: " + dataSource.points.length + " / "
                                  + dataSource.maxPoints + " (显示: " + Math.round(
                                      plot.targetSamples) + "点)"
                            color: "white"
                            font.pixelSize: 12
                        }
                        Text {
                            color: "lightgreen"
                            text: "提示: Shift+滚轮调整横轴缩放"
                            font.pixelSize: 11
                            font.italic: true
                        }
                    }
                }
            }
        }
    }
}
