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
                text: qsTr("填充")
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
            text: qsTr("填充零件")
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

            text: qsTr("填充参数")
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
                id: editFillSpacing

                anchors.left: parent.left
                anchors.leftMargin: 6
                anchors.top: parent.top
                anchors.topMargin: 6
                width: (parent.width - 30)*2 / 3
                height: 24
                enable_value_lmt: 1
                max_value_lmt: 99
                min_value_lmt: 0.05
                para_name: "m_dFillSpacing"
                strDescribe: qsTr("填充间隙(mm):")
            }

            CamEdit_NumLine
            {
                id: editFillNum

                anchors.left: editFillSpacing.left
                anchors.top: editFillSpacing.bottom
                anchors.topMargin: 6
                width: (parent.width - 30)*1 / 2
                height: 24
                enable_value_lmt: 1
                max_value_lmt: 9999
                min_value_lmt: 1
                para_name: "m_nInternalFillCirclesNum"
                strDescribe: qsTr("内填圈数:")
            }
            CamButton_Check
            {
                id: checkFillup

                anchors.left: editFillNum.right
                anchors.top: editFillNum.top
                width: (parent.width - 30)*1 / 3
                height: 24
                para_name: "m_nEnableFillup"
                strText: qsTr("填满")//填满被勾上表示内填圈数不限数量
                onBtnClicked: {
                    if(bChecked){
                        editFillNum.enabled = false
                    }
                    else{
                        editFillNum.enabled = true
                    }
                }
                Component.onCompleted: {
                    var nEnableFillup = parseInt(cpp_para.try_get_para("m_nEnableFillup","0"))
                    if(nEnableFillup===1){
                        editFillNum.enabled = false
                    }
                    else{
                        editFillNum.enabled = true
                    }
                }
            }
            CamButton_Check
            {
                id: checkFillup_line

                anchors.left: editFillNum.right
                anchors.top: editFillNum.top
                width: (parent.width - 30)*1 / 3
                height: 24
                para_name: ""
                strText: qsTr("填满")//填满被勾上表示内填圈数不限数量
                enabled: false
                visible: false
                bChecked: 1

            }

            Text
            {
                id:textCorner

                anchors.left: editFillNum.left
                anchors.top: editFillNum.bottom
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
                    radioAngle.bChecked = true
                else if(nCornerTypeIndex === 1)
                    radioRound.bChecked = true
                else if(nCornerTypeIndex === 2)
                    radioStraight.bChecked = true
            }

            Rectangle
            {
                id: rectWatch

                anchors.left: editFillSpacing.right
                anchors.leftMargin: 15
                anchors.top: editFillSpacing.top
                width: (parent.width - 30)*1 / 3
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
                    var nCornerTypeIndex = parseInt(cpp_para.try_get_para("m_nCompensationCornerType","0"))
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

            CamButton_Radio
            {
                id: radioLineFill
                anchors.left: parent.left
                anchors.leftMargin: 1
                anchors.top: parent.top
                anchors.topMargin: 6
                width: (parent.width - 30) / 2
                height: 30

                strText: qsTr("直线填充")
                onBtnClicked:
                {
                    bChecked = true
                    cpp_para.set_para("m_nFillupType", 0) //进行参数永久化存储
                    checkFillup.visible = false
                    checkFillup_line.visible = true
                    editFillNum.visible = false
                    if(radioCircleFill.bChecked){
                        radioCircleFill.bChecked = false
                    }


                }

            }
            CamButton_Radio
            {
                id: radioCircleFill
                anchors.left: radioLineFill.left
                anchors.top: radioLineFill.bottom
                anchors.topMargin: 6
                width: (parent.width - 30) / 2
                height: 30

                strText: qsTr("回型填充")
                onBtnClicked:
                {
                    bChecked = true
                    checkFillup.visible = true
                    checkFillup_line.visible = false
                    editFillNum.visible = true
                    cpp_para.set_para("m_nFillupType", 1) //进行参数永久化存储
                    if(radioLineFill.bChecked){
                        radioLineFill.bChecked = false
                    }


                }
                Component.onCompleted: {

                }
            }
            CamButton_Check
            {
                id: checkSaveSrc

                anchors.left: radioCircleFill.right
                anchors.top: radioCircleFill.top
                width: (parent.width - 30) / 2
                height: 24
                para_name: "m_nCompensationReserveAll"
                strText: qsTr("同时保留原曲线和补偿")
            }
            Component.onCompleted:
            {
                var nFillupType = parseInt(cpp_para.try_get_para("m_nFillupType","0"))
                if(nFillupType === 0){
                    radioLineFill.bChecked = true
                    checkFillup.visible = false
                    checkFillup_line.visible = true
                    editFillNum.visible = false
                }
                else if(nFillupType === 1){
                    radioCircleFill.bChecked = true
                    checkFillup.visible = true
                    checkFillup_line.visible = false
                    editFillNum.visible = true
                }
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

            strText: qsTr("取消填充")

            onBtnClicked:
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##compensation##cancle_fill")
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
                cpp_tool.send_cmd("ProcessCad2D","Qml##compensation##fill")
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
