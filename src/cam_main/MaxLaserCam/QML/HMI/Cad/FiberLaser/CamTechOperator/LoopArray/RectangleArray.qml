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
        //数量
        Rectangle
        {
            id: rectCount

            color: "#00000000"

            anchors.left: parent.left
            anchors.leftMargin: 1
            anchors.top: lineSpace.bottom
            width: parent.width - 2
            height: 100

            Text
            {
                id:textArrayCount

                anchors.left: parent.left
                anchors.leftMargin: 15
                anchors.top: parent.top
                width: parent.width
                height: 30

                font.pixelSize: 14
                font.family: localFont.name

                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignLeft

                color: "#FFFFFF"
                text: qsTr("阵列数量")
            }
            JInput_Suffix {
                x: 15
                y: 30
                height: 30
                tag: qsTr("行数")
                tfontsize: 13

                width: 200
                suffix: ""
                name_color: "white"
                value_color: "white"
                input_board_color: "white"
                para_name: "m_nArrayRowNum"
                enable_value_lmt: 1
                max_value_lmt: 100
                min_value_lmt: 1
            }

            JInput_Suffix {
                x: 231
                y: 30
                height: 30
                tfontsize: 13
                width: 200
                tag: qsTr("列数")
                suffix: ""
                name_color: "white"
                value_color: "white"
                input_board_color: "white"
                para_name: "m_nArrayColumnNum"
                enable_value_lmt: 1
                max_value_lmt: 100
                min_value_lmt: 1
            }

        }


        //偏置类型
        Rectangle
        {
            id: rectOffsetType
            color: "#373737"
            anchors.topMargin: 15

            anchors.left: parent.left
            anchors.leftMargin: 1
            anchors.top: rectCount.bottom
            width: parent.width - 2
            height: 150

            Text
            {
                id: textOffsetType

                anchors.left: parent.left
                anchors.leftMargin: 15
                anchors.top: parent.top
                width: parent.width
                height: 30

                font.pixelSize: 14
                font.family: localFont.name

                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignLeft

                color: "#FFFFFF"
                text: qsTr("偏移类型")
            }


            JRadioButton{
                x:15
                y:44
                width:247
                height:40
                cell_width: 80
                cell_height: 40
                tspace: 20
                text_size: 16
                bk_color: "#00000000"
                tag_color: "white"
                radio_border_color:"lightgray"
                radio_sel_color: "white"
                para_name: "m_nArraySpaceType"
                models: [qsTr("偏移"),qsTr("间距")]
                onClick: {
                    var array_type = cpp_para.try_get_para("m_nArraySpaceType","0")
                    array_type = parseInt(array_type)
                    if(array_type===0){//偏移
                        row_size.visible = false
                        column_size.visible = false
                        row_offset.visible = true
                        column_offset.visible = true

                    }
                    else{
                        row_size.visible = true
                        column_size.visible = true
                        row_offset.visible = false
                        column_offset.visible = false

                    }
                }
            }


            JInput_Suffix {
                id: row_size
                x: 12
                y: 100
                height: 30
                width: 200
                tag: qsTr("行间距")
                suffix: "mm"
                name_color: "white"
                value_color: "white"
                input_board_color: "white"
                para_name: "m_dArrayRowSpace"
                enable_value_lmt: 1
                max_value_lmt: 10000
                min_value_lmt: 0
                Component.onCompleted: {
                    var array_type = cpp_para.try_get_para("m_nArraySpaceType","0")
                    array_type = parseInt(array_type)
                    if(array_type===0){//偏移
                        row_size.visible = false
                    }
                    else{
                        row_size.visible = true
                    }
                }

            }
            JInput_Suffix {
                id:column_size
                x: 223
                y: 100
                height: 30
                width: 200
                tag: qsTr("列间距")
                suffix: "mm"
                name_color: "white"
                value_color: "white"
                input_board_color: "white"
                para_name: "m_dArrayColumnSpace"
                enable_value_lmt: 1
                max_value_lmt: 10000
                min_value_lmt: 0
                Component.onCompleted: {
                    var array_type = cpp_para.try_get_para("m_nArraySpaceType","0")
                    array_type = parseInt(array_type)
                    if(array_type===0){//偏移
                        column_size.visible = false
                    }
                    else{
                        column_size.visible = true
                    }
                }
            }

            JInput_Suffix {
                id: row_offset
                x: 12
                y: 100
                height: 30
                width: 200
                tag: qsTr("行间隙")
                suffix: "mm"
                name_color: "white"
                value_color: "white"
                input_board_color: "white"
                para_name: "m_dArrayRowOffset"
                enable_value_lmt: 1
                max_value_lmt: 10000
                min_value_lmt: 0
                Component.onCompleted: {
                    var array_type = cpp_para.try_get_para("m_nArraySpaceType","0")
                    array_type = parseInt(array_type)
                    if(array_type===0){//偏移
                        row_offset.visible = true
                    }
                    else{
                        row_offset.visible = false
                    }
                }

            }
            JInput_Suffix {
                id:column_offset
                x: 223
                y: 100
                height: 30
                width: 200
                tag: qsTr("列间隙")
                suffix: "mm"
                name_color: "white"
                value_color: "white"
                input_board_color: "white"
                para_name: "m_dArrayColumnOffset"
                enable_value_lmt: 1
                max_value_lmt: 10000
                min_value_lmt: 0
                Component.onCompleted: {
                    var array_type = cpp_para.try_get_para("m_nArraySpaceType","0")
                    array_type = parseInt(array_type)
                    if(array_type===0){//偏移
                        column_offset.visible = true
                    }
                    else{
                        column_offset.visible = false
                    }
                }
            }
        }







        //行方向
        Rectangle
        {
            id: rectDirectH
            y: 328

            color: "#373737"

            anchors.left: parent.left
            anchors.leftMargin: 1
            anchors.top: rectOffsetType.bottom
            anchors.topMargin: 10
            width: parent.width/2 -2
            height: 80

            Text
            {
                id:textDirectH

                anchors.left: parent.left
                anchors.leftMargin: 15
                anchors.top: parent.top
                width: parent.width
                height: 30

                font.pixelSize: 14
                font.family: localFont.name

                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignLeft

                color: "#FFFFFF"
                text: qsTr("行方向")
            }
            JRadioButton{
                x:15
                y:32
                width:228
                height:40
                cell_width: 80
                cell_height: 40
                tspace: 20
                text_size: 16
                bk_color: "#00000000"
                tag_color: "white"
                radio_border_color:"lightgray"
                radio_sel_color: "white"
                para_name: "m_nArrayRowDir"
                models: [qsTr("向上"),qsTr("向下")]
            }

        }



        //列方向
        Rectangle
        {
            id: rectDirectV

            color: "#373737"

            anchors.left: rectDirectH.right
            anchors.top: rectDirectH.top
            width: parent.width/2-2
            height: 80

            Text
            {
                id:textDirectV

                anchors.left: parent.left
                anchors.leftMargin: 15
                anchors.top: parent.top
                width: parent.width
                height: 30

                font.pixelSize: 14
                font.family: localFont.name

                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignLeft

                color: "#FFFFFF"
                text: qsTr("列方向")
            }

            JRadioButton{
                x:22
                y:30
                width:228
                height:40
                cell_width: 80
                cell_height: 40
                tspace: 20
                text_size: 16
                bk_color: "#00000000"
                tag_color: "white"
                radio_border_color:"lightgray"
                radio_sel_color: "white"
                para_name: "m_nArrayColumnDir"
                models: [qsTr("向左"),qsTr("向右")]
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
                cpp_tool.send_cmd("ProcessCad2D","Qml##make_array##rectangle")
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
