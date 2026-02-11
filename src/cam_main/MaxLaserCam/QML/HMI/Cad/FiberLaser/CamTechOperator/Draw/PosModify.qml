import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Popup
{
    id: popWindow

    implicitWidth: 480
    implicitHeight: 36*4 + 250
    x: (parent.width-width)*0.5
    y: (parent.height-height)*0.5

    visible: true
    modal: true

    closePolicy: Popup.NoAutoClose

    property var mwidth
    property var mheight
    property var mcenx
    property var mceny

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
                text: qsTr("修改位置")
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
            width: parent.width - 15 * 2
            height: 30

            font.pixelSize: 14
            font.family: localFont.name

            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignLeft

            color: "#FFFFFF"
            text: qsTr("该功能用于修改选中图形的位置,单位mm")
        }

        CamSpaceLine
        {
            id: lineSpace
            anchors.left: textDescribe.left
            anchors.top: textDescribe.bottom
            width: textDescribe.width
            height: 2
        }

        Rectangle
        {
            id: rectSize
            anchors.left: lineSpace.left
            anchors.right: lineSpace.right
            anchors.top: lineSpace.bottom
            anchors.bottom: btnOk.top
            anchors.topMargin: 12
            anchors.leftMargin: 40
            anchors.rightMargin: 40
            color: "#373737"


            CamEdit_NumLine
            {
                id: editWidth
                anchors.left: parent.left
                anchors.top: parent.top
                width: (parent.width - 80) / 2 + 40
                height: 24
                input.enabled: false
                tag_color: "gray"
                strDescribe: qsTr("图形当前尺寸W:")

            }
            CamEdit_NumLine
            {
                id: editHeight
                anchors.left: editWidth.right
                anchors.leftMargin: 54
                anchors.top: editWidth.top
                width: (parent.width - 80) / 2 - 44
                height: 24
                input.enabled: false
                tag_color: "gray"
                strDescribe: qsTr("H:")

            }

            CamEdit_NumLine
            {
                id: editCurX
                anchors.left: editWidth.left
                anchors.top: editWidth.bottom
                anchors.topMargin: 12
                width: (parent.width - 80) / 2 + 40
                height: 24
                input.enabled: false
                tag_color: "gray"
                strDescribe: qsTr("图形当前位置X:")
            }
            CamEdit_NumLine
            {
                id: editCurY
                anchors.left: editCurX.right
                anchors.leftMargin: 54
                anchors.top: editCurX.top
                width: (parent.width - 80) / 2 - 44
                height: 24
                input.enabled: false
                tag_color: "gray"
                strDescribe: qsTr("Y:")
            }

            CamEdit_NumLine
            {
                id: editNewX
                anchors.left: parent.left
                anchors.top: editCurX.bottom
                anchors.topMargin: 12
                width: (parent.width - 80) / 2 + 40
                height: 24

                strDescribe: qsTr("请输入新位置X:")
            }
            CamEdit_NumLine
            {
                id: editNewY
                anchors.left: editNewX.right
                anchors.leftMargin: 54
                anchors.top: editNewX.top
                width: (parent.width - 80) / 2 - 44
                height: 24

                strDescribe: qsTr("Y:")
            }


            Text
            {
                id: textCenter
                anchors.left: editNewX.left
                anchors.top: editNewX.bottom
                anchors.topMargin: 12
                width: 48
                height: 24

                verticalAlignment: Text.AlignVCenter

                font.pixelSize: 14
                font.family: "黑体"
                color: "#FFFFFF"

                text: qsTr("快捷移动")
            }

            Rectangle
            {
                anchors.left: textCenter.left
                width: parent.width - 30
                anchors.top: textCenter.bottom
                anchors.topMargin: 6
                height: 110
                color: "#373737"
                border.color: "#BBBBBB"
                border.width: 1

                JRadioButton{
                    x:15
                    y:5
                    width:360
                    height:210
                    cell_width: 120
                    cell_height: 40
                    tspace: 20
                    text_size: 16

                    bk_color: "#00000000"
                    tag_color: "white"
                    radio_border_color:"lightgray"
                    radio_sel_color: "white"
                    //para_name: "m_nMoveDestPos"
                    models: [qsTr("左上"),qsTr("上"),qsTr("右上"),qsTr("左"),qsTr("中"),qsTr("右"),qsTr("左下"),qsTr("下"),qsTr("右下")]
                    onClick: {
                        var tIndex = grid.currentIndex
                        cpp_tool.send_cmd("ProcessCad2D","Qml##set_qml_new_pos##"+tIndex)
                    }
                }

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
                cpp_tool.send_cmd("ProcessCad2D","Qml##set_new_pos##"+editNewX.input.text+"##"+editNewY.input.text)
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
    Component.onCompleted: {
        cpp_tool.send_cmd("ProcessCad2D","Qml##cal_sel_rect")
    }

    Connections{
        target: cpp_signal
        onSet_selectsize_by_cpp:{//(dWidth,dHeight,dCenX,dCenY,nfill)
            editWidth.input.text = dWidth.toFixed(3)
            editHeight.input.text = dHeight.toFixed(3)

            editCurX.input.text = dCenX.toFixed(3)
            editCurY.input.text = dCenY.toFixed(3)

            editNewX.input.text = dCenX.toFixed(3)
            editNewY.input.text = dCenY.toFixed(3)

            mcenx=dCenX
            mceny=dCenY

            mwidth=dWidth
            mheight=dHeight

        }
        onSet_new_pos_by_cpp:{
            editNewX.input.text = dCenX.toFixed(3)
            editNewY.input.text = dCenY.toFixed(3)
        }

    }
}
