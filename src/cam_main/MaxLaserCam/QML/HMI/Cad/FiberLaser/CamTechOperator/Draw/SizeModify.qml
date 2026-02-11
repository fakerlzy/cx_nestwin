import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Popup
{
    id: popWindow

    implicitWidth: 480
    implicitHeight: 36*5 + 200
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
                text: qsTr("修改尺寸")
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
            text: qsTr("该功能用于修改选中图形的尺寸，单位mm")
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
                id: editNewWidth
                anchors.left: editWidth.left
                anchors.top: editWidth.bottom
                anchors.topMargin: 12
                width: (parent.width - 80) / 2 + 40
                height: 24

                strDescribe: qsTr("请输入新尺寸W:")
                input.onFocusChanged: {
                    if(parseInt(input.text *1000) ===0){
                        input.text = editWidth.input.text
                    }

                    if(!btnLock.checked){
                        var ratio = mwidth/input.text
                        var resValue = (mheight/ratio).toFixed(3)
                        if(resValue!=="0.000"){
                            editNewHeight.input.text = resValue
                            mheight = editNewHeight.input.text
                            mwidth = input.text
                        }
                        else{
                            input.text = editWidth.input.text
                            mwidth = input.text
                        }
                    }
                    //cad_tool.set_selectsize_by_qml(mwidth,mheight,mcenx,mceny)
                }
                input.onTextChanged: {
                    if(!btnLock.checked && input.focus===true && input.text!=="" && input.text!=="0" && input.text!="0."){
                        var ratio = mwidth/input.text
                        var resValue = (mheight/ratio).toFixed(3)
                        if(resValue!=="0.000"){
                            editNewHeight.input.text = resValue
                            mheight = editNewHeight.input.text
                            mwidth = input.text
                        }
                        else{
                            input.text = editWidth.input.text
                            mwidth = input.text
                        }
                    }
                }

                input.onEditingFinished: {
                    if(parseInt(input.text *1000) ===0){
                        input.text = editWidth.input.text
                    }

                    if(!btnLock.checked){
                        var ratio = mwidth/input.text
                        var resValue = (mheight/ratio).toFixed(3)
                        if(resValue!=="0.000"){
                            editNewHeight.input.text = resValue
                            mheight = editNewHeight.input.text
                            mwidth = input.text
                        }
                        else{
                            input.text = editWidth.input.text
                            mwidth = input.text
                        }
                    }
                    //cad_tool.set_selectsize_by_qml(mwidth,mheight,mcenx,mceny)
                }
            }

            JColor_Icon{
                id: btnLock
                width: 24
                height: 24
                anchors.left: editNewWidth.right
                anchors.leftMargin: 18
                anchors.top: editNewWidth.top
                tips: qsTr("锁定比例")
                tips_pos: 1
                icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/manage_bar/lock.png"
                icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/manage_bar/unlock.png"
                icon_normal_color: "white"
                icon_checked_color: "white"
                offset: 1
                checkable: true
                enabled_hover: false
                onClick: {
                    textNormal.visible = !btnLock.checked
                    combNormalSize.visible = !btnLock.checked
                }
            }
            CamEdit_NumLine
            {
                id: editNewHeight
                anchors.left: btnLock.right
                anchors.leftMargin: 12
                anchors.top: btnLock.top
                width: (parent.width - 80) / 2 - 46
                height: 24

                strDescribe: qsTr("H:")
                input.onFocusChanged: {
                    if(parseInt(input.text *1000) ===0){
                        input.text = editHeight.input.text
                    }
                    if(!btnLock.checked){
                        var ratio = mheight/input.text
                        var resValue = (mwidth/ratio).toFixed(3)
                        if(resValue!=="0.000"){
                            editNewWidth.input.text = resValue
                            mwidth = editNewWidth.input.text
                            mheight = input.text
                        }
                        else{
                            input.text = editHeight.input.text
                            mheight = input.text
                        }
                    }
                    //cad_tool.set_selectsize_by_qml(mwidth,mheight,mcenx,mceny)
                }
                input.onTextChanged: {
                    if(!btnLock.checked && input.focus===true && input.text!=="" && input.text!=="0" && input.text!="0."){
                        var ratio = mheight/input.text
                        var resValue = (mwidth/ratio).toFixed(3)
                        if(resValue!=="0.000"){
                            editNewWidth.input.text = resValue
                            mwidth = editNewWidth.input.text
                            mheight = input.text
                        }
                        else{
                            input.text = editHeight.input.text
                            mheight = input.text
                        }
                    }
                }

                input.onEditingFinished: {
                    if(parseInt(input.text *1000) ===0){
                        input.text = editHeight.input.text
                    }

                    if(!btnLock.checked){
                        var ratio = mheight/input.text
                        var resValue = (mwidth/ratio).toFixed(3)
                        if(resValue!=="0.000"){
                            editNewWidth.input.text = resValue
                            mwidth = editNewWidth.input.text
                            mheight = input.text
                        }
                        else{
                            input.text = editHeight.input.text
                            mheight = input.text
                        }
                    }
                    //cad_tool.set_selectsize_by_qml(mwidth,mheight,mcenx,mceny)
                }
            }


            Text
            {
                id: textNormal
                anchors.left: editNewWidth.left
                anchors.top: editNewWidth.bottom
                anchors.topMargin: 12
                width: 48
                height: 24

                verticalAlignment: Text.AlignVCenter

                font.pixelSize: 14
                font.family: "黑体"
                color: "#FFFFFF"

                text: qsTr("常用尺寸:")
            }

            CamButton_Combo
            {
                id: combNormalSize

                width: parent.width - 64 * 2
                height: 24
                anchors.left: textNormal.right
                anchors.leftMargin: 48
                anchors.top: textNormal.top
                icon_src: ""
                icon_checked_src: ""
                bAllowChoose: true
                strText: qsTr("请选择")

                Component.onCompleted:
                {
                    button_width = 0
                    combNormalSize.insertItem(qsTr("请选择"), false)
                    combNormalSize.insertItem(qsTr("20mm"), false)
                    combNormalSize.insertItem(qsTr("50mm"), false)
                    combNormalSize.insertItem(qsTr("100mm"), false)
                    combNormalSize.insertItem(qsTr("200mm"), false)
                    combNormalSize.insertItem(qsTr("0.5倍"), false)
                    combNormalSize.insertItem(qsTr("2倍"), false)
                    combNormalSize.insertItem(qsTr("4倍"), false)
                    combNormalSize.insertItem(qsTr("8倍"), false)
                    combNormalSize.insertItem(qsTr("10倍"), false)
                }

                onCurrentSelectChange:
                {
                    if(iSelectIndex === 0)
                    {
                        editNewWidth.input.text = editWidth.input.text
                        strText = qsTr("请选择")
                    }
                    else if(iSelectIndex === 1)
                    {
                        editNewWidth.input.text = 20
                        strText = qsTr("20mm")
                    }
                    else if(iSelectIndex === 2)
                    {
                        editNewWidth.input.text = 50
                        strText = qsTr("50mm")
                    }
                    else if(iSelectIndex === 3)
                    {
                        editNewWidth.input.text = 100
                        strText = qsTr("100mm")
                    }
                    else if(iSelectIndex === 4)
                    {
                        editNewWidth.input.text = 200
                        strText = qsTr("200mm")
                    }
                    else if(iSelectIndex === 5)
                    {
                        editNewWidth.input.text = (editWidth.input.text * 0.5).toFixed(3)
                        strText = qsTr("0.5倍")
                    }
                    else if(iSelectIndex === 6)
                    {
                        editNewWidth.input.text = (editWidth.input.text * 2).toFixed(3)
                        strText = qsTr("2倍")
                    }
                    else if(iSelectIndex === 7)
                    {
                        editNewWidth.input.text = (editWidth.input.text * 4).toFixed(3)
                        strText = qsTr("4倍")
                    }
                    else if(iSelectIndex === 8)
                    {
                        editNewWidth.input.text = (editWidth.input.text * 8).toFixed(3)
                        strText = qsTr("8倍")
                    }
                    else if(iSelectIndex === 9)
                    {
                        editNewWidth.input.text = (editWidth.input.text * 10).toFixed(3)
                        strText = qsTr("10倍")
                    }
                    mwidth = editNewWidth.input.text
                    var ratio = mwidth/editWidth.input.text
                    editNewHeight.input.text = (editHeight.input.text*ratio).toFixed(3)
                    mheight = editNewHeight.input.text

                    combNormalSize.resetComboStyle()
                }
            }

            Text
            {
                id: textCenter
                anchors.left: textNormal.left
                anchors.top: textNormal.bottom
                anchors.topMargin: 12
                width: 48
                height: 24

                verticalAlignment: Text.AlignVCenter

                font.pixelSize: 14
                font.family: "黑体"
                color: "#FFFFFF"

                text: qsTr("缩放中心")
            }

            Rectangle
            {
                anchors.left: editWidth.left
                anchors.right: editHeight.right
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
                    para_name: "m_nScaleOrigin"
                    models: [qsTr("左上"),qsTr("上"),qsTr("右上"),qsTr("左"),qsTr("中"),qsTr("右"),qsTr("左下"),qsTr("下"),qsTr("右下")]
                }

            }
        }

        JCheckBox
        {
            id: checkUseTech
            anchors.left: rectSize.left
            anchors.top: btnOk.top
            width: 106
            height: 24
            tag_color: "white"
            tag: qsTr("不计算工艺")
            para_name: "m_nCalcRectWithoutTech"
            onClick: {
                cpp_tool.send_cmd("ProcessCad2D","Qml##cal_sel_rect")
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
                if(parseInt(editNewWidth.input.text*1000)===0 || parseInt(editNewHeight.input.text*1000)===0){
                    editNewHeight.input.text = editHeight.input.text
                    editNewWidth.input.text = editWidth.input.text
                }

                var nScaleOrigin = cpp_para.try_get_para("m_nScaleOrigin","0")
                cpp_tool.send_cmd("ProcessCad2D","Qml##cal_sel_rect")
                cpp_tool.send_cmd("ProcessCad2D","Qml##size_modify##"+editNewWidth.input.text+"##" + editNewHeight.input.text +"##"+ nScaleOrigin)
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

            editNewWidth.input.text = dWidth.toFixed(3)
            editNewHeight.input.text = dHeight.toFixed(3)

            mcenx=dCenX
            mceny=dCenY

            mwidth=dWidth
            mheight=dHeight


        }

    }
}
