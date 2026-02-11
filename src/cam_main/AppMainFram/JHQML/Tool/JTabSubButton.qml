import QtQuick 2.0

Item {
    id: tabButton
    implicitWidth:  100
    implicitHeight: 30

    property string btn_text: qsTr("Text")
    property int text_size: 16
    property var text_color:      "black"
    property var checked_color:   "#9ac6ff"
    property var uncheckde_color: "#00000000"
    property var text_unchecked_color: text_color

    signal click

    //默认参数
    property int  index: 0
    property bool checked: false

    Text {
        id: tag
        text: btn_text
        color: text_color
//        font.pixelSize: text_size
        font.pointSize: 12
        font.family:localFont.name
        anchors.centerIn: parent
    }

    Rectangle {
        width: parent.width
        height: 3
        anchors.bottom: parent.bottom
        color: checked ? checked_color : uncheckde_color
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        onPressed: {
            tabButton.parent.check(index)
            click()
        }
    }
}

