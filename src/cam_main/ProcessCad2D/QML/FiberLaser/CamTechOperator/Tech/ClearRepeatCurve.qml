import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Popup
{
    id: popWindow

    implicitWidth: 360
    implicitHeight: 200
    x: (parent.width-width)*0.5
    y: (parent.height-height)*0.5
    visible: true
    modal: true
    closePolicy: Popup.NoAutoClose
    property int iClearRepeatTypeIndex: 0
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
                text: qsTr("去除重复线")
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
            text: qsTr("本功能根据指定精度，去除重复线")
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
            para_name: "m_dClearRepeatMaxDist"
            strDescribe: qsTr("去除精度mm(最大间距):")
            enable_value_lmt: 1
            min_value_lmt: 0.001
            max_value_lmt: 100
        }


        Rectangle
        {
            id: rectOption

            anchors.left: editChamferRadius.left
            anchors.right: editChamferRadius.right
            anchors.top: editChamferRadius.bottom
            anchors.topMargin: 16
            height: 36
            color: "#373737"

            border.width: 0
            border.color: "#808080"

            property var para_name: "m_nClearRepeatFrame"


            CamButton_Radio
            {
                id: radioUseAll

                anchors.left: parent.left
                anchors.top: parent.top
                anchors.leftMargin: 6
                width: (parent.width - 30 - 6) / 2
                height: 24

                strText: qsTr("对所有图形生效")

                onBtnClicked:
                {
                    bChecked = true
                    iClearRepeatTypeIndex = 0
                    cpp_para.set_para(parent.para_name, iClearRepeatTypeIndex) //进行参数永久化存储
                    if(radioUseOut.bChecked)
                        radioUseOut.bChecked = false
                }
            }

            CamButton_Radio
            {
                id: radioUseOut

                anchors.left: radioUseAll.right
                anchors.top: radioUseAll.top
                anchors.leftMargin: 6
                width: (parent.width - 30 - 6) / 2
                height: 24

                strText: qsTr("对选中图形生效")

                onBtnClicked:
                {
                    bChecked = true
                    iClearRepeatTypeIndex = 1
                    cpp_para.set_para(parent.para_name, iClearRepeatTypeIndex) //进行参数永久化存储
                    if(radioUseAll.bChecked)
                        radioUseAll.bChecked = false
                }
            }

            Component.onCompleted:
            {
                iClearRepeatTypeIndex = cpp_para.try_get_para(para_name,"0")
                if(iClearRepeatTypeIndex === 0)
                    radioUseAll.bChecked = true
                else if(iClearRepeatTypeIndex === 1)
                    radioUseOut.bChecked = true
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
                iClearRepeatTypeIndex = cpp_para.try_get_para("m_nClearRepeatFrame","0")
                var dClearRepeatMaxDist = cpp_tool.try_get_ini_para("m_dClearRepeatMaxDist","1")
                cpp_tool.send_cmd("ProcessCad2D","Qml##curve_optimize##clear_repeat##"
                                  +dClearRepeatMaxDist+"##"
                                  +iClearRepeatTypeIndex)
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
