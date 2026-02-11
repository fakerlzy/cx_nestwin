import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

PIconTextBtn {
    width: parent.width
    height: 40*dShowRatio_H


    property var para_name: ""
    property var cmd_name:  ""
    property var    subDir: "" //自己的二级菜单 如果不为空说明有二级菜单
    property var    parentDir: "" //上一级菜单
    property var    item_allSubDir:[]         //所有二级菜单
    property var    item_dirNum:0         //二级菜单数量
    property var    parentX:0         //上级菜单的左上角坐标X
    property var    parentY:0         //上级菜单的左上角坐标Y

    Rectangle {
        x: 5*dShowRatio_W
        anchors.bottom: parent.bottom
        width: parent.width-10*dShowRatio_W
        height: 1
        color: "lightgray"
    }


//    onClick: {
//        click()
//    }

    onPress: {
        click()
    }

    function click(){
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
