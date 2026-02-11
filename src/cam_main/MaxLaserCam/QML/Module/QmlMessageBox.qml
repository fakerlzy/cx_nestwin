import QtQuick 2.12
import QtQuick.Controls 2.2

Popup {
    id: msgBox

    implicitWidth: 400
    implicitHeight: 180
    x: (parent.width - width) * 0.5
    y: (parent.height - height) * 0.5
    modal: true
    closePolicy: Popup.NoAutoClose

    property string msgTitle: ""
    property string msgText: ""
    property int msgType: 0  // 0: Info, 1: Warning, 2: Question
    property bool isQuestion: false  // 是否为询问框模式

    background: Rectangle {
        anchors.fill: parent
        color: "#373737"
        border.color: "#808080"
        border.width: 1

        // 标题栏
        Rectangle {
            id: titleBar
            x: 1
            y: 1
            width: parent.width - 2
            height: 35
            color: "#272727"

            // 图标
            Text {
                id: iconText
                anchors.left: parent.left
                anchors.leftMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                font.pixelSize: 18
                text: msgType === 1 ? "⚠" : "ℹ"
                color: msgType === 1 ? "#FFA500" : "#4FC3F7"
            }

            // 标题
            Text {
                id: titleText
                text: msgTitle
                color: "#FFFFFF"
                font.pixelSize: 14
                anchors.left: iconText.right
                anchors.leftMargin: 8
                anchors.verticalCenter: parent.verticalCenter
            }

            // 关闭按钮
            Rectangle {
                id: closeBtn
                width: 30
                height: 25
                anchors.right: parent.right
                anchors.rightMargin: 5
                anchors.verticalCenter: parent.verticalCenter
                color: closeBtnArea.containsMouse ? "#E81123" : "transparent"
                radius: 2

                Text {
                    anchors.centerIn: parent
                    text: "✕"
                    color: "#FFFFFF"
                    font.pixelSize: 14
                }

                MouseArea {
                    id: closeBtnArea
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        msgBox.close()
                    }
                }
            }

            // 拖动区域
            MouseArea {
                anchors.fill: parent
                anchors.rightMargin: 40
                property point clickPos: "0,0"

                onPressed: {
                    clickPos = Qt.point(mouse.x, mouse.y)
                }
                onPositionChanged: {
                    var delta = Qt.point(mouse.x - clickPos.x, mouse.y - clickPos.y)
                    msgBox.x += delta.x
                    msgBox.y += delta.y
                }
            }
        }

        // 消息内容
        Text {
            id: contentText
            anchors.top: titleBar.bottom
            anchors.topMargin: 20
            anchors.left: parent.left
            anchors.leftMargin: 20
            anchors.right: parent.right
            anchors.rightMargin: 20
            text: msgText
            color: "#FFFFFF"
            font.pixelSize: 14
            wrapMode: Text.WordWrap
        }

        // 普通确定按钮（非询问框模式）
        Rectangle {
            id: okBtn
            width: 80
            height: 30
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 15
            anchors.horizontalCenter: parent.horizontalCenter
            visible: !isQuestion
            color: okBtnArea.containsMouse ? "#555555" : "#454545"
            border.color: "#808080"
            radius: 3

            Text {
                anchors.centerIn: parent
                text: qsTr("确 定")
                color: "#FFFFFF"
                font.pixelSize: 14
            }

            MouseArea {
                id: okBtnArea
                anchors.fill: parent
                hoverEnabled: true
                onClicked: {
                    msgBox.close()
                }
            }
        }

        // 询问框按钮组（三个按钮：保存/不保存/取消）
        Row {
            id: questionBtnRow
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 15
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 20
            visible: isQuestion

            // 保存按钮 (btnIdx = 0)
            Rectangle {
                width: 80
                height: 30
                color: saveArea.containsMouse ? "#4A90D9" : "#3A7BC8"
                border.color: "#2A6BB8"
                radius: 3

                Text {
                    anchors.centerIn: parent
                    text: qsTr("保 存")
                    color: "#FFFFFF"
                    font.pixelSize: 14
                }

                MouseArea {
                    id: saveArea
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        msgBox.close()
                        cpp_para.onQmlMsgBoxBtnClicked(0)
                    }
                }
            }

            // 不保存按钮 (btnIdx = 1)
            Rectangle {
                width: 80
                height: 30
                color: noSaveArea.containsMouse ? "#555555" : "#454545"
                border.color: "#808080"
                radius: 3

                Text {
                    anchors.centerIn: parent
                    text: qsTr("不保存")
                    color: "#FFFFFF"
                    font.pixelSize: 14
                }

                MouseArea {
                    id: noSaveArea
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        msgBox.close()
                        cpp_para.onQmlMsgBoxBtnClicked(1)
                    }
                }
            }

            // 取消按钮 (btnIdx = 2)
            Rectangle {
                width: 80
                height: 30
                color: cancelArea.containsMouse ? "#555555" : "#454545"
                border.color: "#808080"
                radius: 3

                Text {
                    anchors.centerIn: parent
                    text: qsTr("取 消")
                    color: "#FFFFFF"
                    font.pixelSize: 14
                }

                MouseArea {
                    id: cancelArea
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        msgBox.close()
                        cpp_para.onQmlMsgBoxBtnClicked(2)
                    }
                }
            }
        }
    }

    // 连接 C++ 信号
    Connections {
        target: cpp_para
        onShowQmlInfoMesgbox: {
            console.log("QmlMessageBox: onShowQmlInfoMesgbox received", title, info)
            msgBox.isQuestion = false
            msgBox.msgType = 0
            msgBox.msgTitle = title
            msgBox.msgText = info
            msgBox.open()
        }
        onShowQmlWarningMesgbox: {
            console.log("QmlMessageBox: onShowQmlWarningMesgbox received", title, info)
            msgBox.isQuestion = false
            msgBox.msgType = 1
            msgBox.msgTitle = title
            msgBox.msgText = info
            msgBox.open()
        }
        onShowQmlQuestionMesgbox: {
            console.log("QmlMessageBox: onShowQmlQuestionMesgbox received", title, info)
            msgBox.isQuestion = true
            msgBox.msgType = 2
            msgBox.msgTitle = title
            msgBox.msgText = info
            msgBox.open()
        }
    }

    Component.onCompleted: {
        console.log("QmlMessageBox loaded, parent:", parent, "parent.width:", parent ? parent.width : "null")
    }
}
