import QtQuick 2.8
import QtQuick.Controls 2.2
import JHQML 1.0

Rectangle {
    implicitWidth:  249
    implicitHeight: 176
    color: "lightgray"
    border.color: "gray"
    border.width: 1
    radius: 5

    // Tool基础参数 x,y,width,height
    signal selected(var obj)                   //被选中的信号
    property var src_component: null           //源Component，用于构造自己
    property string tool_url: "qrc:/JHQML/Function/TMotorCtrl.qml"

    property var tool_pare: {
        "x": qsTr("X坐标"),
        "y": qsTr("Y坐标"),
        "width": qsTr("宽度"),
        "height": qsTr("高度"),
        "cmd_name": qsTr("英文指令名称"),
        "motor_name": qsTr("电机中文名称")
    }


    // 外界配置参数
    property bool   is_mask: false
    property string motor_name: qsTr("电机名称")
    property string cmd_name: ""  //指令名称，例如 WB_Motor 代表网板电机

    // 自己配置参数
    property int left_width: 175
    property int button_width: 48
    property int button_height: 38

    onMotor_nameChanged: {
        if(cmd_name != ""){
            cpp_tool.set_para(cmd_name, motor_name)
        }
    }

    // 标题部分
    JTitleLine {
        id: mtitle
        width: parent.width-3
        title: motor_name
    }

    // 参数设置
    JInput_Autoset {
        x: 0
        y: 28
        width: left_width
        tag: qsTr("速度(mm/s)")
        para_name: cmd_name+"_qml_speed"
    }
    JInput_Autoset {
        x: 0
        y: 60
        width: left_width
        tag: qsTr("距离(mm)")
        para_name: cmd_name+"_qml_dist"
    }

    // 距离模式运动
    Text {
        x: 10
        y: 103
        width: 56
        height: 17
//        font.pixelSize: 14
        font.pointSize: 10.5
        text: qsTr("距离模式")
    }
    JButton_Icon {
        x: 74
        y: 92
        width: button_width
        height: button_height
        icon_src: "qrc:/JHQML/Image/up.png"
        onClick: cpp_tool.send_cmd("TMotor", "move#"+cmd_name+"#dist#1")
    }
    JButton_Icon {
        x: 127
        y: 92
        width: button_width
        height: button_height
        icon_src: "qrc:/JHQML/Image/down.png"
        onClick: cpp_tool.send_cmd("TMotor", "move#"+cmd_name+"#dist#-1")
    }

    // 速度模式运动
    Text {
        x: 10
        y: 148
//        font.pixelSize: 14
        font.pointSize: 10.5
        text: qsTr("速度模式")
    }
    JButton_Icon {
        x: 74
        y: 136
        width: button_width
        height: button_height
        icon_src: "qrc:/JHQML/Image/dup.png"
        onClick: cpp_tool.send_cmd("TMotor", "move#"+cmd_name+"#speed#1")
    }
    JButton_Icon {
        x: 127
        y: 136
        width: button_width
        height: button_height
        icon_src: "qrc:/JHQML/Image/ddown.png"
        onClick: cpp_tool.send_cmd("TMotor", "move#"+cmd_name+"#speed#-1")
    }

    // 当前位置
    Text {
        x: 187
        y: 28
        text: qsTr("当前位置")
//        font.pixelSize: 14
        font.pointSize: 10.5
    }
    Text {
        x: 182
        y: 43
        width: 65
        height: 24
        text: "0"
//        font.pixelSize: 14
        font.pointSize: 10.5
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
    JButton_Icon {
        x: 182
        y: 70
        width: 65
        height: 35
        icon_src: "qrc:/JHQML/Image/reset.png"
        onClick: cpp_tool.send_cmd("TMotor", "move#"+cmd_name+"#reset")
    }

    // 停止电机运动
    JButton_Icon {
        x: 182
        y: 109
        width: 65
        height: 65
        color: "#aa3333"
        icon_src: "qrc:/JHQML/Image/stop.png"
        onClick: cpp_tool.send_cmd("TMotor", "move#"+cmd_name+"#stop")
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

