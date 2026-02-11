import QtQuick 2.0
import QtQuick.Controls 2.2
import JHQML 1.0

YPopup {
    id: paraset_rect
    width: 830*dShowRatio_W
    height: 800*dShowRatio_H
    title_text: qsTr("设置")

    property var btn_width: (width-2)*0.25

    // 一级导航栏
    JTabBar {
        id: tabbar
        x:-paraset_rect.titleOffset
        y:36*dShowRatio_H - paraset_rect.titleOffset
        //width: parent.width-10

        JTabButton{
            width: btn_width

            btn_text: qsTr("0.软件参数")

        }
        JTabButton{
            x: btn_width
            width: btn_width
            btn_text: qsTr("1.用户参数")
        }
//        JTabButton{
//            x: btn_width*2
//            width: btn_width
//            btn_text: qsTr("2.软件参数")
//        }


        onSelectObj: fresh_selector(obj)

        Component.onCompleted: {
            currentIndex = 0
        }
    }


    // 二级导航栏
    ParaSelector {
        id: paraSelectors
        x: 5 - paraset_rect.titleOffset
        y: 60*dShowRatio_H
        width: 180*dShowRatio_W
        height: parent.height-137*dShowRatio_H
    }

    // 实体参数部分
    Rectangle {
        x: paraSelectors.width+10*dShowRatio_W - paraset_rect.titleOffset
        y: 60*dShowRatio_H
        width: parent.width-paraSelectors.width+paraset_rect.titleOffset-2
        height: parent.height-137*dShowRatio_H
        border.color: "gray"
        border.width: 1
        ScrollView {
            anchors.fill: parent
            anchors.margins: 2
            contentHeight: parent.height-137*dShowRatio_H//300*dShowRatio_H
            contentWidth: 600*dShowRatio_W
            clip: true

            Item {
                id: paraShow
                anchors.fill: parent
            }
        }
    }

    JProgressBar{
        id:paraProgress
        anchors.top: paraSelectors.bottom
        height: 5*dShowRatio_H
        x:-paraset_rect.titleOffset
        width: parent.width+2*paraset_rect.titleOffset
        value_color: "#0000dd"


    }

    JButton_Text {

        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 10
        width: 140
        height: 30
        radius: 2
        btn_text: qsTr("确认")
        font_pSize:16
        onClick: {
            cpp_tool.send_cmd("ProcessCad2D","Qml##init_cad_para")
            paraset_rect.destroy()
        }
    }
    Flow{
        anchors.left: parent.left
        anchors.leftMargin: 45*dShowRatio_W
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 10*dShowRatio_H
        visible: false
//        anchors.right: parent.right
//        anchors.rightMargin: 30
        spacing: 60*dShowRatio_W
        JButton_Text {
            width: 140*dShowRatio_W
            height: 30*dShowRatio_H
            radius: 2
            btn_text: qsTr("导入参数")
            font_pSize:16*dShowRatio_W
            onClick: {
                param_mge.importFile()
            }
        }
        JButton_Text {
            width: 140*dShowRatio_W
            height: 30*dShowRatio_H
            radius: 2
            btn_text: qsTr("导出参数")
            font_pSize:16*dShowRatio_W
            onClick: {
                param_mge.exportFile()
            }
        }
        JButton_Text {
            id:tReadParam
            width: 140*dShowRatio_W
            height: 30*dShowRatio_H
            radius: 2
            btn_text: qsTr("从终端读取")
            font_pSize:16*dShowRatio_W
            onClick: {
                param_mge.getFileFromArm()
                freshbtnstd(false)
            }
        }
        JButton_Text {
            id:tWriteParam
//            x: 450*dShowRatio_W
            width: 140*dShowRatio_W
            height: 30*dShowRatio_H
            radius: 2
            btn_text: qsTr("下载到终端")
            font_pSize:16*dShowRatio_W
            onClick: {
                param_mge.tranFileToArm()
                freshbtnstd(false)
            }
        }



    }
    Component.onCompleted: {
        var bConnect = parseInt(cpp_para.try_get_para("m_nConnectStd","0"))===1

        tReadParam.visible = bConnect
        tWriteParam.visible = bConnect
    }
    Connections {
        target: cpp_signal
        onUpdate_machine_para_trans_progress:{
            paraProgress.progress_value = value
            if(value===1.0){
                freshbtnstd(true)
                cpp_para.set_para("m_strMsgTitle",qsTr("平台参数"))
                cpp_para.set_para("m_strMsgInfo",qsTr("平台配置参数传输完成。"))
                add_qml("qrc:/Module/myMessageBox.qml",m_dialog)
            }
        }
        onQml_fresh_parameter:{
            var bConnect = parseInt(cpp_para.try_get_para("m_nConnectStd","0"))===1
            freshbtnstd(bConnect)
        }
    }

    function freshbtnstd(isEnable) {
         tReadParam.visible = isEnable
        tWriteParam.visible = isEnable
    }


    /************************ 逻辑功能部分 *************************/

    function fresh_selector(obj) { //刷新二级菜单
        // 将三级参数清空

        // 刷新二级导航栏
        paraSelectors.paratile  = obj.btn_text
        paraSelectors.update_selector()
        //paraSelectors.paraitems = cpp_para.get_table_keys(obj.btn_text)
        // 刷新最新的参数
        //if(paraSelectors.paraitems.length > 0){
            paraSelectors.update_paras(0)
        //}
    }
    function fresh_parashow(table_name) { //在参数界面根据参数表显示具体参数
        //paraShow.get_para_items(table_name)
        var qmlsrc = "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/ParaSet/Para_content/"+table_name +".qml"
        paraset_show_qml(qmlsrc)
    }
    // 直接显示QML界面
    function paraset_show_qml(qmlsrc){
        // 先清空参数
        paraset_clear_para_show()
        // 显示界面
        Qt.createComponent(qmlsrc).createObject(paraShow)
    }
    // 清空参数列表
    function paraset_clear_para_show(){
        var childs = paraShow.children

        for(var i in childs){
            childs[i].destroy()
        }

    }

}

