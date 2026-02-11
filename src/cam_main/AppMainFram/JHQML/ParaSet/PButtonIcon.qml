import QtQuick 2.9
import QtQuick.Controls 2.2
import QtGraphicalEffects 1.0

Rectangle {
    id: btn
    // 通用属性
    property var ptype: "PButtonIcon"
    property var pid: -1

    // 个性属性
    property var checkable:   false
    property var checked:     false

    property var icon_src: "qrc:/JHQML/Image/none.png"
    property var icon_normal_color:  "#E0E0E0"
    property var icon_checked_color: "#9AC6FF"

    property var normal_color:  "#F0F0F0"
    property var hover_color:   "#A0A0A0"
    property var border_color:  "#00000000"

    property var tips: ""

    property var normal_cmd:    ""
    property var checked_cmd:   ""

    signal press
    signal release

    // 设置属性
    color: normal_color
    border.width: 1*dShowRatio_W
    border.color: border_color

    Image {
        id:                 image
        width: parent.width
        height: parent.height
        //anchors.fill:       parent
        anchors.centerIn:   parent
        anchors.margins:    2*dShowRatio_W
        source:             icon_src
        fillMode:           Image.PreserveAspectFit; //按比列填充，不会变形
        mipmap:             true
        smooth:             true
        antialiasing:       true
    }

    ColorOverlay {
        id: mask
        anchors.fill:       image
        source:             image
        color:              (checkable&&checked) ? icon_checked_color : icon_normal_color
    }

    // 底下提示框
    Rectangle {
        id: tip_rect
        visible: false
        y: btn.height+2*dShowRatio_H
        anchors.horizontalCenter: btn.horizontalCenter
        width: tip_text.width+10*dShowRatio_W
        height: tip_text.height+10*dShowRatio_H
        border.width: 1*dShowRatio_W
        border.color: "lightgray"

        Text {
            id: tip_text
//            font.pixelSize: 12
            font.pointSize: 9*dShowRatio_Min
            text: tips
            anchors.centerIn: parent
        }
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        onEntered:  {
            btn.color = hover_color
            if(tips !== ""){
                tip_rect.visible = true
            }
        }
        onExited:   {
            btn.color = normal_color
            tip_rect.visible = false
        }
        onPressed:  {
            image.scale = 1.1
            press()
        }
        onReleased: {
            image.scale = 1.0
            release()
        }
        onClicked: {
            // 执行状态变化
            if(checkable){
                // 改变状态
                checked = !checked
                // 配置颜色
                mask.color = checked ? icon_checked_color : icon_normal_color
                // 执行指令
                var cmd = checked ? checked_cmd : normal_cmd
                exec_cmd(cmd)
                // 同步数据库
                if(pid !== -1){
                    cpp_para.set_para_by_id(ptype, pid, "checked", checked?"1":"0")
                }
            }
            else {
                exec_cmd(normal_cmd)
            }
        }
    }

    Connections {
        target: cpp_para
//        onPara_changed:{//(ttype, tid, plist, vlist){
//            if(pid===tid && ptype===ttype){
//                var count = plist.length
//                for(var i=0; i<count; i++){
//                    if(plist[i] === "checkable"){
//                        checkable = vlist[i]==="1"
//                    }
//                    else if(plist[i] === "checked"){
//                        checked = vlist[i]==="1"
//                    }
//                    else {
//                        root[plist[i]] = vlist[i]
//                    }
//                }
//                // 刷新显示
//                update_ui(checkable)
//            }
//        }
    }

    Component.onCompleted: {
        // 如果没绑定数据库则放弃
        if(pid === -1)
            return;
        // 获取参数
        var paras = cpp_para.get_para_by_id(ptype, pid)
        // 设置参数
        checkable          = paras[1]==="1"
        checked            = paras[2]==="1"
        icon_src           = paras[3]
        icon_normal_color  = paras[4]
        icon_checked_color = paras[5]
        normal_color       = paras[6]
        hover_color        = paras[7]
        border_color       = paras[8]
        tips               = paras[9]
        normal_cmd         = paras[10]
        checked_cmd        = paras[11]
        // 更新UI显示
        update_ui(checkable)
    }

    // 刷新显示(字体内容，背景颜色，文字颜色)
    function update_ui(isCheckable){
        if(isCheckable){
            mask.color = checked ? icon_checked_color : icon_normal_color
        }
        else {
            checked = false
            mask.color = icon_normal_color
        }
    }

    // 执行CMD
    function exec_cmd(cmd) {
        try {
            eval(cmd)
        }
        catch(err){
            console.log(err)
        }
    }
}
