import QtQuick 2.8

Rectangle {
    implicitHeight: 30
    implicitWidth:  100
    focus: true
    color: "lightgray"

    property string text: qsTr("Text")
    signal click

    //默认参数
    property int text_size: 16
    property var text_color: "black"

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        onPressed: {
            tag.scale = 1.1
            click()
        }
        onReleased: tag.scale = 1
    }

    Text {
        id: tag
        text: text
        color: text_color
//        font.pixelSize: text_size
        font.pointSize: 12
        font.family:localFont.name
        anchors.centerIn: parent
    }
}
