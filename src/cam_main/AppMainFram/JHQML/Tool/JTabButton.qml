import QtQuick 2.0

Rectangle {
    id: tabButton
    implicitWidth:  100*dShowRatio_W
    implicitHeight: 30*dShowRatio_H

    property string btn_text: qsTr("Text")
    property int text_size: 12*dShowRatio_Min//16*dShowRatio_W
    property var text_color:      "black"
    property var check_text_color: "black"
    property var checked_color:   "#9ac6ff"
    property var uncheckde_color: "lightgray"
    property var text_unchecked_color: text_color

    signal click

    //默认参数
    property int  index: 0
    property bool checked: false
    color: checked ? checked_color : uncheckde_color

    Text {
        id: tag
        text: btn_text
        color: checked ? check_text_color : text_color
//        font.pixelSize: text_size
        font.pointSize: text_size
        font.family: localFont.name
        anchors.centerIn: parent
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        onPressed: {
            tabButton.parent.currentIndex = index
            checked = true
            click()
        }
    }
}
