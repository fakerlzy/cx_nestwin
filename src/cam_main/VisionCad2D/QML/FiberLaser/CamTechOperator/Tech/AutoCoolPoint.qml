import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Popup
{
    id: popWindow

    implicitWidth: 380
    implicitHeight: 210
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
                text: qsTr("冷却点设置")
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

            font.pixelSize: 13
            font.family: localFont.name

            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignLeft

            color: "#FFFFFF"
            text: qsTr("该功能根据指定的参数对图形添加冷却点")
        }

        CamSpaceLine
        {
            id: lineSpace
            anchors.left: textDescribe.left
            anchors.top: textDescribe.bottom
            width: parent.width - 15 * 2
            height: 2
        }

        CamEdit_NumLine
        {
            id: editMaxAngle

            anchors.left: lineSpace.left
            anchors.leftMargin: 15
            anchors.top: lineSpace.bottom
            anchors.topMargin: 8
            width: parent.width - 30 - 30
            height: 24
            para_name: "m_dCoolPtMaxAngle"
            strDescribe: qsTr("最大生效角度°:")
            enable_value_lmt: 1
            max_value_lmt: 180
            min_value_lmt: 0
        }

        CamButton_Check
        {
            id: checkCoolStart

            anchors.left: editMaxAngle.left
            anchors.top: editMaxAngle.bottom
            anchors.topMargin: 6
            anchors.leftMargin: -6
            width: parent.width - 30 - 30
            height: 24
            para_name: "m_nCoolPtStartPos"

            strText: qsTr("起点冷却")
        }
        CamButton_Check
        {
            id: checkCoolAngle

            anchors.left: checkCoolStart.left
            anchors.top: checkCoolStart.bottom
            anchors.topMargin: 6
            width: parent.width - 30 - 30
            height: 24
            para_name: "m_nCoolPtAnglePos"
            strText: qsTr("尖角冷却")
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
                cpp_tool.send_cmd("VisionCad2D","Qml##cool_point##auto_cool")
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
