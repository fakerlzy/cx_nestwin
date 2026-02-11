import QtQuick 2.0

Item{
    id:rect

    property var tag: ""
    property var tag_color: "white"
    property var value_color: "#00AF3A"
    property var bk_color: "#00000000"
    property var text_color: "white"
    property var progress_value: 0
    property var text_visible: true

    Rectangle {
        id: progress_bar
        anchors.top: parent.top
        x:0
        width: parent.width
        height: parent.height
        color: bk_color
        radius: 3
        border.width: 1
        border.color: "white"

        Rectangle {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.margins: 2
            color: value_color
            width: (parent.width-4)*progress_value
        }
        Text {
            anchors.fill: parent
            anchors.leftMargin: height*0.5
//            font.pixelSize: 16
            font.pointSize: 12*dShowRatio_Min
            font.family: localFont.name
            color: text_color
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: (progress_value*100).toFixed(0)+"%"
            visible: text_visible
        }

    }

}
