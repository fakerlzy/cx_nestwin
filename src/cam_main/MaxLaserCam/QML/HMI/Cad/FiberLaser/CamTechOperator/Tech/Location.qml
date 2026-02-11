import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Popup
{
    id: popWindow

    implicitWidth: 400
    implicitHeight: 700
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
                text: qsTr("停靠")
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

            font.pixelSize: 14
            font.family: localFont.name

            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignLeft

            color: "#FFFFFF"
            text: qsTr("该功能用于设置激光头相对于整个加工图形的停靠位置")
        }

        CamSpaceLine
        {
            id: lineSpace
            anchors.left: textDescribe.left
            anchors.top: textDescribe.bottom
            width: parent.width - 15 * 2
            height: 2
        }

        Rectangle{
            id:stopPos
            anchors.left: lineSpace.left
            anchors.top: lineSpace.bottom
            width: 350
            height: 291
            color: "#00000000"
            anchors.leftMargin: 6
            anchors.topMargin: 12
            border.color: "gray"
            border.width: 1
            property var para_name: "m_nStopPosCoorTypeIndex"
            CamButton_Radio
            {
                id: radioDirect
                x: 6
                y: 20
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.topMargin: 6
                width: 117
                height: 24
                anchors.leftMargin: 9

                strText: qsTr("停靠相对位置")
                onBtnClicked:
                {
                    radioDirect.setCheck(true)

                    nCoorTypeIndex = 0
                    cpp_para.set_para(stopPos.para_name, nCoorTypeIndex) //进行参数永久化存储
                    radioMouse.setCheck(false)

                    radio_rectLocal.enabled = true
                    radio_rectLocal.tag_color= "white"
                    radio_rectLocal.radio_border_color="lightgray"
                    radio_rectLocal.radio_sel_color= "white"


                    tstopposX.enabled = false
                    tstopposY.enabled = false
                    stopPosGetCur.enabled = false
                    stopPosGetMouse.enabled = false

                    var tColor = "gray"
                    tstopposX.name_color = tColor
                    tstopposX.value_color = tColor
                    tstopposY.name_color = tColor
                    tstopposY.value_color = tColor

                    stopPosGetCur.color = tColor
                    stopPosGetMouse.color = tColor
                    stopPosGetCur.bkcolor = tColor
                    stopPosGetMouse.bkcolor = tColor

                    //根据相对位置计算出新的停靠坐标
                    var tCoorTypeIndex = cpp_para.try_get_para("m_nStopPosCoorTypeIndex","0")
                    var nLocationPosType = cpp_para.try_get_para("m_nLocationPosType","0")

                    cpp_tool.send_cmd("ProcessCad2D","Qml##location##set_location##" + tCoorTypeIndex+"##"+nLocationPosType)

                }

            }


            Rectangle
            {
                id: rectLocalGroup

                anchors.left: radioDirect.left
                anchors.right: parent.right
                anchors.top: radioDirect.bottom
                height: 108
                color: "#373737"
                anchors.rightMargin: 20
                anchors.leftMargin: 0
                anchors.topMargin: 12
                border.color: "#BBBBBB"
                border.width: 1

                JRadioButton{
                    id:radio_rectLocal
                    anchors.fill: parent
                    anchors.margins: 5
                    anchors.rightMargin: -10
                    anchors.leftMargin: 20
                    anchors.topMargin: 13
                    cell_width: (parent.width-15) / 3
                    cell_height: 30
                    tspace: 5
                    text_size: 12

                    bk_color: "#00000000"
                    tag_color: "white"
                    radio_border_color:"lightgray"
                    radio_sel_color: "white"
                    para_name: "m_nLocationPosType"
                    models: [qsTr("左上"),qsTr("上"),qsTr("右上"),qsTr("左"),qsTr("中"),qsTr("右"),qsTr("左下"),qsTr("下"),qsTr("右下")]

                    onClick: {
                        //根据相对位置计算出新的停靠坐标
                        var tCoorTypeIndex = cpp_para.try_get_para("m_nStopPosCoorTypeIndex","0")
                        var nLocationPosType = cpp_para.try_get_para("m_nLocationPosType","0")

                        cpp_tool.send_cmd("ProcessCad2D","Qml##location##set_location##" + tCoorTypeIndex+"##"+nLocationPosType)

                    }
                }

            }


            CamButton_Radio
            {
                id: radioMouse
                x: 12
                y: 173
                anchors.left: radioDirect.left
                anchors.top: rectLocalGroup.bottom
                anchors.topMargin: 17
                anchors.right: radioDirect.right
                height: 24
                anchors.leftMargin: 0

                strText: qsTr("停靠绝对位置")
                onBtnClicked:
                {
                    radioMouse.setCheck(true)
                    nCoorTypeIndex = 1
                    cpp_para.set_para(stopPos.para_name, nCoorTypeIndex) //进行参数永久化存储
                    radioDirect.setCheck(false)

                    radio_rectLocal.enabled = false
                    radio_rectLocal.tag_color= "gray"
                    radio_rectLocal.radio_border_color="lightgray"
                    radio_rectLocal.radio_sel_color= "gray"


                    tstopposX.enabled = true
                    tstopposY.enabled = true
                    stopPosGetCur.enabled = true
                    stopPosGetMouse.enabled = true

                    var tColor = "white"
                    tstopposX.name_color = tColor
                    tstopposX.value_color = tColor
                    tstopposY.name_color = tColor
                    tstopposY.value_color = tColor

                    stopPosGetCur.color = "#dddddd"
                    stopPosGetMouse.color = "#dddddd"
                    stopPosGetCur.bkcolor = "#dddddd"
                    stopPosGetMouse.bkcolor = "#dddddd"


                }
            }

            JInput_Suffix{
                id:tstopposX
                x: 124
                y: 166
                width: 236
                height: 30
                para_name: "m_dStopPosX"
                tag: qsTr("停靠点X")
                value_color: "white"
                name_color: "white"
                suffix: "mm"
            }
            JInput_Suffix{
                id:tstopposY
                x: 125
                y: 201
                width: 236
                height: 30
                para_name: "m_dStopPosY"
                tag: qsTr("停靠点Y")
                value_color: "white"
                name_color: "white"
                suffix: "mm"
            }
            JButton_Text{
                id:stopPosGetCur
                x: 27
                y: 255
                width: 144
                height: 28
                radius: 1
                font_pSize: 12
                btn_text: qsTr("获取当前位置为停靠点")
                onClick: {
                    cpp_para.set_para("m_dStopPosX", curPosX) //
                    cpp_para.set_para("m_dStopPosY", curPosY) //
                    tstopposX.textInput.text = curPosX
                    tstopposY.textInput.text = curPosY

                }
            }
            JButton_Text{
                id:stopPosGetMouse
                x: 195
                y: 254
                width: 144
                height: 30
                radius: 1
                font_pSize: 12
                btn_text: qsTr("鼠标点击获取停靠点")
                onClick: {
                    cpp_tool.send_cmd("ProcessCad2D","Qml##location##set_stop_pos")
                    popWindow.close()

                }
            }

        }

        Rectangle{
            id:startPos
            anchors.left: lineSpace.left
            anchors.top: stopPos.bottom
            width: 350
            height: 143
            color: "#00000000"
            anchors.leftMargin: 6
            anchors.topMargin: 12
            border.color: "gray"
            border.width: 1







            JInput_Suffix{
                id:tstartposX
                x: 127
                y: 8
                width: 236
                height: 30
                para_name: "m_dMovePosX"
                tag: qsTr("定位点X")
                value_color: "white"
                name_color: "white"
                suffix: "mm"
            }
            JInput_Suffix{
                id:tstartposY
                x: 128
                y: 43
                width: 236
                height: 30
                para_name: "m_dMovePosY"
                tag: qsTr("定位点Y")
                value_color: "white"
                name_color: "white"
                suffix: "mm"
            }
            JButton_Text{
                id:startPosGetCur
                x: 30
                y: 97
                width: 144
                height: 28
                radius: 1
                font_pSize: 12
                btn_text: qsTr("获取当前位置为定位点")
                onClick: {
                    cpp_para.set_para("m_dMovePosX", curPosX) //
                    cpp_para.set_para("m_dMovePosY", curPosY) //
                    tstartposX.textInput.text = curPosX
                    tstartposY.textInput.text = curPosY

                }
            }
            JButton_Text{
                id:startPosGetMouse
                x: 198
                y: 96
                width: 144
                height: 30
                radius: 1
                font_pSize: 12
                btn_text: qsTr("鼠标点击获取定位点")
                onClick: {
                    cpp_tool.send_cmd("ProcessCad2D","Qml##location##set_move_pos")
                    popWindow.close()

                }
            }

        }

        JComboBox_Text{
            id:stopPosCombo
            x: 88
            y: 548
            width: 284
            height: 35
            text_width: 100
            text_color: "white"
            border_color: "white"
            tag: qsTr("加工完回到:")
            para_name: "m_nFinishPosIndex"
            box.model: [qsTr("停靠点"),qsTr("定位点"), qsTr("原点")]
            onIndex_change:{
                var nStartPosIndex = parseInt(cpp_para.try_get_para("m_nStartPosIndex","0"))

                if(stopPosCombo.box.currentIndex===0 || nStartPosIndex===0){
                    enable_stop_pos(true)
                }
                else{
                    enable_stop_pos(false)
                }

                if(stopPosCombo.box.currentIndex===1 ||nStartPosIndex===1){
                    enable_move_pos(true)
                }
                else{
                    enable_move_pos(false)
                }
            }
        }

        JComboBox_Text{
            id:startPosCombo
            x: 88
            y: 588
            width: 284
            height: 35
            text_width: 100
            text_color: "white"
            border_color: "white"
            tag: qsTr("启动加工位置:")
            para_name: "m_nStartPosIndex"
            box.model: [qsTr("停靠点"),qsTr("定位点"), qsTr("绝对坐标")]
            onIndex_change: {
                var nFinishPosIndex = parseInt(cpp_para.try_get_para("m_nFinishPosIndex","0"))
                if(startPosCombo.box.currentIndex===0 || nFinishPosIndex===0){
                    enable_stop_pos(true)
                }
                else{
                    enable_stop_pos(false)
                }

                if(startPosCombo.box.currentIndex===1 ||nFinishPosIndex===1){
                    enable_move_pos(true)
                }
                else{
                    enable_move_pos(false)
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

                var nFinishPosIndex = parseInt(cpp_para.try_get_para("m_nFinishPosIndex","0"))
                if(nFinishPosIndex===0){
                    enable_stop_pos(true)
                }
                else{
                    enable_stop_pos(false)
                }
                var nStartPosIndex = parseInt(cpp_para.try_get_para("m_nStartPosIndex","0"))
                if(nStartPosIndex===0){
                    enable_move_pos(true)
                }
                else{
                    enable_move_pos(false)
                }

                var tCoorTypeIndex = parseInt(cpp_para.try_get_para("m_nStopPosCoorTypeIndex","0"))
                var nLocationPosType = cpp_para.try_get_para("m_nLocationPosType","0")
                if(tCoorTypeIndex===0){
                    cpp_tool.send_cmd("ProcessCad2D","Qml##location##set_location##" + tCoorTypeIndex+"##"+nLocationPosType)
                }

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


        Component.onCompleted:
        {



        }

    }
    function enable_stop_pos(bEnable){
        stopPos.enabled = bEnable
        var tColor = "gray"

        if(bEnable){
            nCoorTypeIndex = parseInt(cpp_para.try_get_para(stopPos.para_name,"0"))
            if(nCoorTypeIndex === 0)
            {
                radioDirect.setCheck(true)
                radioMouse.setCheck(false)
                radio_rectLocal.enabled = true
                radio_rectLocal.tag_color= "white"
                radio_rectLocal.radio_border_color="lightgray"
                radio_rectLocal.radio_sel_color= "white"


                tstopposX.enabled = false
                tstopposY.enabled = false
                stopPosGetCur.enabled = false
                stopPosGetMouse.enabled = false
                tColor = "gray"
                tstopposX.name_color = tColor
                tstopposX.value_color = tColor
                tstopposY.name_color = tColor
                tstopposY.value_color = tColor

                stopPosGetCur.color = tColor
                stopPosGetMouse.color = tColor
                stopPosGetCur.bkcolor = tColor
                stopPosGetMouse.bkcolor = tColor
            }
            else if(nCoorTypeIndex === 1)
            {
                radioMouse.setCheck(true)
                radioDirect.setCheck(false)
                radio_rectLocal.enabled = false
                radio_rectLocal.tag_color= "gray"
                radio_rectLocal.radio_border_color="lightgray"
                radio_rectLocal.radio_sel_color= "gray"

                tstopposX.enabled = true
                tstopposY.enabled = true
                stopPosGetCur.enabled = true
                stopPosGetMouse.enabled = true
                tColor = "white"
                tstopposX.name_color = tColor
                tstopposX.value_color = tColor
                tstopposY.name_color = tColor
                tstopposY.value_color = tColor

                stopPosGetCur.color = tColor
                stopPosGetMouse.color = tColor
                stopPosGetCur.bkcolor = tColor
                stopPosGetMouse.bkcolor = tColor
            }

            tColor = "white"
            radioDirect.colorText = tColor
            radioMouse.colorText = tColor

        }
        else{
            tColor = "gray"
            radio_rectLocal.enabled = false
            radio_rectLocal.tag_color= tColor
            radio_rectLocal.radio_border_color="lightgray"
            radio_rectLocal.radio_sel_color= tColor

            radioDirect.colorText = tColor
            radioMouse.colorText = tColor

            tstopposX.enabled = false
            tstopposY.enabled = false
            stopPosGetCur.enabled = false
            stopPosGetMouse.enabled = false

            tstopposX.name_color = tColor
            tstopposX.value_color = tColor
            tstopposY.name_color = tColor
            tstopposY.value_color = tColor

            stopPosGetCur.color = tColor
            stopPosGetMouse.color = tColor
            stopPosGetCur.bkcolor = tColor
            stopPosGetMouse.bkcolor = tColor

        }
    }
    function enable_move_pos(bEnable){
        var tColor = bEnable?"white":"gray"
        tstartposX.enabled = bEnable
        tstartposY.enabled = bEnable
        startPosGetCur.enabled = bEnable
        startPosGetMouse.enabled = bEnable

        tstartposX.name_color = tColor
        tstartposX.value_color = tColor
        tstartposY.name_color = tColor
        tstartposY.value_color = tColor

        startPosGetCur.color = tColor
        startPosGetMouse.color = tColor
        startPosGetCur.bkcolor = tColor
        startPosGetMouse.bkcolor = tColor

    }

}
