import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Popup
{
    id: popWindow

    implicitWidth: 360
    implicitHeight: 180
    x: (parent.width-width)*0.5
    y: (parent.height-height)*0.5
    visible: true
    modal: true
    closePolicy: Popup.NoAutoClose
    focus: true  // 让Popup可以接收焦点

    background: Rectangle//背景层
    {
        id: backgroundRect
        anchors.fill: parent
        color: "#373737"
        border.color: "#808080"
        border.width: 1
        focus: true

        // 点击背景空白区域时让输入框失去焦点
        MouseArea {
            anchors.fill: parent
            propagateComposedEvents: true
            onPressed: {
                backgroundRect.forceActiveFocus()
                mouse.accepted = false
            }
        }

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
                text: qsTr("手动微连")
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
                    if(popWindow.x+delta.x >0 &&
                            popWindow.y+delta.y>0 &&
                            popWindow.x+delta.x+popWindow.width < popWindow.parent.width &&
                            popWindow.y+delta.y+popWindow.height < popWindow.parent.height){
                        popWindow.x += delta.x
                        popWindow.y += delta.y
                    }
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
            text: qsTr("手动添加微连")
        }

        CamSpaceLine
        {
            id: lineSpace
            anchors.left: textDescribe.left
            anchors.top: textDescribe.bottom
            width: parent.width - 15*2
            height: 2
        }

        CamEdit_NumLine
        {
            id: editMicroLen

            anchors.left: lineSpace.left
            anchors.leftMargin: 15
            anchors.right: lineSpace.right
            anchors.rightMargin: 15
            anchors.top: lineSpace.bottom
            anchors.topMargin: 10
            height: 30

            strDescribe: qsTr("微连长度:")
        }
        CamButton_Check
        {
            id: btnCornerMicro

            anchors.left: editMicroLen.left
            anchors.leftMargin: -6
            anchors.top: editMicroLen.bottom
            anchors.topMargin: 10
            width: parent.width - 30
            height: 24

            strText: qsTr("微连处添加引线")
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
                cpp_tool.send_cmd("FileMgeCad2D","Qml##micro_connect##manual_micro")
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
