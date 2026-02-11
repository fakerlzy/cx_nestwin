import QtQuick 2.9
import QtQuick.Controls 2.2
import QtGraphicalEffects 1.0

Rectangle {
    id: btn

    width: 64*dShowRatio_W
    height: 84*dShowRatio_H

    // 通用属性
    property var ptype: "PIconTextBtn"
    property var pid: -1

    // 个性属性
    property var checkable: false
    property var checked:   false
    property var ui_style:  "0"     //0代表左右显示，1代表上下演示

    property var icon_src: "qrc:/JHQML/Image/none.png"
    property var icon_src_checked: "qrc:/JHQML/Image/none.png"
    property var icon_normal_color:  "#00000000"
    property var icon_checked_color: "#AA000000"

    property var tag:           ""
    property var text_color:    "#000000"
    property var fsize:         14
    property var normal_color:  "#00000000"
    property var hover_color:   "#00000000"
    property var border_color:  "#00000000"

    property var normal_cmd:    ""
    property var checked_cmd:   normal_cmd

    signal press
    signal release
//    signal click  //不知道什么原因，加这条信号，会导致使用此控件的qml不能加函数功能，否则会出错
    // 设置属性
    color: normal_color
    border.width: 1
    border.color: border_color

    Image {
        id: image
        x:  2*dShowRatio_W
        y:  2*dShowRatio_W
        source:       icon_src
        fillMode:     Image.PreserveAspectFit; //按比列填充，不会变形
        mipmap:       true
        smooth:       true
        antialiasing: true
        Component.onCompleted: {
            if(checkable){
                if(icon_src_checked!="qrc:/JHQML/Image/none.png"){
                    source = checked?icon_src_checked:icon_src
                }else{
                    source = icon_src
                }
            }else{
                source = icon_src
            }
        }
    }

    ColorOverlay {
        id: mask
        anchors.fill: image
        source:       image
        color:        (checkable&&checked) ? icon_checked_color : icon_normal_color
    }

    Text {
        id: tip
//        font.pixelSize: fsize
        font.pointSize: 12*dShowRatio_Min
        font.family: localFont.name
        color: text_color
        text: tag
    }

    MouseArea {
        id: mouse_area
        anchors.fill: parent
        hoverEnabled: true
        onEntered:  btn.color = hover_color
        onExited:   btn.color = normal_color
        onPressed:  {
            tip.scale   = 1.1
            image.scale = 1.1
            press()
        }
        onReleased: {
            tip.scale   = 1.0
            image.scale = 1.0
            release()

            if(checkable){
                if(icon_src_checked!="qrc:/JHQML/Image/none.png"){
                    image.source = checked?icon_src:icon_src_checked
                }else{
                    image.source = icon_src
                }
            }else{
                image.source = icon_src
            }

        }
        onClicked: {
            triggle_click()
            //click()
            //press()
        }
    }

//    Connections {
//        target: cpp_para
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
//    }

    Component.onCompleted: {
        // 如果没绑定数据库则放弃
        if(pid === -1){
            init_style()
            return;
        }
        // 获取参数
        var paras = cpp_para.get_para_by_id(ptype, pid)
        // 设置参数
        checkable          = paras[1]==="1"
        checked            = paras[2]==="1"
        ui_style           = paras[3]
        icon_src           = paras[4]
        icon_normal_color  = paras[5]
        icon_checked_color = paras[6]
        tag                = paras[7]
        text_color         = paras[8]
        normal_color       = paras[9]
        hover_color        = paras[10]
        border_color       = paras[11]
        normal_cmd         = paras[12]
        checked_cmd        = paras[13]
        // 初始化外观
        init_style()
        update_ui(checkable)
    }


    function resetImage(){

           image.source = icon_src
           checked = false

    }

    // 初始化显示模式
    function init_style() {
        if(ui_style === "0"){
            image.height = btn.height-4
            image.width  = image.height
            tip.x = btn.height
            tip.height = btn.height
            tip.verticalAlignment = Text.AlignVCenter
        }
        else if(ui_style === "1"){
            tip.y = btn.height-20
            tip.height = 20
            tip.width = btn.width
            tip.horizontalAlignment = Text.AlignHCenter
            image.height = btn.height-24
            image.width  = image.height
            image.x = (btn.width-image.width)*0.5
        }
    }

    // 刷新界面
    function update_ui(isCheckable){
        if(isCheckable){
            mask.color = checked ? icon_checked_color : icon_normal_color
        }
        else {
            checked = false
            mask.color = icon_normal_color
        }
    }

    // 模拟点击
    function triggle_click(){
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
