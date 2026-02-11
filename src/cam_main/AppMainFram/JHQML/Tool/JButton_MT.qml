import QtQuick 2.8

Rectangle {
    id: btn_root
    implicitHeight: 30
    implicitWidth:  tag.width+10
    focus: true
    color: "#4488aa"
    radius: 5
    border.color: "#114466"

    property string btn_text: qsTr("MT")
    signal click(var value)

    // 默认参数
    property int  font_pSize: height-10
    property bool isClicked: false

    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        onPressed: {
            isClicked = !isClicked
            if(isClicked){
                click(1)
                btn_root.color = "#1a5f82"
                btn_root.border.width = 3
            }
            else {
                click(0)
                btn_root.color = "#4488aa"
                btn_root.border.width = 0
            }
        }
    }

    Text {
        id: tag
        color: "white"
        anchors.centerIn: parent
        text: btn_text
//        font.pixelSize: font_pSize
        font.pointSize: 15
        font.family: localFont.name
    }
}

