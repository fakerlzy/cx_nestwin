import QtQuick 2.8

Item {
    id: titleLineRoot
    implicitHeight: 28*dShowRatio_H
    implicitWidth:  200*dShowRatio_W
    focus: true

    property string title: "标题头"
    property var tfontsize: 12*dShowRatio_Min //16*dShowRatio_W
    property string title_color:  Qt.rgba(0.008, 0.465, 0.621, 1.0)

    // 点击标题区域让输入框失去焦点
    MouseArea {
        anchors.fill: parent
        propagateComposedEvents: true
        onClicked: {
            titleLineRoot.forceActiveFocus()
            mouse.accepted = false
        }
    }

    // 显示标题的文字
    Text {
        id: mtext
        color:title_color
        text: title
        wrapMode: Text.WordWrap
//        font.pixelSize: tfontsize
//        font.pointSize: tfontsize*0.75*dShowRatio_Min
        font.pointSize: tfontsize
        font.family: localFont.name
        anchors.left: parent.left
        anchors.bottom: parent.bottom
    }

    // 显示标题后面的那条横线
    Rectangle {
        height: 1*dShowRatio_H
        color: "gray"
        anchors.left: mtext.right
        anchors.leftMargin: 8*dShowRatio_W
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 5*dShowRatio_H
    }
}
