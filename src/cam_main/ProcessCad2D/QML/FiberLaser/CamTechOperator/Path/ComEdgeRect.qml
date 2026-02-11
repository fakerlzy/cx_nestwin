import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Popup
{
    id: popWindow

    implicitWidth: 480
    implicitHeight: 500
    x: (parent.width-width)*0.5
    y: (parent.height-height)*0.5
    visible: true
    modal: true
    closePolicy: Popup.NoAutoClose

    background: Rectangle//背景层
    {
        anchors.fill: parent
        color: "#373737"
        border.color: "#808080"
        border.width: 1

        //标题栏
        Rectangle
        {
            id: title
            x: 1
            y: 1
            width: parent.width - 2
            height: 35
            color: "#272727"

            Text
            {
                id: titleText
                text: qsTr("共边")
                color: "#FFFFFF"
                font.family: localFont.name
                font.pixelSize: 16
                font.bold: true

                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignLeft
                anchors.fill: parent
                anchors.leftMargin: 5
            }

            MouseArea
            {
                //hoverEnabled: true
                focus: true
                anchors.fill: parent
                property point clickPos: "0,0"

                onPressed:
                {
                    clickPos  = Qt.point(mouse.x,mouse.y)
                    popWindow.forceActiveFocus()
                }
                onPositionChanged: {
                    // 计算新位置
                    var delta = Qt.point(mouse.x-clickPos.x, mouse.y-clickPos.y)
                    popWindow.x += delta.x
                    popWindow.y += delta.y
                }

                onWheel: {

                }
            }
        }

        Text
        {
            id:textDescribe

            anchors.left: title.left
            anchors.leftMargin: 15
            anchors.top: title.bottom
            width: parent.width
            height: 30

            font.pixelSize: 14
            font.family: localFont.name

            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignLeft

            color: "#FFFFFF"
            text: qsTr("对矩形阵列进行共边，以提升切割效率")
        }

        CamSpaceLine
        {
            id: lineSpace
            anchors.left: textDescribe.left
            anchors.top: textDescribe.bottom
            width: parent.width
            height: 2
        }


        JRadioButton{
            x:26
            y:87
            width:334
            height:175
            cell_width: 150
            cell_height: 50
            tspace: 20
            text_size: 16
            bk_color: "#00000000"
            tag_color: "white"
            radio_border_color:"lightgray"
            radio_sel_color: "white"
            para_name: "m_nComEdgeType"
            models: [qsTr("横平竖直"),qsTr("外框最先"),qsTr("外框最后"),qsTr("逐个蛇形"),qsTr("逐个阶梯形")]
            onClick: {
                var ttype = cpp_para.try_get_para("m_nComEdgeType","0")
                ttype = parseInt(ttype)
                if(ttype===0 || ttype===1 || ttype===2){
                    tCutOverTitle.visible = false
                    tCutOverLen.visible = false
                }else{
                    tCutOverTitle.visible = true
                    tCutOverLen.visible = true
                }

            }
        }

        JCheckBox {
            id:tCutOverTitle
            x: 33
            y: 247
            width: 121
            height: 30
            tag_color: "white"
            tag: qsTr("启用过切")
            para_name: "m_nCoEdgeUseCutOver"
            Component.onCompleted: {
                var ttype = cpp_para.try_get_para("m_nComEdgeType","0")
                ttype = parseInt(ttype)
                if(ttype===0 || ttype===1 || ttype===2){
                    tCutOverTitle.visible = false
                    tCutOverLen.visible = false
                }else{
                    tCutOverTitle.visible = true
                    tCutOverLen.visible = true
                }

            }
        }

        JInput_Suffix {
            id:tCutOverLen
            x: 148
            y: 242
            height: 40
            width: 168
            tag_width: 5
            name_color: "white"
            value_color: "white"
            input_board_color: "white"
            tag: (":")
            suffix: "mm"
            para_name: "m_dCoEdgeCutOverLen"
            Component.onCompleted: {
                var ttype = cpp_para.try_get_para("m_nComEdgeType","0")
                ttype = parseInt(ttype)
                if(ttype===0 || ttype===1 || ttype===2){
                    tCutOverTitle.visible = false
                    tCutOverLen.visible = false
                }else{
                    tCutOverTitle.visible = true
                    tCutOverLen.visible = true
                }

            }
        }


        PSegLine {
            x:26
            y:293
            width: 400
            height: 10
            tag_color: "white"
            line_color: "white"
            tag: qsTr("起始位置")
        }

        JRadioButton{
            x:26
            y:330
            width:247
            height:122
            cell_width: 100
            cell_height: 50
            tspace: 20
            text_size: 16
            bk_color: "#00000000"
            tag_color: "white"
            radio_border_color:"lightgray"
            radio_sel_color: "white"
            para_name: "m_nComEdgeStartPos"
            models: [qsTr("左上"),qsTr("右上"),qsTr("左下"),qsTr("右下")]
            onClick: {
                var start_pos = cpp_para.try_get_para("m_nComEdgeStartPos","0")
                start_pos = parseInt(start_pos)

            }
        }



        //确定取消区域
        CamButton_Normal
        {
            id: btnOk

            width: 54
            height: 36
            anchors.right: btnCancel.left
            anchors.rightMargin: 8
            anchors.top: btnCancel.top
            anchors.bottomMargin: 6

            strText: qsTr("确定")

            onBtnClicked:
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##coedge##rect")
                popWindow.close()
            }
        }

        CamButton_Normal
        {
            id: btnCancel

            width: 54
            height: 36
            anchors.right: parent.right
            anchors.rightMargin: 6
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 6

            strText: qsTr("取消")

            onBtnClicked:
            {
                popWindow.close()
            }
        }
    }

}
