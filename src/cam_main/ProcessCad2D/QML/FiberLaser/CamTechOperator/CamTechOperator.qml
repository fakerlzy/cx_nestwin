import QtQuick 2.0

import JHQML 1.0
import "../CamTechOperator"

Rectangle
{
    id:techOperate

    property var colorR: 55
    property var colorG: 55
    property var colorB: 55
    property var bkColor: Qt.rgba(colorR/255, colorG/255, colorB/255, 1)

    color: bkColor


    CamOperateEdit
    {
        id: editRect

        anchors.left: parent.left
        anchors.top: parent.top
        width: parent.width * 2 / 16
        height: parent.height

        color: parent.color
    }


    CamOperateDraw//绘图
    {
        id: drawRect

        anchors.left: editRect.right
        anchors.leftMargin: 8
        anchors.top: editRect.top
        width: parent.width * 4 / 16
        height: parent.height

        color: parent.color
    }

    CamOperateTech//工艺
    {
        id: techRect

        anchors.left: drawRect.right
        anchors.leftMargin: 8
        anchors.top: drawRect.top
        width: parent.width * 5 / 16
        height: parent.height

        color: parent.color
    }

    CamOperatePath//路径
    {
        id: pathRect

        anchors.left: techRect.right
        anchors.leftMargin: 8
        anchors.top: techRect.top
        width: parent.width / 16
        height: parent.height

        color: parent.color
    }

    CamOperateTool//工具设置
    {
        id: toolRect

        anchors.left: pathRect.right
        anchors.leftMargin: 8
        anchors.top: pathRect.top
        width: parent.width - parent.width * 11 / 16 - 4 * 8
        height: parent.height

        color: parent.color
    }

//    CamOperateOther//其他
//    {
//        id: otherRect

//        anchors.left: pathRect.right
//        anchors.leftMargin: 8
//        anchors.top: pathRect.top
//        width: parent.width - parent.width * 11 / 15 - 4 * 8
//        height: parent.height

//        color: parent.color
//    }


    Connections{
        target: cpp_signal
        onQml_edit_text:{
            Qt.createComponent("qrc:/ProcessCad2D/FiberLaser/CamTechOperator/Draw/Text.qml").createObject(m_front)
        }
        onQml_edit_text_tmp:{
            Qt.createComponent("qrc:/ProcessCad2D/FiberLaser/CamTechOperator/Draw/Text_tmp.qml").createObject(m_front)
        }
        onQml_enable_cad_viewtype:{
            cpp_main.send_cmd("ProcessCad2D", "Qml##mouse##2");//移动画布
        }
        onOpen_file_input_page:{
            cpp_tool.send_cmd("ProcessCad2D","Qml##open_watch##2")
            Qt.createComponent("qrc:/FileMgeCad2D/FiberLaser/CamInfo/WatchModules/WatchModules_FileList.qml").createObject(m_front);

        }
    }
}
