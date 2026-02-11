import QtQuick 2.0

Item{
    id:rect

    property var tag: ""
    property var tag_color: "black"
    property var value_color: "#00FF00"
    property var bk_color: "white"
    property var progress_value: 0

    Rectangle {
        id: progress_bar
        anchors.fill: parent
        color: bk_color
        radius: 20*dShowRatio_W
        border.color: "gray"
        border.width: 1

        Rectangle {
            height: parent.height
            color: value_color
            width: parent.width*progress_value
            radius: height*0.5
        }
        Text {
            anchors.fill: parent
            anchors.leftMargin: height*0.5
//            font.pixelSize: 20
            font.pointSize: 15*dShowRatio_Min
            font.family: localFont.name
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: (progress_value*100).toFixed(0)+"%"
//            text: progress_value.toFixed(1)*100+"%"
        }
    }

}
