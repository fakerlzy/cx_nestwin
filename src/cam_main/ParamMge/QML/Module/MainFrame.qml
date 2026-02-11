import QtQuick 2.0

Rectangle {
    anchors.fill: parent

    Text {
        anchors.centerIn: parent
//        font.pixelSize: 32
        font.pointSize: 24
        text: qsTr("Hello World")
    }
}
