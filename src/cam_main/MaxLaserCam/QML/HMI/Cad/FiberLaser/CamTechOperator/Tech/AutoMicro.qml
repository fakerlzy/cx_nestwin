import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Popup
{
    id: popWindow

    implicitWidth: 380
    implicitHeight: 636
    x: (parent.width-width)*0.5
    y: (parent.height-height)*0.5
    visible: true
    modal: true
    closePolicy: Popup.NoAutoClose
    focus: true  // 让Popup可以接收焦点

    property int iAutoMicroType: -1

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
                text: qsTr("自动微连")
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
            anchors.topMargin: 12
            width: parent.width
            height: 30

            font.pixelSize: 13
            font.family: localFont.name

            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignLeft

            color: "#FFFFFF"
            text: qsTr("该功能根据指定的参数对图形进行微连，微连的地方实际切割\n时不开光实现加工完成不掉落，数值长度单位mm，角度单位°")
        }

        CamSpaceLine
        {
            id: lineSpace
            anchors.left: textDescribe.left
            anchors.top: textDescribe.bottom
            anchors.topMargin: 12
            width: parent.width - 15 * 2
            height: 2
        }

        JCheckBox
        {
            id: checkModifyStart

            anchors.left: lineSpace.left
            anchors.leftMargin: -4
            anchors.top: lineSpace.bottom
            anchors.topMargin: 6
            width: (parent.width - 30) / 2
            height: 24
            tag_color: "white"
            tag: qsTr("修改起点至微连处")
            para_name: "m_bAutoMicroChangeStart"
        }

        JCheckBox
        {
            id: checkAddLead

            anchors.left: checkModifyStart.right
            anchors.leftMargin: 6
            anchors.top: checkModifyStart.top
            width: (parent.width - 30) / 2 - 6
            height: 24
            tag_color: "white"
            tag: qsTr("微连处添加引线")
            para_name: "m_bAutoMicroAddLeadLine"
        }

        CamEdit_NumLine
        {
            id: editMicroLen

            anchors.left: checkModifyStart.left
            anchors.leftMargin: 4
            anchors.top: checkModifyStart.bottom
            anchors.topMargin: 6
            width: (parent.width - 30) / 2
            height: 24

            strDescribe: qsTr("微连长度:")

            para_name: "m_bAutoMicroLen"
        }

        Rectangle
        {
            id: rectType

            anchors.left: parent.left
            anchors.leftMargin: 15
            anchors.right: parent.right
            anchors.rightMargin: 15
            anchors.top: editMicroLen.bottom
            anchors.topMargin: 6
            height: 136
            color: "#373737"

            border.width: 1
            border.color: "#808080"


            Text
            {
                id: textSet
                anchors.left: parent.left
                anchors.leftMargin: 5
                anchors.top: parent.top
                anchors.topMargin: 1
                width: (parent.width - 30 - 5) / 2
                height: 24

                verticalAlignment: Text.AlignVCenter

                font.pixelSize: 14
                font.family: "黑体"
                color: "#FFFFFF"

                text: qsTr("类型设置")
            }
            JRadioButton{
                id:microType
                anchors.top: textSet.bottom
                anchors.left: textSet.left
                width:150
                height:105
                cell_width: 150
                cell_height: 35
                tspace: 20
                text_size: 13
                bk_color: "#00000000"
                tag_color: "white"
                radio_border_color:"lightgray"
                radio_sel_color: "white"
                para_name: "m_nMicroConnectType"
                models: [qsTr("按数量微连"),qsTr("按间隔微连"),qsTr("最长边中点微连")]
                onClick: {

                }
            }

            CamEdit_NumLine
            {
                id: editMicroCount

                anchors.left: microType.right
                anchors.top: microType.top
                width: (parent.width - 30 - 5) / 2
                height: 24
                anchors.leftMargin: 0
                anchors.topMargin: -5

                strDescribe: qsTr("微连数量:")
                para_name: "m_nAutoMicroCount"
                enable_value_lmt: 1
                min_value_lmt: 1
                max_value_lmt: 999
            }

            CamEdit_NumLine
            {
                id: editMicroSpace

                anchors.left: microType.right
                anchors.top: editMicroCount.bottom
                anchors.topMargin: 10
                width: (parent.width - 30 - 5) / 2
                height: 24

                strDescribe: qsTr("微连间隔:")
                para_name: "m_dAutoMicroSpace"
                enable_value_lmt: 1
                min_value_lmt: 0
                max_value_lmt: 999
            }

        }

        Rectangle
        {
            id: rectCornerMicro
            anchors.left: rectType.left
            anchors.top: rectType.bottom
            anchors.topMargin: 6
            height: 90
            width: (parent.width - 30)
            color: "#373737"

            border.width: 1
            border.color: "#808080"

            JCheckBox
            {
                id: checkCornerMicro

                anchors.left: parent.left
                anchors.leftMargin: 1
                anchors.top: parent.top
                anchors.topMargin: 1
                width: (parent.width - 30 - 5) / 2
                height: 24
                tag_color: "white"
                tag: qsTr("拐角不微连")
                para_name: "m_nAutoMicroCorner"
            }
            CamEdit_NumLine
            {
                id: editMaxAngle

                anchors.left: checkCornerMicro.left
                anchors.leftMargin: 6
                anchors.top: checkCornerMicro.bottom
                anchors.topMargin: 6
                width: 150
                height: 24

                strDescribe: qsTr("最大夹角:")
                para_name: "m_dAutoMicroCornerMaxAngle"
                enable_value_lmt: 1
                min_value_lmt: 0
                max_value_lmt: 180
            }
            CamEdit_NumLine
            {
                id: editAvoidLen

                anchors.left: editMaxAngle.left
                anchors.top: editMaxAngle.bottom
                anchors.topMargin: 6
                width: 150
                height: 24

                strDescribe: qsTr("避让长度:")
                para_name: "m_dAutoMicroCornerAvoidLen"
                enable_value_lmt: 1
                min_value_lmt: 0
                max_value_lmt: 100
            }

            Rectangle
            {
                anchors.top: rectCornerMicro.top
                anchors.right: parent.right
                anchors.topMargin: 5
                width: 80
                height: 80
                anchors.rightMargin: 10

                Image {
                    id: mPic
                    anchors.centerIn: parent
                    anchors.fill: parent
                    fillMode: Image.Stretch
                    source: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/micro_connect/micro_type.png"
                    mipmap:             true
                    smooth:             true
                    antialiasing:       true

                }
            }

        }

        Rectangle
        {
            id:applicationScope
            anchors.left: rectCornerMicro.left
            anchors.top: rectCornerMicro.bottom
            anchors.topMargin: 6
            height: 90
            width: (parent.width - 30)
            color: "#373737"

            border.width: 1
            border.color: "#808080"

            Text
            {
                id: textScope
                anchors.left: parent.left
                anchors.leftMargin: 5
                anchors.top: parent.top
                anchors.topMargin: 1
                width: parent.width - 30
                height: 24

                verticalAlignment: Text.AlignVCenter

                font.pixelSize: 14
                font.family: "黑体"
                color: "#FFFFFF"

                text: qsTr("应用范围")
            }

            Text
            {
                id: pieceInsideText
                anchors.left: textScope.left
                anchors.leftMargin: 15
                anchors.top: textScope.bottom
                anchors.topMargin: 1
                width: 100
                height: 24
                verticalAlignment: Text.AlignVCenter
                font.pixelSize: 14
                font.family: "黑体"
                color: "#FFFFFF"

                text: qsTr("零件内轮廓")
            }
            JCheckBox
            {
                id: insideSmall
                anchors.left: pieceInsideText.right
                anchors.top: pieceInsideText.top
                tag_color: "white"
                width: 60
                height: 24
                para_name: "m_nEnableInsideSmall"
                tag: qsTr("小")
            }
            JCheckBox
            {
                id: insideMiddle
                anchors.left: insideSmall.right
                anchors.top: pieceInsideText.top
                anchors.leftMargin: 5
                tag_color: "white"
                width: 60
                height: 24
                para_name: "m_nEnableInsideMiddle"
                tag: qsTr("中")
            }
            JCheckBox
            {
                id: insideLarge
                anchors.left: insideMiddle.right
                anchors.top: pieceInsideText.top
                anchors.leftMargin: 5
                tag_color: "white"
                width: 60
                height: 24
                para_name: "m_nEnableInsideLarge"
                tag: qsTr("大")
            }

            Text
            {
                id: pieceOutsideText
                anchors.left: textScope.left
                anchors.leftMargin: 15
                anchors.top: pieceInsideText.bottom
                anchors.topMargin: 5
                width: 100
                height: 24
                verticalAlignment: Text.AlignVCenter
                font.pixelSize: 14
                font.family: "黑体"
                color: "#FFFFFF"

                text: qsTr("零件外轮廓")
            }
            JCheckBox
            {
                id: outsideSmall
                anchors.left: pieceOutsideText.right
                anchors.top: pieceOutsideText.top
                tag_color: "white"
                width: 60
                height: 24
                para_name: "m_nEnableOutsideSmall"
                tag: qsTr("小")
            }
            JCheckBox
            {
                id: outsideMiddle
                anchors.left: outsideSmall.right
                anchors.top: pieceOutsideText.top
                anchors.leftMargin: 5
                tag_color: "white"
                width: 60
                height: 24
                para_name: "m_nEnableOutsideMiddle"
                tag: qsTr("中")
            }
            JCheckBox
            {
                id: outsideLarge
                anchors.left: outsideMiddle.right
                anchors.top: pieceOutsideText.top
                anchors.leftMargin: 5
                tag_color: "white"
                width: 60
                height: 24
                para_name: "m_nEnableOutsideLarge"
                tag: qsTr("大")
            }
        }

        Rectangle
        {
            id:smallScope
            anchors.left: applicationScope.left
            anchors.leftMargin: 5
            anchors.top: applicationScope.bottom
            anchors.topMargin: 6
            height: 90
            width: (parent.width - 30 - 5) / 2
            color: "#373737"

            border.width: 1
            border.color: "#808080"

            Text
            {
                id: textLimit
                anchors.left: parent.left
                anchors.leftMargin: 5
                anchors.top: parent.top
                anchors.topMargin: 1
                width: parent.width - 30
                height: 24

                verticalAlignment: Text.AlignVCenter

                font.pixelSize: 14
                font.family: "黑体"
                color: "#FFFFFF"

                text: qsTr("小轮廓尺寸范围")
            }
            CamEdit_NumLine
            {
                id: editLimitMinLen

                anchors.left: textLimit.left
                anchors.top: textLimit.bottom
                anchors.topMargin: 6
                width: parent.width - 15 - 12
                height: 24

                strDescribe: qsTr("最大宽度:")
                para_name: "m_dMicroSmallMaxWidth"
                enable_value_lmt: 1
                min_value_lmt: 0
                max_value_lmt: 9999
            }
            CamEdit_NumLine
            {
                id: editLimitMaxLen

                anchors.left: editLimitMinLen.left
                anchors.top: editLimitMinLen.bottom
                anchors.topMargin: 6
                width: parent.width - 15 - 12
                height: 24

                strDescribe: qsTr("最大高度:")
                para_name: "m_dMicroSmallMaxHeight"
                enable_value_lmt: 1
                min_value_lmt: 0
                max_value_lmt: 9999
            }
        }
        Rectangle
        {
            anchors.left: smallScope.right
            anchors.leftMargin: 5
            anchors.top: applicationScope.bottom
            anchors.topMargin: 6
            height: 90
            width: (parent.width - 30 - 5) / 2
            color: "#373737"

            border.width: 1
            border.color: "#808080"

            Text
            {
                id: textLargeScope
                anchors.left: parent.left
                anchors.leftMargin: 5
                anchors.top: parent.top
                anchors.topMargin: 1
                width: parent.width - 30
                height: 24

                verticalAlignment: Text.AlignVCenter

                font.pixelSize: 14
                font.family: "黑体"
                color: "#FFFFFF"

                text: qsTr("大轮廓尺寸范围")
            }
            CamEdit_NumLine
            {
                id: editLargeMinWidth

                anchors.left: textLargeScope.left
                anchors.top: textLargeScope.bottom
                anchors.topMargin: 6
                width: parent.width - 15 - 12
                height: 24

                strDescribe: qsTr("最小宽度:")
                para_name: "m_dMicroLargeMinWidth"
                enable_value_lmt: 1
                min_value_lmt: 0
                max_value_lmt: 9999
            }
            CamEdit_NumLine
            {
                id: editLargeMinHeight

                anchors.left: editLargeMinWidth.left
                anchors.top: editLargeMinWidth.bottom
                anchors.topMargin: 6
                width: parent.width - 15 - 12
                height: 24

                strDescribe: qsTr("最小高度:")
                para_name: "m_dMicroLargeMinHeight"
                enable_value_lmt: 1
                min_value_lmt: 0
                max_value_lmt: 9999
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
                cpp_tool.send_cmd("ProcessCad2D","Qml##micro_connect##auto_micro")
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
