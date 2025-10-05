import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import MyModule 1.0

ApplicationWindow {
    visible: true
    width: 1400
    height: 900
    title: "QML + OpenGL 高性能绘图示例 - 多图表支持"

    // 第一个数据源
    DataSource {
        id: dataSource1
        maxPoints: 50000
        batchSize: 100
        amplitude: 100
    }

    // 第二个数据源 - 不同的波形
    DataSource {
        id: dataSource2
        maxPoints: 50000
        batchSize: 100
        amplitude: 200
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            Layout.margins: 10
            spacing: 10

            Button {
                text: dataSource1.running ? "暂停" : "启动"
                onClicked: {
                    if (dataSource1.running) {
                        dataSource1.stop()
                        dataSource2.stop()
                    } else {
                        dataSource1.start()
                        dataSource2.start()
                    }
                }
            }

            Button {
                text: "重置"
                onClicked: {
                    dataSource1.reset()
                    dataSource2.reset()
                    plot1.resetTransform()
                    plot2.resetTransform()
                }
            }

            CheckBox {
                id: gridCheckBox
                text: "显示网格"
                checked: true
            }

            Text {
                color: "white"
                text: "提示: 拖拽平移，滚轮缩放，Shift+滚轮水平平移"
                font.pixelSize: 12
            }
        }

        // 多图表布局
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 10
            spacing: 10

            // 第一个图表
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: "#1e1e1e"
                border.color: "#404040"
                border.width: 1

                Text {
                    anchors.top: parent.top
                    anchors.left: parent.left
                    anchors.margins: 10
                    color: "white"
                    text: "图表 1 - 正弦波"
                    font.pixelSize: 14
                    font.bold: true
                }

                GLPlotItem {
                    id: plot1
                    anchors.fill: parent
                    anchors.margins: 5
                    points: dataSource1.points
                    showGrid: gridCheckBox.checked
                    
                    // X轴标签
                    Repeater {
                        model: plot1.xAxisTicks
                        
                        Text {
                            x: modelData.position - width/2
                            y: modelData.yPosition || (plot1.height - 25)
                            text: modelData.label
                            color: "lightgray"
                            font.pixelSize: 10
                            visible: x > 40 && x < plot1.width - 40
                        }
                    }
                    
                    // Y轴标签
                    Repeater {
                        model: plot1.yAxisTicks
                        
                        Text {
                            x: modelData.xPosition || 5
                            y: modelData.position - height/2
                            text: modelData.label
                            color: "lightgray"
                            font.pixelSize: 10
                            visible: y > 40 && y < plot1.height - 40
                        }
                    }

                    // 坐标信息面板
                    Rectangle {
                        anchors.top: parent.top
                        anchors.right: parent.right
                        anchors.margins: 10
                        width: 180
                        height: 80
                        color: "#2d2d2d"
                        border.color: "#555"
                        radius: 5
                        opacity: 0.9

                        Column {
                            anchors.fill: parent
                            anchors.margins: 6
                            spacing: 2

                            Text {
                                color: "lightblue"
                                text: `鼠标: (${plot1.mouseDataPos.x.toFixed(3)}, ${plot1.mouseDataPos.y.toFixed(3)})`
                                font.pixelSize: 10
                            }

                            Text {
                                visible: plot1.hasHoveredPoint
                                color: "yellow"
                                text: plot1.hasHoveredPoint ? `悬停: (${plot1.hoveredPoint.x.toFixed(3)}, ${plot1.hoveredPoint.y.toFixed(3)})` : ""
                                font.pixelSize: 10
                            }

                            Text {
                                color: "lightgreen"
                                text: `点数: ${plot1.points.length}`
                                font.pixelSize: 10
                            }
                        }
                    }
                }
            }

            // 第二个图表
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: "#1e1e1e"
                border.color: "#404040"
                border.width: 1

                Text {
                    anchors.top: parent.top
                    anchors.left: parent.left
                    anchors.margins: 10
                    color: "white"
                    text: "图表 2 - 余弦波"
                    font.pixelSize: 14
                    font.bold: true
                }

                GLPlotItem {
                    id: plot2
                    anchors.fill: parent
                    anchors.margins: 5
                    points: dataSource2.points
                    showGrid: gridCheckBox.checked
                    
                    // X轴标签
                    Repeater {
                        model: plot2.xAxisTicks
                        
                        Text {
                            x: modelData.position - width/2
                            y: modelData.yPosition || (plot2.height - 25)
                            text: modelData.label
                            color: "lightgray"
                            font.pixelSize: 10
                            visible: x > 40 && x < plot2.width - 40
                        }
                    }
                    
                    // Y轴标签
                    Repeater {
                        model: plot2.yAxisTicks
                        
                        Text {
                            x: modelData.xPosition || 5
                            y: modelData.position - height/2
                            text: modelData.label
                            color: "lightgray"
                            font.pixelSize: 10
                            visible: y > 40 && y < plot2.height - 40
                        }
                    }

                    Rectangle {
                        anchors.top: parent.top
                        anchors.right: parent.right
                        anchors.margins: 10
                        width: 180
                        height: 80
                        color: "#2d2d2d"
                        border.color: "#555"
                        radius: 5
                        opacity: 0.9

                        Column {
                            anchors.fill: parent
                            anchors.margins: 6
                            spacing: 2

                            Text {
                                color: "lightblue"
                                text: `鼠标: (${plot2.mouseDataPos.x.toFixed(3)}, ${plot2.mouseDataPos.y.toFixed(3)})`
                                font.pixelSize: 10
                            }

                            Text {
                                visible: plot2.hasHoveredPoint
                                color: "yellow"
                                text: plot2.hasHoveredPoint ? `悬停: (${plot2.hoveredPoint.x.toFixed(3)}, ${plot2.hoveredPoint.y.toFixed(3)})` : ""
                                font.pixelSize: 10
                            }

                            Text {
                                color: "lightgreen"
                                text: `点数: ${plot2.points.length}`
                                font.pixelSize: 10
                            }
                        }
                    }
                }
            }
        }
    }
}