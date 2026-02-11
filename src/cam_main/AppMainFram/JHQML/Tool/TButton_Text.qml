import QtQuick 2.8

Rectangle {
    id: btn_root
    implicitHeight: 30
    implicitWidth:  tag.width+10
    focus: true
    color: "#4488aa"
    radius: 5

    // Tool基础参数 x,y,width,height
    signal selected(var obj)                   //被选中的信号
    property var src_component: null           //源Component，用于构造自己
    property string tool_url: "qrc:/JHQML/Tool/TButton_Text.qml"

    property string cmd_target: ""
    property string cmd_content: ""

    property var tool_pare: {
        "x": qsTr("X坐标"),
        "y": qsTr("Y坐标"),
        "width": qsTr("宽度"),
        "height": qsTr("高度"),
        "btn_text": qsTr("按钮名称"),
        "color": qsTr("颜色"),
        "cmd_target": qsTr("命令对象"),
        "cmd_content": qsTr("命令内容")
    }

    // 控件参数
    property bool   is_mask: false
    property string btn_text: qsTr("Text")
    signal click

    // 默认参数
    property int  font_pSize: height-10

    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        onPressed: {
            tag.scale += 0.1
            click()
            if(cmd_target != ""){
                cpp_tool.send_cmd(cmd_target, cmd_content)
            }
        }
        onReleased: tag.scale -= 0.1
    }

    Text {
        id: tag
        color: "white"
        anchors.centerIn: parent
        text: btn_text
//        font.pixelSize: font_pSize
        font.pointSize: 15
        font.family:localFont.name
    }

    //最下面插入TReactangle属性
    Rectangle {
        id: mask_rect
        anchors.fill: parent
        visible: is_mask
        implicitWidth: 200
        implicitHeight: 200
        color: "#00000000"
        border.color: "lightgreen"
        border.width: 0

        MouseArea {
            anchors.fill: parent
            onClicked: mask_rect.parent.selected(mask_rect.parent)
        }
    }

    function select() {
        mask_rect.border.width = 4
    }

    function unselect() {
        mask_rect.border.width = 0
    }
}

