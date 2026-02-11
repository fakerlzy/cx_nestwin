import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

PIconTextBtn {
    width: parent.width
    height: m_para.toolBar_height

    property var para_name: ""
    property var cmd_name:  ""

    Rectangle {
        x: 5
        anchors.bottom: parent.bottom
        width: parent.width-10
        height: 1
        color: "lightgray"
    }

    function click(){
        viewPart.visible = false
        if(checked){
            cpp_para.set_para(para_name,"1")
            cpp_tool.send_cmd("CadMgr2D", cmd_name+"#1")
        }
        else {
            cpp_para.set_para(para_name,"0")
            cpp_tool.send_cmd("CadMgr2D", cmd_name+"#0")
        }
    }

    Component.onCompleted: {
        checkable = true
        checked   = cpp_para.get_para(para_name)==="1"
        normal_color = "#FFFFFF"
        hover_color  = "lightcyan"
        icon_checked_color = "#1E90FF"
        normal_cmd  = 'click()'
        checked_cmd = 'click()'
        // 初始化外观
        init_style()
        update_ui(checkable)
    }
}
