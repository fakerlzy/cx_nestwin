import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Popup
{
    id: popWindow

    implicitWidth: 360
    implicitHeight: 300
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
                text: qsTr(" 一键起点")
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
            text: qsTr("该功能将图形起点修改至选择位置")
        }

        CamSpaceLine
        {
            id: lineSpace
            anchors.left: textDescribe.left
            anchors.top: textDescribe.bottom
            width: parent.width - 15 * 2
            height: 2
        }

        Text
        {
            id: textStart
            anchors.left: lineSpace.left
            anchors.top: lineSpace.bottom
            anchors.topMargin: 12
            width: 48
            height: 24

            verticalAlignment: Text.AlignVCenter

            font.pixelSize: 14
            font.family: "黑体"
            color: "#FFFFFF"

            text: qsTr("起点位置")
        }

        Rectangle
        {
            id: rectGroup

            anchors.left: lineSpace.left
            anchors.right: lineSpace.right
            anchors.top: textStart.bottom
            height: 108
            color: "#373737"
            border.color: "#BBBBBB"
            border.width: 1

            JRadioButton{
                anchors.fill: parent
                anchors.margins: 5
                anchors.rightMargin: -10
                anchors.leftMargin: 20
                anchors.topMargin: 13
                cell_width: (parent.width-15) / 3
                cell_height: 30
                tspace: 5
                text_size: 12

                bk_color: "#00000000"
                tag_color: "white"
                radio_border_color:"lightgray"
                radio_sel_color: "white"
                para_name: "m_nStartPosType"
                models: [("左上"),("上"),("右上"),("左"),("自动"),("右"),("左下"),("下"),("右下")]
            }

        }

        JCheckBox
        {
            id: checkSelect
            anchors.left: rectGroup.left
            anchors.top: rectGroup.bottom
            anchors.leftMargin: 2
            anchors.topMargin: 12
            tag_color: "white"

            width: 150
            height: 24
            para_name: "m_nAutoStartEnableSelDraw"
            tag: qsTr("仅作用于选中图形")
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
                cpp_tool.send_cmd("VisionCad2D","Qml##AutoStart##" + editRadius.strValue)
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
