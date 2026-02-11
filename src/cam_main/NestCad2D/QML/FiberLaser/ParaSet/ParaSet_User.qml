import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

JWidget {
    id: trect
    width: 700*dShowRatio_W
    height: 910*dShowRatio_H
    title_text: qsTr("设置")
//    anchors.fill: parent
//    clip: true

    property var btn_width: width*0.25

    // 一级导航栏
    JTabBar {
        id: tabbar
        x: 5*dShowRatio_W
        y:34*dShowRatio_H
        width: parent.width*0.6

        JTabButton{
            width: btn_width
            height: 30*dShowRatio_H
            btn_text: qsTr("用户参数设置")
        }
        onSelectObj: fresh_selector(obj)
    }

    Text {
        id:usertype
        anchors.right: parent.right
        anchors.rightMargin:40*dShowRatio_W
        text: m_para.user_name
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignHCenter
        height: 30*dShowRatio_H
        width: 80*dShowRatio_W
        Component.onCompleted: {
            var customerType = cpp_para.get_para("m_nUserType")
            if(customerType==="1"){//qsTr("系统厂家")
                m_para.user_name = qsTr("System")
            }
            else if(customerType==="2"){//qsTr("设备厂")
                m_para.user_name = qsTr("厂家")
            }
            else if(customerType==="3"){//qsTr("经销商")
                m_para.user_name = qsTr("admin")
            }
            else if(customerType==="4"){//qsTr("终端用户")
                m_para.user_name = qsTr("custom")
            }
            else{
                m_para.user_name = qsTr("custom")
            }
        }
    }

    JColor_Icon{
        anchors.right: usertype.left
        anchors.rightMargin: 5*dShowRatio_W
        icon_src: "qrc:/Image/design/user_normal.png"
        onClick: {
            add_qml("qrc:/Login/LoginPageUser.qml",m_front)
            trect.destroy()
        }
    }



    // 二级导航栏
    ParaSelector {
        id: paraSelectors
        x: 5*dShowRatio_W
        y: 79*dShowRatio_H
        width: 5*dShowRatio_W
        height: parent.height-137*dShowRatio_H
        visible: false
    }

    // 实体参数部分
    Rectangle {
        //id: tparaSelectors
        x:  paraSelectors.width
        y: 79*dShowRatio_H
        width: parent.width-x-5*dShowRatio_W
        height: parent.height-137*dShowRatio_H
        border.color: "gray"
        border.width: 1
        ScrollView {
            anchors.fill: parent
            anchors.margins: 2
            contentHeight: 300*dShowRatio_H
            contentWidth: 340*dShowRatio_W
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
        x:-2*dShowRatio_W
        width: parent.width
        value_color: "#0000dd"


    }

    Flow{
        anchors.left: parent.left
        anchors.leftMargin: 35*dShowRatio_W
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 10*dShowRatio_W
        anchors.right: parent.right
        anchors.rightMargin: 30*dShowRatio_W
        spacing: 50*dShowRatio_W
        JButton_Text {
            width: 120*dShowRatio_W
            height: 30*dShowRatio_H
            radius: 2
            btn_text: qsTr("导入参数")
            font_pSize:16*dShowRatio_W
            onClick: {
                param_mge.importFile()
            }
        }
        JButton_Text {
            width: 120*dShowRatio_W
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
            width: 120*dShowRatio_W
            height: 30*dShowRatio_H
            radius: 2
            btn_text: qsTr("从终端读取")
            font_pSize:16*dShowRatio_W
            onClick: {
                freshbtnstd(false)
                param_mge.getFileFromArm()
            }
        }
        JButton_Text {
            id:tWriteParam
            width: 120*dShowRatio_W
            height: 30*dShowRatio_H
            radius: 2
            btn_text: qsTr("下载到终端")
            font_pSize:16*dShowRatio_W
            onClick: {
                freshbtnstd(false)
                param_mge.tranFileToArm()
            }
        }

    }
    Component.onCompleted: {
        var bConnect = parseInt(cpp_para.try_get_para("m_nConnectStd","0"))===1
        freshbtnstd(bConnect)
    }
    Connections {
        target: cpp_signal
        onUpdate_machine_para_trans_progress:{
            paraProgress.progress_value = value
            if(value===1.0){
                freshbtnstd(true)
                cpp_para.set_para("m_strMsgTitle",qsTr("平台参数"))
                cpp_para.set_para("m_strMsgInfo",qsTr("平台配置参数传输完成"))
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
        var qmlsrc = "qrc:/GlassLaser_linux/ParaSet/Para_content/4_0.qml"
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
