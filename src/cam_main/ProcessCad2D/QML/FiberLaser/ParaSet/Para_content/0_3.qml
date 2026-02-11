import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Page {
    property string appendfix: "0"
    property var viewwidth: 0
    width: parent.width
    height: parent.height



    JButton_Text{
        x:41*dShowRatio_W
        y:15*dShowRatio_H
        width: 200*dShowRatio_W
        height: 30*dShowRatio_H
        btn_text: qsTr("选择路径")
        font_pSize:16*dShowRatio_Min
        radius: 1
        onClick: {
            cpp_tool.send_cmd("craftexpress","Qml##set_importPath")
        }
    }
    JText_WordWrap{
        x: 41*dShowRatio_W
        y: 45*dShowRatio_H
        width: parent.width//550*dShowRatio_W
        height: 30*dShowRatio_H
        tag_width:0
        text_size:16*dShowRatio_Min
//        tag: qsTr(" ")
        para_name: "m_strUpdatePath"
        value_align: "left"
    }

    JButton_Text{
        id:tupdate
        x:41*dShowRatio_W
        y:110*dShowRatio_H
        width: 270*dShowRatio_W
        height: 30*dShowRatio_H
        btn_text: qsTr("升级终端")
        font_pSize:16*dShowRatio_Min
        radius: 1
        onClick: {
            show_qml("qrc:/Dialog/UpdateDialog.qml", m_dialog)

        }
    }

    JButton_Text{
        id:tgetupd
        x:41*dShowRatio_W
        y:164*dShowRatio_H
        width: 270*dShowRatio_W
        height: 30*dShowRatio_H
        btn_text: qsTr("导出终端程序")
        font_pSize:16*dShowRatio_Min
        radius: 1
        onClick: {
            cpp_tool.send_cmd("craftexpress","Qml##get_YSLaser")
        }
    }


    JButton_Text {
        id:tWriteVision
        x: 41*dShowRatio_W
        y: 286*dShowRatio_H
        width: 270*dShowRatio_W
        height: 30*dShowRatio_H
        radius: 2
        btn_text: qsTr("保存视觉数据")
        font_pSize:16*dShowRatio_Min
        onClick: {
            cpp_tool.send_cmd("communicate_mge","tranVisionFileToArm")
        }
    }
    JButton_Text {
        id:tReadVision
        x: 41*dShowRatio_W
        y: 350*dShowRatio_H
        width: 270*dShowRatio_W
        height: 30*dShowRatio_H
        radius: 2
        btn_text: qsTr("读取视觉数据")
        font_pSize:16*dShowRatio_Min
        onClick: {
            cpp_tool.send_cmd("communicate_mge","getVisionFileFromArm")
            cpp_para.set_para("m_nOnlyReadVisionFile","1")//跟进度条处理相关，如果只读视觉文件，进度条也要走到100%
        }
    }

    JButton_Text {
        id:reset
        x: 41*dShowRatio_W
        y: 450*dShowRatio_H
        width: 270*dShowRatio_W
        height: 30*dShowRatio_H
        radius: 2
        btn_text: qsTr("保存出厂配置")
        font_pSize:16*dShowRatio_Min
        onClick: {
            param_mge.tranRestoreSettingsToArm()
            freshbtnstd(false)
        }
    }
    Component.onCompleted: {
        var bConnect = parseInt(cpp_para.try_get_para("m_nConnectStd","0"))===1
        freshbtnstd(bConnect)
    }
    Connections {
        target: cpp_signal
        onUpdate_machine_para_trans_progress:{
            if(value===1.0){
                freshbtnstd(true)
            }
        }
        onQml_fresh_parameter:{
            var bConnect = parseInt(cpp_para.try_get_para("m_nConnectStd","0"))===1
            freshbtnstd(bConnect)
        }
    }
    function freshbtnstd(isEnable) {
        tgetupd.visible = isEnable
        tupdate.visible = isEnable
        tWriteVision.visible = isEnable
        tReadVision.visible = isEnable
         reset.visible = isEnable
    }

}
