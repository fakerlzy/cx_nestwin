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
    contentWidth: width
    contentHeight: height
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

            // 点击空白区域时让输入框失去焦点
            MouseArea {
                anchors.fill: parent
                propagateComposedEvents: true
                onPressed: {
                    backgroundRect.forceActiveFocus()
                    mouse.accepted = false
                }
            }

            CamEdit_NumLine
            {
                id: editWidthIn

                anchors.left: parent.left
                anchors.leftMargin: 6
                anchors.top: parent.top
                anchors.topMargin: 6
                width: (parent.width - 30) / 2 + 40
                height: 24
                para_name: "m_dInternalCompensationWidth"
                strDescribe: qsTr("内补宽度:")
                enable_value_lmt: 1
                min_value_lmt: 0.001
                max_value_lmt: 10
            }
            Text
            {
                id: unitWidthIn
                anchors.left: editWidthIn.right
                anchors.leftMargin: 4
                anchors.top: editWidthIn.top
                width: 26
                height: 24
                text: "mm"
                color: "#FFFFFF"
                font.pixelSize: 14
                font.family: localFont.name
                verticalAlignment: Text.AlignVCenter
            }

            CamEdit_NumLine
            {
                id: editWidthOut

                anchors.left: editWidthIn.left
                anchors.top: editWidthIn.bottom
                anchors.topMargin: 6
                width: (parent.width - 30) / 2 + 40
                height: 24
                para_name: "m_dExternalCompensationWidth"
                strDescribe: qsTr("外补宽度:")
                enable_value_lmt: 1
                min_value_lmt: 0.001
                max_value_lmt: 10
            }
            Text
            {
                id: unitWidthOut
                anchors.left: editWidthOut.right
                anchors.leftMargin: 4
                anchors.top: editWidthOut.top
                width: 26
                height: 24
                text: "mm"
                color: "#FFFFFF"
                font.pixelSize: 14
                font.family: localFont.name
                verticalAlignment: Text.AlignVCenter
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
                onBtnClicked:
                {
                    bChecked = true
                    cpp_para.set_para("m_nCompensationCornerType", 0) //进行参数永久化存储
                    mPic.source = "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/design/compensation.png"
                    if(radioRound.bChecked){
                        radioRound.bChecked = false
                    }
                    else if(radioStraight.bChecked){
                        radioStraight.bChecked = false
                    }
                }

            }
            CamButton_Radio
            {
                id: radioRound

                anchors.left: radioAngle.right
                anchors.top: radioAngle.top
                width: (parent.width - 30) / 2 / 3
                height: 24

                strText: qsTr("圆角")
                onBtnClicked:
                {
                    bChecked = true
                    cpp_para.set_para("m_nCompensationCornerType", 1) //进行参数永久化存储
                    mPic.source = "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/design/compensation_1.png"
                    if(radioAngle.bChecked){
                        radioAngle.bChecked = false
                    }
                    else if(radioStraight.bChecked){
                        radioStraight.bChecked = false
                    }
                }
            }
            CamButton_Radio
            {
                id: radioStraight

                anchors.left: radioRound.right
                anchors.top: radioAngle.top
                width: (parent.width - 30) / 2 / 3
                height: 24

                strText: qsTr("平角")
                onBtnClicked:
                {
                    bChecked = true
                    cpp_para.set_para("m_nCompensationCornerType", 2) //进行参数永久化存储
                    mPic.source = "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/design/compensation_2.png"
                    if(radioAngle.bChecked){
                        radioAngle.bChecked = false
                    }
                    if(radioRound.bChecked){
                        radioRound.bChecked = false
                    }
                }
            }
            Component.onCompleted:
            {
                var nCornerTypeIndex = parseInt(cpp_para.try_get_para("m_nCompensationCornerType","0"))
                if(nCornerTypeIndex === 0)
                {
                    radioAngle.bChecked = true
                    radioRound.bChecked = false
                    radioStraight.bChecked = false
                }
                else if(nCornerTypeIndex === 1)
                {
                    radioAngle.bChecked = false
                    radioRound.bChecked = true
                    radioStraight.bChecked = false
                }
                else if(nCornerTypeIndex === 2)
                {
                    radioAngle.bChecked = false
                    radioRound.bChecked = false
                    radioStraight.bChecked = true
                }
            }

            Rectangle
            {
                id: rectWatch

                anchors.right: parent.right
                anchors.rightMargin: 6
                anchors.top: editWidthIn.top
                width: 100
                height: 84
                Image {
                    id: mPic
                    anchors.centerIn: parent
                    anchors.fill: parent
                    fillMode: Image.Stretch
                    mipmap:             true
                    smooth:             true
                    antialiasing:       true

                }
                Component.onCompleted: {
                    var nCornerTypeIndex = parseInt(cpp_para.try_get_para("m_dCompensationCornerType","0"))
                    if(nCornerTypeIndex === 0){
                        mPic.source = "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/design/compensation.png"
                    }
                    else if(nCornerTypeIndex === 1){
                        mPic.source = "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/design/compensation_1.png"
                    }
                    else if(nCornerTypeIndex === 2){
                        mPic.source = "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/design/compensation_2.png"
                    }
                }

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

            // 点击空白区域时让输入框失去焦点
            MouseArea {
                anchors.fill: parent
                propagateComposedEvents: true
                onPressed: {
                    backgroundRect.forceActiveFocus()
                    mouse.accepted = false
                }
            }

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
                onBtnClicked:
                {
                    bChecked = true
                    cpp_para.set_para("m_nCompensationRange", 0) //进行参数永久化存储
                    if(radioAllIn.bChecked){
                        radioAllIn.bChecked = false
                    }
                    else if(radioAllOut.bChecked){
                        radioAllOut.bChecked = false
                    }
                    else if(radioDifferent.bChecked){
                        radioDifferent.bChecked = false
                    }


                }

            }
            CamButton_Check
            {
                id: checkUnClose

                anchors.left: radioSame.right
                anchors.top: radioSame.top
                width: (parent.width - 30) / 2
                height: 24
                para_name: "m_nCompensationUnclose"
                strText: qsTr("对不封闭图形进行补偿")
                visible: false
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
                onBtnClicked:
                {
                    bChecked = true
                    cpp_para.set_para("m_nCompensationRange", 1) //进行参数永久化存储
                    if(radioSame.bChecked){
                        radioSame.bChecked = false
                    }
                    else if(radioAllOut.bChecked){
                        radioAllOut.bChecked = false
                    }
                    else if(radioDifferent.bChecked){
                        radioDifferent.bChecked = false
                    }


                }
            }
            CamButton_Check
            {
                id: checkSaveSrc

                anchors.left: radioAllIn.right
                anchors.top: radioAllIn.top
                width: (parent.width - 30) / 2
                height: 24
                para_name: "m_nCompensationReserveAll"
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
                onBtnClicked:
                {
                    bChecked = true
                    cpp_para.set_para("m_nCompensationRange", 2) //进行参数永久化存储
                    if(radioSame.bChecked){
                        radioSame.bChecked = false
                    }
                    else if(radioAllIn.bChecked){
                        radioAllIn.bChecked = false
                    }
                    else if(radioDifferent.bChecked){
                        radioDifferent.bChecked = false
                    }


                }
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
                onBtnClicked:
                {
                    bChecked = true
                    cpp_para.set_para("m_nCompensationRange", 3) //进行参数永久化存储
                    if(radioSame.bChecked){
                        radioSame.bChecked = false
                    }
                    else if(radioAllIn.bChecked){
                        radioAllIn.bChecked = false
                    }
                    else if(radioAllOut.bChecked){
                        radioAllOut.bChecked = false
                    }


                }
            }
            Component.onCompleted:
            {
                var nCompensationRange = parseInt(cpp_para.try_get_para("m_nCompensationRange","0"))
                if(nCompensationRange === 0){
                    radioSame.bChecked = true
                }
                else if(nCompensationRange === 1){
                    radioAllIn.bChecked = true
                }
                else if(nCompensationRange === 2){
                    radioAllOut.bChecked = true
                }
                else if(nCompensationRange === 3){
                    radioDifferent.bChecked = true
                }
                cpp_tool.send_cmd("ProcessCad2D","Qml##compensation##get_default_para")
            }

        }

        //确定取消区域
        CamButton_Normal
        {
            id: btnCancelFill

            width: 54
            height: 36
            anchors.left: parent.left
            anchors.leftMargin: 10
            anchors.top: btnCancel.top
            anchors.bottomMargin: 6

            strText: qsTr("取消补偿")
            visible: false
            onBtnClicked:
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##compensation##cancle_compensation")
                popWindow.close()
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
                cpp_tool.send_cmd("ProcessCad2D","Qml##compensation##ok")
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
