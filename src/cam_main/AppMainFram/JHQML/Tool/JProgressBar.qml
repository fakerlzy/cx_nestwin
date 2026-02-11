import QtQuick 2.0

Item{
    id:rect

    property var tag: ""
    property var tag_color: "black"
    property var value_color: "#00FF00"
    property var bk_color: "lightgray"
    property var text_color: "black"
    property var progress_value: 0
    property var text_visible: false

    Rectangle {
        id: progress_bar
        anchors.top: parent.top
        x:0
        width: parent.width
        height: parent.height
        color: bk_color


        Rectangle {
            height: parent.height
            color: value_color
            width: parent.width*progress_value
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
            text: progress_value.toFixed(1)*100+"%"
            visible: text_visible
        }

    }

}
