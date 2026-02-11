import QtQuick 2.8
import QtQuick.Controls 2.2

Rectangle {
    id: frame_root
    implicitWidth: 300
    implicitHeight: 200
    color: Qt.rgba(0.412, 0.412, 0.412, 0.9)
    border.color: Qt.rgba(0.5, 0.5, 0.5, 1.0)
    border.width: 2
    radius: 5
    clip: true

    property string title_text: "标题"
    property int title_height: 30

    //标题
    Text {
        id: title
        x: 8
        y: 4
        color: "white"
//        font.pixelSize: title_height-10
        font.pointSize: 15
        height: title_height-2
        horizontalAlignment: Text.AlignLeft
        text: title_text
    }

    //标题下的线
    Rectangle {
        id: segline
        y: title_height-2
        width: parent.width-6
        height: 2
        color: "#EEEEEE"
        anchors.horizontalCenter: parent.horizontalCenter
    }
}
