import QtQuick 2.0

Item {
    width: parent.width-5
    height: 24

    property string para_name: ""  //参数名

    Text {
        id: title
        anchors.bottom: parent.bottom
        font.pixelSize: 16
        verticalAlignment: Text.AlignBottom
        text: para_name
    }

    Rectangle {
        x: title.width+5
        width: parent.width-x
        height: 1
        color: "#99c5ff"
        anchors.verticalCenter: title.verticalCenter
    }

}
