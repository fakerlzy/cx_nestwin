import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Popup
{
    id: popWindow

    implicitWidth: 360
    implicitHeight: 160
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
                text: qsTr("手动倒角")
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
            text: qsTr("该功能实现手动点击拐角的顶点，生成单个圆弧过度")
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
            id: editChamferRadius

            anchors.left: lineSpace.left
            anchors.leftMargin: 15
            anchors.right: lineSpace.right
            anchors.rightMargin: 15
            anchors.top: lineSpace.bottom
            anchors.topMargin: 10
            height: 30
            para_name: "m_dRectArcRadius"
            strDescribe: qsTr("倒角半径(mm):")
            enable_value_lmt: 1
            min_value_lmt: 0.001
            max_value_lmt: 100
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
                var dRectArcRadius = cpp_tool.try_get_ini_para("m_dRectArcRadius","5")
                cpp_tool.send_cmd("ProcessCad2D","Qml##chamfer##manual_chamfer##" + dRectArcRadius)
                cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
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
                cpp_tool.send_cmd("ProcessCad2D","Qml##update_combo")
                popWindow.close()
            }
        }
    }

}
