import QtQuick 2.0

Rectangle {
    id: tabButton

    property string btn_text: qsTr("")
    property int text_size: 16
    property var text_color:      "white"
    property var checked_color:   "#dddddd"//"#9ac6ff"
    property var uncheckde_color: "gray"
    property var text_unchecked_color: text_color

    signal click

    //默认参数
    property int  index: 0
    property bool checked: false
    //color: checked ? checked_color : uncheckde_color
    color:checked_color

    Text {
        id: tag
        text: btn_text
        color: text_color
        font.pixelSize: text_size
        anchors.centerIn: parent
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        onPressed: {
            tabButton.parent.currentIndex = index
            click()

        }
    }

    Rectangle{
        id:tmark
        visible: checked
        anchors.top: tabButton.bottom
        anchors.topMargin: 3
        anchors.left: tabButton.left
        width: 40
        height: 2
        color: "black" }
}
