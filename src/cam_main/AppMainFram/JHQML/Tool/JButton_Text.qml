import QtQuick 2.8

Rectangle {
    property string btn_text: qsTr("Text")
    property var bkcolor:"#99c5ff"
    property var hover_color:"#ff8800"
    property var press_color:"#0088ff"
    property var border_color:"#67a0ff"
    property var border_width:0
    property var tag_scale:tag.scale
    property alias btnRect: btn_root


    id: btn_root
    implicitWidth:  tag.width+10
    implicitHeight: 30
    focus: true
    color: bkcolor//"#4488aa"
    radius: height/2
    border.color: border_color
    border.width: border_width

    signal click
    signal doubleclick
    signal buttonUp
    signal press
    signal release
    // 默认参数
    property int  font_pSize: height-14*dShowRatio_Min
    property var  tag_color: "black"

    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        onPressed: {
//            tag_scale = tag.scale
//            tag.scale += 0.5
//            tag.color = "#00aa00"
            btn_root.color= press_color
            press()
        }
        onReleased: {
//            tag.color = "#000000"
//            tag.scale = tag_scale
            buttonUp()
            release()
        }
        onClicked: {
            btn_root.forceActiveFocus() // 让输入框失去焦点
            click()
            btn_root.color= press_color
        }
        onDoubleClicked: {
            doubleclick()
        }
        onEntered:{
            btn_root.color= hover_color
        }
        onExited: {
            btn_root.color=bkcolor
        }
    }


    Text {
        id: tag
        color: tag_color
        anchors.centerIn: parent
        text: btn_text
//        font.pixelSize: font_pSize
        font.pointSize: font_pSize*0.75
        font.family: localFont.name
    }
}

