import QtQuick 2.9
import QtQuick.Controls 2.2

Rectangle {
    id: btn
    // 通用属性
    property var ptype: "PButtonText"
    property var pid: -1

    // 个性属性
    property var checkable:   false
    property var checked:     false

    property var normal_text:   ""
    property var checked_text:  normal_text

    property var normal_color:  "#E0E0E0"
    property var checked_color: "#353637"
    property var hover_color:   "#A0A0A0"

    property var text_normal_color:  "#000000"
    property var text_checked_color: "#FFFFFF"
    property var fsize: 14*dShowRatio_Min

    property var normal_cmd:    ""
    property var checked_cmd:   ""

    // 设置属性
    color: normal_color

    Text {
        id: tag
//        font.pixelSize: fsize
        font.pointSize: fsize//9*dShowRatio_Min
        y:50*dShowRatio_Min
        anchors.centerIn: parent
        text:  normal_text
        color: text_normal_color
        font.bold: true
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        onEntered:  btn.color = hover_color
        onExited: btn.color = (checkable&&checked) ? checked_color : normal_color
        onPressed:  tag.scale = 1.1
        onReleased: tag.scale = 1.0
        onClicked: {
            // 执行状态变化
            if(checkable){
                // 改变状态
                checked = !checked
                // 配置字体
                tag.text = checked ? checked_text : normal_text
                // 配置颜色
                btn.color = checked ? checked_color : normal_color
                tag.color = checked ? text_checked_color : text_normal_color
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
        normal_text        = paras[3]
        checked_text       = paras[4]
        normal_color       = paras[5]
        checked_color      = paras[6]
        hover_color        = paras[7]
        text_normal_color  = paras[8]
        text_checked_color = paras[9]
        normal_cmd         = paras[10]
        checked_cmd        = paras[11]
        // 更新UI显示
        update_ui(checkable)
    }

    // 刷新显示(字体内容，背景颜色，文字颜色)
    function update_ui(isCheckable){
        if(isCheckable){
            // 配置字体
            tag.text = checked ? checked_text : normal_text
            // 配置颜色
            btn.color = checked ? checked_color : normal_color
            tag.color = checked ? text_checked_color : text_normal_color
        }
        else {
            checked = false
            // 配置字体
            tag.text = normal_text
            // 配置颜色
            btn.color = normal_color
            tag.color = text_normal_color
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
