import QtQuick 2.9
import QtQuick.Controls 2.2
import QtQuick.Window 2.2
import JHQML 1.0

Page {
    id: pageRoot
    property string appendfix: "0"
    property var viewwidth: 0
    width: 500*dShowRatio_W
    height: parent.height
    focus: true

    property bool show_roller_para: 1===parseInt(cpp_para.try_get_para("m_nUseAxisW","0"))

    // 清除输入框焦点的函数
    function clearInputFocus() {
        console.log("clearInputFocus called")
        var window = Window.window
        if (window && window.activeFocusItem) {
            console.log("Current focus item: " + window.activeFocusItem)
            window.activeFocusItem.focus = false
        }
        Qt.inputMethod.hide()
        pageRoot.forceActiveFocus()
    }

    Text {
        x:30
        y:30
        width: 100
        height: 30
//        font.pixelSize: 16
        font.pointSize: 12
        font.family: localFont.name
        font.bold:true
        color: "#96c8ff"
        text: qsTr("机床尺寸")

    }
    JInput_Suffix {
        x: 0
        y: 72
        height: 40
//        tfontsize: 23
        width: 289
        tag: qsTr("X轴幅面")
        suffix: "mm"
        para_name: "m_dPage_Mach0_0"
        enable_value_lmt: 1
        min_value_lmt: 1
        max_value_lmt: 100000

    }

    JInput_Suffix {
        x: 0
        y: 118
        height: 40
//        tfontsize: 23
        width: 289
        tag: qsTr("Y轴幅面")
        suffix: "mm"
        para_name: "m_dPage_Mach0_1"
        enable_value_lmt: 1
        min_value_lmt: 1
        max_value_lmt: 100000

    }

    JInput_Suffix {
        x: 0
        y: 168
        height: 40
//        tfontsize: 23
        width: 289
        tag: qsTr("Z轴幅面")
        suffix: "mm"
        para_name: "m_dPage_Mach0_2"
        visible: false
    }

    JInput_Suffix {
        x: 300
        y: 168
        height: 40
//        tfontsize: 23
        width: 289
        tag: qsTr("物料直径")
        suffix: "mm"
        para_name: "m_dMaterialDiameter"
        visible: show_roller_para
    }

    JCheckBox {
        x: 25
        y: 217
        width: 540// parent.width
        height: 30
        tag: qsTr("开机不自动回原点")
        para_name: "m_nNoAutoHome"
        visible: false
    }

    JCheckBox {
        id:tuseAxisW
        x: 25
        y: 264
        width: parent.width-x
        height: 30
        tag: qsTr("启用旋转轴")
        para_name: "m_nUseAxisW"
        visible: false
        onClick: {
            show_roller_para = checked
            param_mge.refresh_para()
            if(!checked){
                param_mge.tranFileToArm()
            }
        }

    }



    Text {
        x:30
        y:304
        width: 180
        height: 30
//        font.pixelSize: 16
        font.pointSize: 12
        font.family: localFont.name
        font.bold:true
        color: "#96c8ff"
        text: qsTr("机器原点")

    }


    JRadioButton{
        id:origin
        x:145
        y:344
        width:100
        height:100
        cell_width: 50
        cell_height: 50
        tspace: 20
        text_size: 16
        bk_color: "#00000000"
        radio_border_color:"gray"
        radio_sel_color: "black"
        para_name: "m_nCO2Origin"
        models: [(""),(""),(""),("")]
        onClick: {
            cpp_tool.send_cmd("ProcessCad2D","Qml##init_cad_para##"+tIndex)
        }
    }

    JCheckBox {
        x: 43
        y: 626
        width: 540//parent.width-xlen
        height: 30
        tag: qsTr("启用图层参数独立")
        para_name: "m_nUseLayerSelfParam"
        visible: false
    }


    Text {
        x:30
        y:226
        width: 100
        height: 30
//        font.pixelSize: 16
        font.pointSize: 12
        font.family: localFont.name
        font.bold:true
        color: "#96c8ff"
        text: qsTr("语言")

    }
    JComboBox_Text {
        x: 22
        y: 262
        width: 282
        height: 35
        text_width: 1
        tag: ""
        para_name: "m_nPCLanguage"
        box.model: [("简体中文"),("English"),("Español"),("Português"),"Deutsch","Français","Polski"]
        onActive: {
            show_qml("qrc:/Dialog/LanguageDialog.qml", m_dialog)
        }
    }

    Text {
        x:30
        y:443
        width: 100
        height: 30
//        font.pixelSize: 16
        font.pointSize: 12
        font.family: localFont.name
        font.bold:true
        color: "#9AC6FF"
        text: qsTr("画布网格")

    }

    JRadioButton{
        x:43
        y:479
        width:500
        height:30
        cell_width: 150
        cell_height: 30
        text_size: 16
        //tag: qsTr("画布网格:")
        para_name: "m_nShowGrid"
        models: [qsTr("完全网格"),qsTr("部分网格"),qsTr("无网格")]
        onClick: {
            cpp_tool.send_cmd("ProcessCad2D","Qml##init_cad_para##"+tIndex)
        }
    }


    Text {
        x:30
        y:530
        width: 100
        height: 30
//        font.pixelSize: 16
        font.pointSize: 12
        font.bold:true
        color: "#9AC6FF"
        font.family: localFont.name
        text: qsTr("单位")

    }

    JRadioButton{
        x:43
        y:558
        width:450
        height:30
        cell_width: 150
        cell_height: 30
        text_size: 16
        para_name: "m_nUnitType"
        models: [qsTr("mm")]//,qsTr("inch")]
    }

    JCheckBox {
        x: 343
        y: 558
        width: 200//parent.width-xlen
        height: 30
        tag: qsTr("隐藏刻度尺")
        para_name: "m_nHideRuler"
    }

    Component.onCompleted: {

    }

    Connections{
        target: cpp_signal
        onQml_fresh_parameter:{
            if(radioTerminalIP.para_name != ""){
                var tvalue = parseInt(cpp_para.try_get_para(radioTerminalIP.para_name,"0"))
                radioTerminalIP.update_ui(tvalue)
            }
            var slist =tpcip.value.split(".")
            tpcip_4.textInput.text=slist[3]
        }

    }

    // 覆盖层 - 点击任意位置让输入框失去焦点
    MouseArea {
        anchors.fill: parent
        propagateComposedEvents: true
        onPressed: {
            console.log("Overlay MouseArea pressed")
            pageRoot.clearInputFocus()
            mouse.accepted = false
        }
    }

}
