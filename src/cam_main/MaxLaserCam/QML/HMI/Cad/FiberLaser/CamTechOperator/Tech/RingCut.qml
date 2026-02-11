import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Popup
{
    id: popWindow

    implicitWidth: 380
    implicitHeight: 436
    x: (parent.width-width)*0.5
    y: (parent.height-height)*0.5
    visible: true
    modal: true
    closePolicy: Popup.NoAutoClose
    property int nRingCutTypeIndex: 0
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
                text: qsTr("环切设置")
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
            width: parent.width
            height: 30

            font.pixelSize: 13
            font.family: localFont.name

            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignLeft

            color: "#FFFFFF"
            text: qsTr("该功能根据设定参数生成尖角环切，帮助切割形成锋利的尖角\n数值长度单位mm，角度单位°")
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
            id: textRingCutParam
            anchors.left: lineSpace.left
            anchors.top: lineSpace.bottom
            anchors.topMargin: 6
            width: parent.width - 30
            height: 24

            verticalAlignment: Text.AlignVCenter

            font.pixelSize: 14
            font.family: "黑体"
            color: "#FFFFFF"

            text: qsTr("环切参数")
        }
        Rectangle
        {
            id: rectRingCutParam

            anchors.left: textRingCutParam.left
            anchors.right: textRingCutParam.right
            anchors.top: textRingCutParam.bottom
            anchors.topMargin: 6
            height: 126
            color: "#373737"

            border.width: 1
            border.color: "#808080"
            CamEdit_NumLine
            {
                id: editMaxAngle

                anchors.left: parent.left
                anchors.top: parent.top
                anchors.leftMargin: 6
                anchors.topMargin: 6
                width: (parent.width - 30) / 2
                height: 24
                para_name: "m_dRingCutMaxAngle"
                strDescribe: qsTr("最大夹角:")
                enable_value_lmt: 1
                max_value_lmt: 170
                min_value_lmt: 0
            }
            CamEdit_NumLine
            {
                id: editShortSide

                anchors.right: editMaxAngle.right
                anchors.top: editMaxAngle.bottom
                anchors.topMargin: 6
                width: (parent.width - 30) / 2
                height: 24
                para_name: "m_dRingCutMinSide"
                strDescribe: qsTr("最短边长:")
                enable_value_lmt: 1
                max_value_lmt: 20
                min_value_lmt: 0

            }
            CamEdit_NumLine
            {
                id: editLen

                anchors.left: editShortSide.left
                anchors.top: editShortSide.bottom
                anchors.topMargin: 6
                width: (parent.width - 30) / 2
                height: 24               
                para_name: "m_dRingCutLenght"
                strDescribe: qsTr("外引长度:")
                enable_value_lmt: 1
                max_value_lmt: 20
                min_value_lmt: 0
            }
            CamButton_Check
            {
                id: checkUnLight

                anchors.left: editLen.left
                anchors.top: editLen.bottom
                anchors.topMargin: 6
                width: (parent.width - 30) / 2
                height: 24
                para_name: "m_nRingCutCloseLight"
                strText: qsTr("环切线不开光")
            }

            Rectangle
            {
                id: rectWatch

                anchors.left: editMaxAngle.right
                anchors.top: editMaxAngle.top
                anchors.leftMargin: 15
                width: (parent.width - 30) / 2
                height: 96
                Image {
                    id: mPic
                    anchors.centerIn: parent
                    anchors.fill: parent
                    fillMode: Image.Stretch
                    source: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/ringcut/ringcut.png"
                    mipmap:             true
                    smooth:             true
                    antialiasing:       true

                }

            }
        }

        Text
        {
            id: textOption
            anchors.left: rectRingCutParam.left
            anchors.top: rectRingCutParam.bottom
            anchors.topMargin: 6
            width: parent.width - 30
            height: 24

            verticalAlignment: Text.AlignVCenter

            font.pixelSize: 14
            font.family: "黑体"
            color: "#FFFFFF"

            text: qsTr("选项")
        }
        Rectangle
        {
            id: rectOption

            anchors.left: rectRingCutParam.left
            anchors.right: rectRingCutParam.right
            anchors.top: textOption.bottom
            anchors.topMargin: 6
            height: 126
            color: "#373737"

            border.width: 1
            border.color: "#808080"
            property var para_name: "m_nRingCutTypeIndex"

            CamButton_Radio
            {
                id: radioAuto

                anchors.left: parent.left
                anchors.leftMargin: 6
                anchors.top: parent.top
                anchors.topMargin: 6
                width: parent.width - 30 - 6
                height: 24

                strText: qsTr("自动(阳切外部环切，阴切内部环切)")
                onBtnClicked:
                {
                    bChecked = true
                    nRingCutTypeIndex = 0
                    cpp_para.set_para(parent.para_name, nRingCutTypeIndex) //进行参数永久化存储
                    if(radioRingCutOut.bChecked)
                        radioRingCutOut.bChecked = false
                    if(radioRingCutIn.bChecked)
                        radioRingCutIn.bChecked = false
                    if(radioRingCutAll.bChecked)
                        radioRingCutAll.bChecked = false
                }

            }
            CamButton_Radio
            {
                id: radioRingCutOut

                anchors.left: radioAuto.left
                anchors.top: radioAuto.bottom
                anchors.topMargin: 6
                width: parent.width - 30 - 6
                height: 24

                strText: qsTr("外部环切")
                onBtnClicked:
                {
                    bChecked = true
                    nRingCutTypeIndex = 1
                    cpp_para.set_para(parent.para_name, nRingCutTypeIndex) //进行参数永久化存储
                    if(radioAuto.bChecked)
                        radioAuto.bChecked = false
                    if(radioRingCutIn.bChecked)
                        radioRingCutIn.bChecked = false
                    if(radioRingCutAll.bChecked)
                        radioRingCutAll.bChecked = false
                }
            }
            CamButton_Radio
            {
                id: radioRingCutIn

                anchors.left: radioRingCutOut.left
                anchors.top: radioRingCutOut.bottom
                anchors.topMargin: 6
                width: parent.width - 30 - 6
                height: 24

                strText: qsTr("内部环切")
                onBtnClicked:
                {
                    bChecked = true
                    nRingCutTypeIndex = 2
                    cpp_para.set_para(parent.para_name, nRingCutTypeIndex) //进行参数永久化存储
                    if(radioAuto.bChecked)
                        radioAuto.bChecked = false
                    if(radioRingCutOut.bChecked)
                        radioRingCutOut.bChecked = false
                    if(radioRingCutAll.bChecked)
                        radioRingCutAll.bChecked = false
                }
            }
            CamButton_Radio
            {
                id: radioRingCutAll

                anchors.left: radioRingCutIn.left
                anchors.top: radioRingCutIn.bottom
                anchors.topMargin: 6
                width: parent.width - 30 - 6
                height: 24

                strText: qsTr("内外都环切")
                onBtnClicked:
                {
                    bChecked = true
                    nRingCutTypeIndex = 3
                    cpp_para.set_para(parent.para_name, nRingCutTypeIndex) //进行参数永久化存储
                    if(radioAuto.bChecked)
                        radioAuto.bChecked = false
                    if(radioRingCutOut.bChecked)
                        radioRingCutOut.bChecked = false
                    if(radioRingCutIn.bChecked)
                        radioRingCutIn.bChecked = false
                }
            }
            Component.onCompleted:
            {
                nRingCutTypeIndex = cpp_para.try_get_para(para_name,"0")
                if(nRingCutTypeIndex === 0)
                    radioAuto.bChecked = true
                else if(nRingCutTypeIndex === 1)
                    radioRingCutOut.bChecked = true
                else if(nRingCutTypeIndex === 2)
                    radioRingCutIn.bChecked = true
                else if(nRingCutTypeIndex === 3)
                    radioRingCutAll.bChecked = true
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
                cpp_tool.send_cmd("ProcessCad2D","Qml##ring_cut##creat_ring_cut")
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
