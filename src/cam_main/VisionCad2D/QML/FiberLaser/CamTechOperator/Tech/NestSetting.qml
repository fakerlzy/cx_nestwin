import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0
//排样参数设置界面
Popup
{
    id: popWindow

    implicitWidth: 800
    implicitHeight: 670
    x: (parent.width-width)*0.5
    y: (parent.height-height)*0.5
    visible: true
    modal: true
    closePolicy: Popup.NoAutoClose
    property var nCoorTypeIndex: 0

    property var curPosX :0
    property var curPosY :0
    property var tempPosX: 0
    property var tempPosY: 0
    property var offsetPosY :50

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
                text: qsTr("排样参数设置")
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
            width: parent.width - 15*2
            height: 30

            font.pixelSize: 14
            font.family: localFont.name

            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignLeft

            color: "#FFFFFF"
            text: qsTr("该功能是排样功能的参数设置")
        }
        CamSpaceLine
        {
            id: lineSpace
            anchors.left: textDescribe.left
            anchors.top: textDescribe.bottom
            width: parent.width - 15*2
            height: 2
        }


        Row{
            anchors.top:lineSpace.bottom
            anchors.topMargin: 10
            anchors.left: lineSpace.left
            spacing: 10

            Rectangle{
                id:stopPos1
                width: 380
                height: 180
                color: "#00000000"
                anchors.leftMargin: 6
                anchors.topMargin: 12
                border.color: "gray"
                border.width: 1

                JComboBox_Text{
                    id:engineCombo
                    x:10
                    y:10
                    width: 284
                    height: 35
                    text_width: 100
                    text_color: "white"
                    border_color: "white"
                    tag: qsTr("排样引擎:")
                    //                    para_name: "m_nFinishPosIndex"
                    box.model: [qsTr("自动排样"),qsTr("云排样")]
                }

                JComboBox_Text{
                    id:partCombo
                    x:10
                    y:50
                    width: 284
                    height: 35
                    text_width: 100
                    text_color: "white"
                    border_color: "white"
                    tag: qsTr("零件选择:")
                    //                    para_name: "m_nFinishPosIndex"
                    box.model: [qsTr("仅勾选"),qsTr("全选")]
                }

                JComboBox_Text{
                    id:partCombinationCombo
                    x:10
                    y:90
                    width: 284
                    height: 35
                    text_width: 100
                    text_color: "white"
                    border_color: "white"
                    tag: qsTr("零件组合:")
                    //                    para_name: "m_nFinishPosIndex"
                    box.model: [qsTr("仅勾选"),qsTr("全选")]
                }


                JComboBox_Text{
                    id:boardCombo
                    x:10
                    y:130
                    width: 284
                    height: 35
                    text_width: 100
                    text_color: "white"
                    border_color: "white"
                    tag: qsTr("板材:")
                    //                    para_name: "m_nFinishPosIndex"
                    box.model: [qsTr("仅勾选"),qsTr("全选")]
                }




            }
            Rectangle{
                id:stopPos2
                width: 380
                height: 360
                color: "#00000000"
                anchors.leftMargin: 6
                anchors.topMargin: 12
                border.color: "gray"
                border.width: 1
                //                property var para_name: "m_nStopPosCoorTypeIndex"

                JInput_Suffix{
                    id:partOffset
                    x: 90
                    y: 8
                    width: 236
                    height: 30
                    //                    para_name: "m_dMovePosX"
                    tag: qsTr("零件间距")
                    value_color: "white"
                    name_color: "white"
                    suffix: "mm"
                }

                JInput_Suffix{
                    id:boardOffset
                    x: 90
                    y: 40
                    width: 236
                    height: 30
                    //                    para_name: "m_dMovePosX"
                    tag: qsTr("板材间距")
                    value_color: "white"
                    name_color: "white"
                    suffix: "mm"
                }

                JComboBox_Text{
                    id:nestMannerCombo
                    x:40
                    y:80
                    width: 284
                    height: 35
                    text_width: 100
                    text_color: "white"
                    border_color: "white"
                    tag: qsTr("排样方式:")
                    //                    para_name: "m_nFinishPosIndex"
                    box.model: [qsTr("按时间"),qsTr("按利用率")]
                }

                JComboBox_Text{
                    id:directionCombo
                    x:40
                    y:120
                    width: 284
                    height: 35
                    text_width: 100
                    text_color: "white"
                    border_color: "white"
                    tag: qsTr("排样方向:")
                    //                    para_name: "m_nFinishPosIndex"
                    box.model: [qsTr("横向"),qsTr("纵向")]
                }

                JInput_Suffix{
                    id:nestTime
                    x: 90
                    y: 160
                    width: 236
                    height: 30
                    //                    para_name: "m_dMovePosX"
                    tag: qsTr("排样时间")
                    value_color: "white"
                    name_color: "white"
                    suffix: "s"
                }

                JComboBox_Text{
                    id:rotateCombo
                    x:40
                    y:200
                    width: 284
                    height: 35
                    text_width: 100
                    text_color: "white"
                    border_color: "white"
                    tag: qsTr("旋转方式:")
                    //                    para_name: "m_nFinishPosIndex"
                    box.model: [qsTr("自由旋转"),qsTr("90度"),qsTr("180度")]
                }

                JComboBox_Text{
                    id:mirrorCombox
                    x:40
                    y:240
                    width: 284
                    height: 35
                    text_width: 100
                    text_color: "white"
                    border_color: "white"
                    tag: qsTr("支持镜像:")
                    //                    para_name: "m_nFinishPosIndex"
                    box.model: [qsTr("否"),qsTr("是")]
                }
                JComboBox_Text{
                    id:nestCombox
                    x:40
                    y:280
                    width: 284
                    height: 35
                    text_width: 100
                    text_color: "white"
                    border_color: "white"
                    tag: qsTr("支持嵌套:")
                    //                    para_name: "m_nFinishPosIndex"
                    box.model: [qsTr("是"),qsTr("否")]
                }
                JInput_Suffix{
                    id:holesSize
                    x: 90
                    y: 320
                    width: 236
                    height: 30
                    //                    para_name: "m_dMovePosX"
                    tag: qsTr("孔洞尺寸")
                    value_color: "white"
                    name_color: "white"
                    suffix: "mm"
                }

            }


        }

        JCheckBox{
            id:cleanDataCheckBox
            y:270
            x:50
            width: 150
            height: 25

            anchors.leftMargin: 20
            anchors.topMargin: 5
            tag_size: 10
            tag_color: "white"
            tag: qsTr("清除上一次排样结果")
            para_name: "m_nEnableDxf"
            onClick: {
                //                update_with_search()

            }
        }

        JCheckBox{
            id:autoSortCheckBox
            y:300
            x:50
            width: 138
            height: 25

            anchors.leftMargin: 20
            anchors.topMargin: 5
            tag_size: 10
            tag_color: "white"
            tag: qsTr("排样完成自动排序")
            para_name: "m_nEnableDxf"
            onClick: {
                //                update_with_search()

            }
        }

        Rectangle{
            id:cloudSetting
            x:17
            y:330
            width: 380
            height: 108
            color: "#00000000"
            anchors.leftMargin: 6
            anchors.topMargin: 12
            border.color: "gray"
            border.width: 1

            Column
            {   x:30
                anchors.leftMargin: 20
                spacing: 2
                Label
                {
                    id: cloudLabel
                    text: qsTr("云排样: 未激活")
                    font.family: localFont.name
                    verticalAlignment: Text.AlignVCenter
                    font.pointSize: 13

                    color: "white"
                    height: 30
                    Connections {

                    }


                }

                Label
                {
                    id: timeRemainLabel
                    text: qsTr("剩余时间: 0天")
                    font.family: localFont.name
                    verticalAlignment: Text.AlignVCenter
                    font.pointSize: 13

                    color: "white"
                    height: 30
                    Connections {

                    }


                }

                Row{
                    spacing: 10
                    JButton_Text{
                        id:activationBtn

                        width: 60
                        height: 30
                        radius: 1
                        font_pSize: 12
                        btn_text: qsTr("激活")
                        onClick: {
                            //                            cpp_tool.send_cmd("VisionCad2D","Qml##location##set_stop_pos")
                        }
                    }
                    JButton_Text{
                        id:uninstallBtn

                        width: 60
                        height: 30
                        radius: 1
                        font_pSize: 12
                        btn_text: qsTr("卸载")
                        onClick: {
                            //                            cpp_tool.send_cmd("VisionCad2D","Qml##location##set_stop_pos")
                        }
                    }


                }
            }


        }

        Rectangle{
            id:commonEdgeRect
            x:17
            y:450
            width: 770
            height: 160
            color: "#00000000"
            anchors.leftMargin: 6
            anchors.topMargin: 12
            border.color: "gray"
            border.width: 1

            JCheckBox{
                x:30
                y:10
                id:commonEdgeCheckBox
                width: 58
                height: 25
                tag_size: 10
                tag_color: "white"
                tag: qsTr("共边")
                para_name: "m_nEnableDxf"
                onClick: {
                    //                update_with_search()
                }
            }

            JInput_Suffix{
                x:20
                y:50
                id:commonEdgeLength
                width: 300
                height: 30
                tag: qsTr("最小共边长度")
                value_color: "white"
                name_color: "white"
                suffix: "mm"
            }
            JInput_Suffix{
                x:400
                y:50
                id:commonEdgeNumber
                width: 300
                height: 30
                tag: qsTr("最大共边个数")
                value_color: "white"
                name_color: "white"
                suffix: "  "

            }

            JComboBox_Text{
                id:equalLengthCommonComBox
                x:28
                y:90
                width: 250
                height: 35
                text_width: 100
                text_color: "white"
                border_color: "white"
                tag: qsTr("零件等长共边:")
                //                    para_name: "m_nFinishPosIndex"
                box.model: [qsTr("否"),qsTr("是")]
            }

            JComboBox_Text{
                id:internalCommonComBox
                x:392
                y:90
                width: 250
                height: 35
                text_width: 100
                text_color: "white"
                border_color: "white"
                tag: qsTr("内轮廓共边:")
                //                    para_name: "m_nFinishPosIndex"
                box.model: [qsTr("否"),qsTr("是")]
            }



        }

        CamButton_Normal
        {
            id: btnOk
            width: 80
            height: 36
            anchors.right: btnCancel.left
            anchors.rightMargin: 8
            anchors.top: btnCancel.top
            anchors.bottomMargin: 6

            strText: "开始排样"

            onBtnClicked:
            {
                cpp_tool.send_cmd("NestCad2D","Qml##nesting##creat_nest_result_draw");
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


        Component.onCompleted:
        {

        }

    }




}
