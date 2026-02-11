import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0


Popup
{
    id: popWindow

    implicitWidth: 450
    implicitHeight: 480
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
                text: qsTr("矩形阵列")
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
            text: qsTr("本功能根据给定的行数、列数和偏移量进行快速复制")
        }

        CamSpaceLine
        {
            id: lineSpace
            anchors.left: textDescribe.left
            anchors.top: textDescribe.bottom
            width: parent.width
            height: 2
        }

        PSegLine {
            x:10
            y:80
            width: parent.width
            height: 10
            line_color: "white"
            tag_color: "white"
            tag: qsTr("板材大小")
        }


        JInput_Suffix {
            x: 10
            y: 100
            height: 30
            width: 230
            tag: qsTr("板材宽度：")
            suffix: "mm"
            name_color: "white"
            value_color: "white"
            input_board_color: "white"
            para_name: "m_dPanelWidth"
            enable_value_lmt: 1
            max_value_lmt: 2000
            min_value_lmt: 1
        }

        JInput_Suffix {
            x: 227
            y: 100
            height: 30
            width: 233
            tag: qsTr("板材长度：")
            suffix: "mm"
            name_color: "white"
            value_color: "white"
            input_board_color: "white"
            para_name: "m_dPanelHeight"
            enable_value_lmt: 1
            max_value_lmt: 5000
            min_value_lmt: 1
        }


        PSegLine {
            x:10
            y:150
            width: parent.width
            height: 10
            line_color: "white"
            tag_color: "white"
            tag: qsTr("排样参数")
        }



        JInput_Suffix {
            id: row_size
            x: 12
            y: 194
            height: 30
            width: 228
            tag: qsTr("零件间距")
            suffix: "mm"
            para_name: "m_dPieceSpace"
            name_color: "white"
            value_color: "white"
            input_board_color: "white"
            enable_value_lmt: 1
            max_value_lmt: 1000
            min_value_lmt: 1

        }
        JInput_Suffix {
            id:column_size
            x: 237
            y: 194
            height: 30
            width: 223
            tag: qsTr("板材留边")
            suffix: "mm"
            para_name: "m_dPanelEdgeSize"
            name_color: "white"
            value_color: "white"
            input_board_color: "white"
            enable_value_lmt: 1
            max_value_lmt: 1000
            min_value_lmt: 1
        }


        JCheckBox {
            x: 11
            y: 262
            width: 200
            height: 30
            tag: qsTr("自动组合")
            para_name: "m_nArrayAutoGroup"
            visible: false

        }

        JCheckBox {
            x: 311
            y: 263
            width: 200
            height: 30
            tag: qsTr("禁止旋转")
            para_name: "m_nArrayDisableRotate"
            visible: false
        }


        JCheckBox {
            x: 11
            y: 347
            width: 200
            height: 30
            tag: qsTr("完成后删除原图")
            tag_color: "white"
            para_name: "m_nArrayDelSrcCurve"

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
                cpp_tool.send_cmd("ProcessCad2D","Qml##make_array##full")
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
