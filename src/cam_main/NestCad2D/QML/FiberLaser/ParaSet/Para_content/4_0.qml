import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0
import "../../ManageBar" as ManageBar

Page {
    property string appendfix: "0"
    property var viewwidth: 0
    width: 700
    height: parent.height
    property bool show_roller_para: 1===parseInt(cpp_para.try_get_para("m_nUseAxisW","0"))

    JButton_Text{
        x:30*dShowRatio_W
        y:10*dShowRatio_H
        width: 200*dShowRatio_W
        height: 30*dShowRatio_H
        btn_text: qsTr("升级包路径")
        radius: 1
        font_pSize: 16*dShowRatio_Min
        onClick: {
            cpp_tool.send_cmd("craftexpress","Qml##set_importPath")
        }
    }
//    JText{
//        x: 30*dShowRatio_W
//        y: 40*dShowRatio_H
//        width: 524*dShowRatio_W
//        height: 30*dShowRatio_H
//        textl.wrapMode: Text.WordWrap

//        text_size: 16*dShowRatio_Min
//        tag_width:1
//        tag: qsTr("")
//        para_name: "m_strUpdatePath"
//        value_align: "left"

//    }
    JText_WordWrap{
        x: 30*dShowRatio_W
        y: 40*dShowRatio_H
        width: 524*dShowRatio_W
        height: 30*dShowRatio_H
        text_size: 12*dShowRatio_Min
        tag_width: 1
        tag: ("")
        para_name: "m_strUpdatePath"
        value_align: "left"

    }


    JButton_Text{
        id:tgetupd
        x:30*dShowRatio_W
        y:80*dShowRatio_H
        width: 290*dShowRatio_W
        height: 30*dShowRatio_H
        btn_text: qsTr("导出终端程序")
        radius: 1
        font_pSize: 16*dShowRatio_Min
        onClick: {
            cpp_tool.send_cmd("craftexpress","Qml##get_YSLaser")
        }
    }

    JButton_Text{
        id:tupdate
        x:360*dShowRatio_W
        y:80*dShowRatio_H
        width: 280*dShowRatio_W
        height: 30*dShowRatio_H
        btn_text: qsTr("升级终端")
        radius: 1
        font_pSize: 16*dShowRatio_Min
        onClick: {
            show_qml("qrc:/Dialog/UpdateDialog.qml", m_dialog)

        }
    }

    Text {
        x:25*dShowRatio_W
        y:135*dShowRatio_H
        width: 100*dShowRatio_W
        height: 30*dShowRatio_H
//        font.pixelSize: 16
        font.pointSize: 12*dShowRatio_Min
        font.family: localFont.name
        font.bold:true
        color: "#80BAFF"
        text: qsTr("语言")
        verticalAlignment: Text.AlignVCenter
    }
    JComboBox_Text {
        x: 167*dShowRatio_W
        y: 135*dShowRatio_H
        width: 214*dShowRatio_W
        height: 35*dShowRatio_H
        text_width: 1
        tag: ""
        para_name: "m_nPCLanguage"
        box.model: [("简体中文"),("English"),("Español"),("Português"),"Deutsch","Français","Polski"]
        onActive: {
            show_qml("qrc:/Dialog/LanguageDialog.qml", m_dialog)
        }
    }



    Text {
        x:25*dShowRatio_W
        y:180*dShowRatio_H
        width: 100*dShowRatio_W
        height: 30*dShowRatio_H
//        font.pixelSize: 16
        font.pointSize: 12*dShowRatio_Min
        font.family: localFont.name
        font.bold:true
        color: "#80BAFF"
        text: qsTr("相机参数")
        verticalAlignment: Text.AlignVCenter
    }
    // 曝光
    JSlider {
        x: 170*dShowRatio_W
        y: 200*dShowRatio_H
        width: 400*dShowRatio_W
        height: 50*dShowRatio_H
        tag: qsTr("曝光")
        para_name: "m_nExposure"
        max_value: 1000
        min_value: 0
        offset_value: 0
        decimal:0
        //ctrlColor: "#ed99ff"
        disablefresh:0
        default_value:-1
    }


    // 对比度
    JSlider {
        x: 170*dShowRatio_W
        y: 260*dShowRatio_H
        width: 400*dShowRatio_W
        height: 50*dShowRatio_H
        tag: qsTr("对比度")
        para_name: "m_nContrast"
        max_value: 100
        min_value: 0

        decimal:0
        //ctrlColor: "#ed99ff"
        disablefresh:0
        default_value:-1
    }

    // 亮度
    JSlider {
        x: 170*dShowRatio_W
        y: 320*dShowRatio_H
        width: 400*dShowRatio_W
        height: 50*dShowRatio_H
        tag: qsTr("亮度")
        para_name: "m_nBrightness"
        max_value: 100
        min_value: 0
        offset_value: -50
        decimal:0
        //ctrlColor: "#ed99ff"
        disablefresh:0
        default_value:-1
    }

    Text {
        x:25*dShowRatio_W
        y:410*dShowRatio_H
        width: 100*dShowRatio_W
        height: 30*dShowRatio_H
//        font.pixelSize: 16
        font.pointSize: 12*dShowRatio_Min
        font.family: localFont.name
        font.bold:true
        color: "#80BAFF"
        text: qsTr("视觉标定文件")
        verticalAlignment: Text.AlignVCenter
        visible: false
    }

    JButton_Text {
        x: 420*dShowRatio_W
        y: 430*dShowRatio_H
        width: 240*dShowRatio_W
        height: 30*dShowRatio_H
        radius: 2
        font_pSize: 16*dShowRatio_Min
        btn_text: qsTr("读取视觉数据")
        visible: false
        onClick: {
            cpp_tool.send_cmd("communicate_mge","getVisionFileFromArm")
            cpp_para.set_para("m_nOnlyReadVisionFile","1")//跟进度条处理相关，如果只读视觉文件，进度条也要走到100%

        }
    }

    JSlider{
        id:visionoffsetx
        width: 290*dShowRatio_W
        height: 50*dShowRatio_H
        x:25*dShowRatio_W
        y:380*dShowRatio_H
        fontsize:12*dShowRatio_Min
        tag: qsTr("视觉横向偏移mm")
        para_name: "m_dVisionOffsetX"
        max_value: 4.0
        min_value: 0.0
        offset_value: -2.0
        decimal:1
        onMove: {
            cpp_tool.send_cmd("CadMgr2D","update")
        }
    }

    JSlider{
        id:visionoffsety
        width: 290*dShowRatio_W
        height: 50*dShowRatio_H
//        x:25*dShowRatio_W+parent.width*0.45
        anchors.left: visionoffsetx.right
        anchors.leftMargin: 40*dShowRatio_W
        y:380*dShowRatio_H
        fontsize:12*dShowRatio_Min
        tag: qsTr("视觉纵向偏移mm")
        para_name: "m_dVisionOffsetY"
        max_value: 4.0
        min_value: 0.0
        offset_value: -2.0
        decimal:1
        onMove: {
            cpp_tool.send_cmd("CadMgr2D","update")
//            cpp_tool.send_cmd("param_mge","Qml##VisionOffsetY##"+cur_value)
        }
    }

    Text {
        x:25*dShowRatio_W
        y:440*dShowRatio_H//500*dShowRatio_H
        width: 100*dShowRatio_W
        height: 30*dShowRatio_H
//        font.pixelSize: 16
        font.pointSize: 12*dShowRatio_Min
        font.family: localFont.name
        font.bold:true
        color: "#80BAFF"
        text: qsTr("其他参数")
        verticalAlignment: Text.AlignVCenter
    }
    JCheckBox {
        x: 25*dShowRatio_W
        y: 485*dShowRatio_H
        width: parent.width*0.8//-x //322*dShowRatio_W
        height: 30*dShowRatio_H
        tag: qsTr("启用图层参数独立")
        para_name: "m_nUseLayerSelfParam"

    }
    JCheckBox {
        x: 25*dShowRatio_W
        y: 525*dShowRatio_H
        width: parent.width*0.8//parent.width-x //450*dShowRatio_W
        height: 30*dShowRatio_H
        tag: qsTr("导入图清空CAD")
        para_name: "m_nImportClear"

    }
    JCheckBox {
        x: 25*dShowRatio_W
        y: 580*dShowRatio_H
        width: parent.width*0.9//parent.width-xlen
        height: 30*dShowRatio_H
        tag: qsTr("启用只读写平台配置参数")
        para_name: "m_nUseSingleGlobal"

    }



    JText{
        id:tpcip
        x: 10*dShowRatio_W
        y: 630*dShowRatio_H
        height: 30*dShowRatio_H
        tag: qsTr("PC-IP:")
        tag_width: 50*dShowRatio_W
//        text_size: 14
        width: 150*dShowRatio_W
        para_name: "m_sPCTcpIP"

    }

    JInput_Suffix {
        id:tpcip_4
        anchors.left: tpcip.right
        anchors.leftMargin: 5*dShowRatio_Min
//        x: 150*dShowRatio_W
        y: 630*dShowRatio_H
        height: 30*dShowRatio_H
//        tfontsize: 14
        width: 250*dShowRatio_Min
        tag: qsTr("PC-IP_4:")
        suffix: ""
        para_name: "m_sPCTcpIP_4"
        onText_changed: {
            var value = parseInt(tpcip_4.textInput.text)
            if(value>255){
                value =254
            }
            else if(value<2){
                value=2
            }
            else if(value<=254 && value>=2){

            }
            else{
                value =123
            }

            tpcip_4.textInput.text=value
            cpp_para.set_para("m_sPCTcpIP_4",value)
            var sIP_3 = radioTerminalIP.value===0? 0:10
            var pcip = "192.168."+sIP_3+"."+tpcip_4.textInput.text
            tpcip.value=pcip
            cpp_para.set_para("m_sPCTcpIP",pcip)
        }
    }

    JButton_Text {
        id:tconfirmip
        anchors.left: tpcip_4.right
        anchors.leftMargin: -40
        anchors.top: tpcip.top
        width: 120*dShowRatio_W
        height: 30*dShowRatio_H
        radius: 2
        btn_text: qsTr("确认IP")
        font_pSize:16*dShowRatio_W
        onClick: {
            var sIP_3 = radioTerminalIP.value===0? 0:10
            var pcip = "192.168."+sIP_3+"."+tpcip_4.textInput.text
            tpcip.value=pcip
            cpp_para.set_para("m_sPCTcpIP",pcip)
//            cpp_tool.send_cmd("communicate_mge","Qml##ChangePCIP##"+pcip)
            cpp_tool.send_cmd("Tcp_FileTransfer","Qml##ChangePCIP##"+pcip)
        }
    }
    JButton_Text {
        anchors.left: tconfirmip.right
        anchors.leftMargin: 10
        anchors.top: tconfirmip.top
        width: 120*dShowRatio_W
        height: 30*dShowRatio_H
        radius: 2
        btn_text: qsTr("连接")
        font_pSize:16*dShowRatio_W
        onClick: {
            cpp_tool.send_cmd("ComTcpClient","Qml##connect")
        }
    }


    JText{
        id:tternimalip
        x: 10*dShowRatio_W
        y: 670*dShowRatio_H
        height: 30*dShowRatio_H
        tag: qsTr("Terminal-IP:")
        tag_width: 120*dShowRatio_Min
//        text_size: 14
        width: 170*dShowRatio_Min
        para_name: "m_sTerminalTcpIP"

    }


    Text {
        id:tip_3
        anchors.top: tternimalip.top
        anchors.left: tternimalip.right
        anchors.leftMargin: 50*dShowRatio_Min
        width: 50*dShowRatio_Min
        height: 30*dShowRatio_H
//        font.pixelSize: 16
        font.pointSize: 12*dShowRatio_Min
        font.family: localFont.name
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignLeft
        color: "black"
        text: qsTr("IP_3:")

    }
    JRadioButton{
        id:radioTerminalIP
        anchors.top: tip_3.top
        anchors.left: tip_3.right
        anchors.leftMargin: 20*dShowRatio_Min
        width:200*dShowRatio_W
        height:80*dShowRatio_H
        cell_width: 100*dShowRatio_Min
        cell_height: 50*dShowRatio_Min
        tspace: 20*dShowRatio_Min
        text_size: 16*dShowRatio_Min
        bk_color: "#00000000"
        radio_border_color:"gray"
        radio_sel_color: "black"
        para_name: "m_nTerminalIPType"
        models: [("0"),("10")]
        onClick: {
            var sterminalIP_3 = radioTerminalIP.value===0? 0:10
            var ternimalip="192.168."+sterminalIP_3+".11"
            tternimalip.value = ternimalip
            cpp_para.set_para("m_sTerminalTcpIP",ternimalip)

            var pcip="192.168."+sterminalIP_3+"."+tpcip_4.textInput.text
            tpcip.value = pcip
            cpp_para.set_para("m_sPCTcpIP",pcip)

        }

    }

    JButton_Text {
        id:trestore
        x: 25*dShowRatio_W
        y: 720*dShowRatio_H
        width: 290*dShowRatio_W
        height: 30*dShowRatio_H
        radius: 2
        font_pSize: 16*dShowRatio_Min
        btn_text: qsTr("恢复出厂配置")
        onClick: {
            add_qml("qrc:/Dialog/RestorefactorySetting.qml",m_front)
        }
    }

    Component.onCompleted: {
        var bConnect = parseInt(cpp_para.try_get_para("m_nConnectStd","0"))===1
        freshbtnstd(bConnect)

        var slist = tternimalip.value.split(".")
        var index = slist[2]==="0"? 0:1
        radioTerminalIP.update_ui(index)
    }
    Connections{
        target: cpp_signal
        onQml_fresh_parameter:{
            var bConnect = parseInt(cpp_para.try_get_para("m_nConnectStd","0"))===1
            freshbtnstd(bConnect)

            if(radioTerminalIP.para_name != ""){
                var tvalue = parseInt(cpp_para.try_get_para(radioTerminalIP.para_name,"0"))
                radioTerminalIP.update_ui(tvalue)
            }
            var slist =tpcip.value.split(".")
            tpcip_4.textInput.text=slist[3]
        }
    }
    function freshbtnstd(isEnable) {
        tgetupd.visible = isEnable
        tupdate.visible = isEnable
        trestore.visible = isEnable
    }
}
