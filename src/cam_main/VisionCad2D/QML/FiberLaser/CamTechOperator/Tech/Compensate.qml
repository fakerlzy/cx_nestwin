import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Popup
{
    id: popWindow

    implicitWidth: 380
    implicitHeight: 426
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
                text: qsTr("补偿")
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
            width: parent.width - 15*2
            height: 30

            font.pixelSize: 14
            font.family: localFont.name

            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignLeft

            color: "#FFFFFF"
            text: qsTr("割缝补偿")
        }

        CamSpaceLine
        {
            id: lineSpace
            anchors.left: textDescribe.left
            anchors.top: textDescribe.bottom
            width: parent.width - 15*2
            height: 2
        }

        Text
        {
            id: textCompensateParam
            anchors.left: lineSpace.left
            anchors.top: lineSpace.bottom
            anchors.topMargin: 6
            width: parent.width - 30
            height: 24

            verticalAlignment: Text.AlignVCenter

            font.pixelSize: 14
            font.family: "黑体"
            color: "#FFFFFF"

            text: qsTr("补偿参数")
        }
        Rectangle
        {
            id: rectCompensateParam

            anchors.left: textCompensateParam.left
            anchors.right: textCompensateParam.right
            anchors.top: textCompensateParam.bottom
            height: 96
            color: "#373737"

            border.width: 1
            border.color: "#808080"

            CamEdit_NumLine
            {
                id: editWidthIn

                anchors.left: parent.left
                anchors.leftMargin: 6
                anchors.top: parent.top
                anchors.topMargin: 6
                width: (parent.width - 30) / 2
                height: 24

                strDescribe: qsTr("内补宽度:")
            }

            CamEdit_NumLine
            {
                id: editWidthOut

                anchors.left: editWidthIn.left
                anchors.top: editWidthIn.bottom
                anchors.topMargin: 6
                width: (parent.width - 30) / 2
                height: 24

                strDescribe: qsTr("外补宽度:")
            }
            Text
            {
                id:textCorner

                anchors.left: editWidthOut.left
                anchors.top: editWidthOut.bottom
                anchors.topMargin: 6
                width: (parent.width - 30) / 2 / 3
                height: 24

                font.pixelSize: 14
                font.family: localFont.name

                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignLeft

                color: "#FFFFFF"
                text: qsTr("拐角类型:")
            }

            CamButton_Radio
            {
                id: radioAngle
                anchors.left: textCorner.right
                anchors.top: textCorner.top
                width: (parent.width - 30) / 2 / 3
                height: 24

                strText: qsTr("直角")
            }
            CamButton_Check
            {
                id: radioRound

                anchors.left: radioAngle.right
                anchors.top: radioAngle.top
                width: (parent.width - 30) / 2 / 3
                height: 24

                strText: qsTr("圆角")
            }

            Rectangle
            {
                id: rectWatch

                anchors.left: editWidthIn.right
                anchors.leftMargin: 15
                anchors.top: editWidthIn.top
                width: (parent.width - 30) / 2
                height: 84
            }
        }

        Text
        {
            id:textOption

            anchors.left: rectCompensateParam.left
            anchors.top: rectCompensateParam.bottom
            anchors.topMargin: 6
            width: parent.width - 15*2
            height: 30

            font.pixelSize: 14
            font.family: localFont.name

            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignLeft

            color: "#FFFFFF"
            text: qsTr("选项")
        }
        Rectangle
        {
            id: rectOption

            anchors.left: rectCompensateParam.left
            anchors.right: rectCompensateParam.right
            anchors.top: textOption.bottom
            height: 150
            color: "#373737"
            border.color: "#BBBBBB"
            border.width: 1

            CamButton_Radio
            {
                id: radioSame
                anchors.left: parent.left
                anchors.leftMargin: 1
                anchors.top: parent.top
                anchors.topMargin: 6
                width: (parent.width - 30) / 2
                height: 30

                strText: qsTr("内模内缩，外模外扩")
            }
            CamButton_Check
            {
                id: checkUnClose

                anchors.left: radioSame.right
                anchors.top: radioSame.top
                width: (parent.width - 30) / 2
                height: 24

                strText: qsTr("对不封闭图形进行补偿")
            }
            CamButton_Radio
            {
                id: radioAllIn
                anchors.left: radioSame.left
                anchors.top: radioSame.bottom
                anchors.topMargin: 6
                width: (parent.width - 30) / 2
                height: 30

                strText: qsTr("全部内缩")
            }
            CamButton_Check
            {
                id: checkSaveSrc

                anchors.left: radioAllIn.right
                anchors.top: radioAllIn.top
                width: (parent.width - 30) / 2
                height: 24

                strText: qsTr("同时保留原曲线和补偿")
            }
            CamButton_Radio
            {
                id: radioAllOut
                anchors.left: radioAllIn.left
                anchors.top: radioAllIn.bottom
                anchors.topMargin: 6
                width: (parent.width - 30) / 2
                height: 30

                strText: qsTr("全部外扩")
            }
            CamButton_Radio
            {
                id: radioDifferent
                anchors.left: radioAllOut.left
                anchors.top: radioAllOut.bottom
                anchors.topMargin: 6
                width: (parent.width - 30) / 2
                height: 30

                strText: qsTr("外模内缩，内模外扩")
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

            strText: "确定"

            onBtnClicked:
            {
                cpp_tool.send_cmd("VisionCad2D","Qml##chamfer##" + editRadius.strValue + "##1"/*popWindow*/ /*twatch_cad.name*/)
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

            strText: "取消"

            onBtnClicked:
            {
                popWindow.close()
            }
        }
    }

}
