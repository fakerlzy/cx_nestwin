import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Popup
{
    id: popWindow

    implicitWidth: 640
    implicitHeight: 350
    x: (parent.width-width)*0.5
    y: (parent.height-height)*0.5
    visible: true
    modal: true
    closePolicy: Popup.NoAutoClose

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
                text: qsTr("智能排序")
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
            text: qsTr("本功能设置待切图纸切割顺序")
        }

        CamSpaceLine
        {
            id: lineSpace
            anchors.left: textDescribe.left
            anchors.top: textDescribe.bottom
            width: parent.width-20
            height: 2
            anchors.leftMargin: -8
            anchors.topMargin: -2
        }

        Item
        {
            id: rectSet
            anchors.left: lineSpace.left
            anchors.top: lineSpace.bottom
            width: 326
            height: 76

            JCheckBox
            {
                id: sortBetween
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.topMargin: 9
                width: 144
                height: 24
                anchors.leftMargin: 0
                tag_color: "white"
                para_name: "m_nEnablePieceOutsideSort"
                tag: qsTr("零件间排序")
                onClick: {
                    update_ctrl_std()
                }
            }
            CamButton_Combo_Radio
            {
                id: btnBetween

                width: 150
                height: 30
                anchors.leftMargin: 0
                anchors.topMargin: -3
                anchors.left: sortBetween.right
                anchors.top: sortBetween.top
                para_name: "m_nPieceOutsideSortType"
                bAllowChoose: true
                border_width: 1
                colorBorderNormal: "white"
                strText: ""
                Component.onCompleted:
                {
                    btnBetween.insertItem(qsTr("栅格排序"), false)
                    btnBetween.insertItem(qsTr("局部空移最短路径"), false)
                    btnBetween.insertItem(qsTr("小图优先"), false)
                    btnBetween.insertItem(qsTr("从内到外"), false)
                    btnBetween.insertItem(qsTr("从左到右"), false)
                    btnBetween.insertItem(qsTr("从右到左"), false)
                    btnBetween.insertItem(qsTr("从上到下"), false)
                    btnBetween.insertItem(qsTr("从下到上"), false)
                    btnBetween.insertItem(qsTr("顺时针"), false)
                    btnBetween.insertItem(qsTr("逆时针"), false)

                    var tindex = cpp_para.try_get_para("m_nPieceOutsideSortType","0")
                    update_com_text(tindex)
                    update_ctrl_std()


                }

                onCurrentSelectChange:
                {


                    cpp_para.set_para("m_nPieceOutsideSortType",iSelectIndex)
                    update_com_text(iSelectIndex)
                    update_ctrl_std()

                    btnBetween.resetComboStyle()
                }
            }

            JCheckBox
            {
                id: sortIn
                anchors.left: sortBetween.left
                anchors.top: sortBetween.bottom
                anchors.topMargin: 20
                width: 144
                height: 24
                anchors.leftMargin: 0

                tag_color: "white"
                para_name: "m_nEnablePieceInsideSort"
                tag: qsTr("零件内排序")
                onClick: {
                    update_ctrl_std()
                }
            }
            CamButton_Combo_Radio
            {
                id: btnIn

                width: 150
                height: 30
                anchors.leftMargin: 0
                anchors.topMargin: -2
                anchors.left: sortIn.right
                anchors.top: sortIn.top
                para_name: "m_nPieceInsideSortType"
                bAllowChoose: true
                border_width: 1
                colorBorderNormal: "white"
                strText: ""
                Component.onCompleted:
                {
                    btnIn.insertItem(qsTr("局部空移最短路径"), false)
                    btnIn.insertItem(qsTr("小图优先"), false)
                    btnIn.insertItem(qsTr("从内到外"), false)
                    btnIn.insertItem(qsTr("从左到右"), false)
                    btnIn.insertItem(qsTr("从右到左"), false)
                    btnIn.insertItem(qsTr("从上到下"), false)
                    btnIn.insertItem(qsTr("从下到上"), false)
                    btnIn.insertItem(qsTr("顺时针"), false)
                    btnIn.insertItem(qsTr("逆时针"), false)

                    var tindex = cpp_para.try_get_para("m_nPieceInsideSortType","0")
                    update_com_text(tindex)
                }

                onCurrentSelectChange:
                {
                    cpp_para.set_para("m_nPieceInsideSortType",iSelectIndex)
                    update_com_text(iSelectIndex)

                    btnIn.resetComboStyle()
                }
            }

            Text
            {
                id: textPath
                anchors.left: sortIn.left
                anchors.top: sortIn.bottom
                anchors.topMargin: 20
                width: 100
                height: 30

                font.pixelSize: 14
                font.family: localFont.name

                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignLeft

                color: "#FFFFFF"
                text: qsTr("路径优化")
            }
            CamSpaceLine
            {
                id: textPathlineSpace
                anchors.left: textPath.left
                anchors.top: textPath.bottom
                width: 300
                height: 0
            }


            JCheckBox
            {
                id: allowChangeStart
                anchors.left: textPath.left
                anchors.top: textPath.bottom
                anchors.topMargin: 6
                width: 200
                height: 24
                tag_color: "white"
                para_name: "m_nDisableChangeCutDir"
                tag: qsTr("禁止改变切割方向")
            }
            Text
            {
                id: textStart
                anchors.left: allowChangeStart.left
                anchors.top: allowChangeStart.bottom
                width: 100
                height: 30

                font.pixelSize: 14
                font.family: localFont.name

                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignLeft

                color: "#FFFFFF"
                text: qsTr("优化起点")
            }
            JCheckBox
            {
                id: outSide
                anchors.left: textStart.right
                anchors.top: textStart.top
                anchors.topMargin: 6
                width: 100
                height: 24
                tag_color: "white"
                para_name: "m_nSmartSortOutsideFrame"
                tag: qsTr("外轮廓")
                onClick: {

                }
            }
            JCheckBox
            {
                id: inSide
                anchors.left: outSide.left
                anchors.top: outSide.bottom
                anchors.topMargin: 6
                width: 100
                height: 24
                tag_color: "white"
                para_name: "m_nSmartSortInsideFrame"
                tag: qsTr("内轮廓")
                onClick: {

                }
            }
            JRadioButton{
                id:radiotChangeStartType
                anchors.topMargin: 10
                anchors.top: inSide.bottom
                anchors.left: textStart.left
                width: 300
                height: 40
                cell_width: 150
                cell_height: 40
                tspace: 20
                text_size: 16
                bk_color: "#00000000"
                tag_color: "white"
                radio_border_color:"lightgray"
                radio_sel_color: "white"
                para_name: "m_nChangeStartPtType"
                models: [qsTr("蛙跳优化起点"),qsTr("避障优化起点")]
            }
            CamSpaceLine {
                id: textPathlineSpace1
                x: 327
                y: 21
                width: 275
                height: 0
                anchors.top: textPath.bottom
                anchors.left: textPath.left
            }
        }

        Item
        {
            id: rectSortGrid
            anchors.left: rectSet.right
            anchors.top: rectSet.top
            width: 297
            height: 194

            Text
            {
                id: textGridParam
                anchors.left: rectSortGrid.left
                anchors.top: rectSortGrid.top
                width: parent.width
                height: 30

                font.pixelSize: 14
                font.family: localFont.name

                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignLeft

                color: "#FFFFFF"
                text: qsTr("栅格排序参数")
            }

            Text
            {
                id: textDirect
                anchors.left: textGridParam.left
                anchors.top: textGridParam.bottom
                anchors.topMargin: 6
                width: parent.width / 3
                height: 30

                font.pixelSize: 14
                font.family: localFont.name

                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignLeft

                color: "#FFFFFF"
                text: qsTr("划分方向")
            }
            JRadioButton{
                id:radiotDirectType
                anchors.topMargin: 10
                anchors.left: textDirect.right
                anchors.leftMargin: 15
                anchors.right: textGridParam.right
                anchors.rightMargin: 15
                anchors.top: textDirect.top
                cell_width: 80
                cell_height: 40
                tspace: 20
                text_size: 16
                bk_color: "#00000000"
                tag_color: "white"
                radio_border_color:"lightgray"
                radio_sel_color: "white"
                para_name: "m_nGridSortDir"
                models: [qsTr("水平"),qsTr("垂直")]
            }


            CamEdit_NumLine
            {
                id: areaSpace

                anchors.left: textDirect.left
                anchors.top: textDirect.bottom
                anchors.topMargin: 14
                width: 200
                height: 30
                anchors.leftMargin: 0
                para_name: "m_dGridSortZoneSize"
                strDescribe: qsTr("区域间距(mm)")
            }

            Text
            {
                id: textPathType
                anchors.left: areaSpace.left
                anchors.top: areaSpace.bottom
                anchors.topMargin: 10
                width: parent.width / 3
                height: 30

                font.pixelSize: 14
                font.family: localFont.name

                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignLeft

                color: "#FFFFFF"
                text: qsTr("路径类型")
                anchors.leftMargin: 0
            }
            JRadioButton{
                id:radiotPath
                anchors.topMargin: 8
                anchors.left: textPathType.right
                anchors.leftMargin: 15
                anchors.right: textGridParam.right
                anchors.rightMargin: 15
                anchors.top: textPathType.top
                cell_width: 80
                cell_height: 40
                tspace: 20
                text_size: 16
                bk_color: "#00000000"
                tag_color: "white"
                radio_border_color:"lightgray"
                radio_sel_color: "white"
                para_name: "m_nGridSortRouteStyle"
                models: [qsTr("迂回"),qsTr("Z字型")]
            }



            JCheckBox
            {
                id: cutSpace
                anchors.left: textPathType.left
                anchors.top: textPathType.bottom
                anchors.topMargin: 6
                width: 117
                height: 24
                tag_color: "white"
                para_name: "m_nEnableIntervalCut"
                tag: qsTr("间隔切割")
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
                cpp_tool.send_cmd("ProcessCad2D","Qml##sort##smart")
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

    //控件间的使能配合
    function update_ctrl_std(){
        var tindex = cpp_para.try_get_para("m_nPieceOutsideSortType","0")
        var nEnablePieceOutsideSort = parseInt(cpp_para.try_get_para("m_nEnablePieceOutsideSort","0"))
        var nEnablePieceInsideSort = parseInt(cpp_para.try_get_para("m_nEnablePieceInsideSort","0"))
        var nIndex = parseInt(tindex)
        if(nIndex===0 && (nEnablePieceOutsideSort)===1){
            rectSortGrid.enabled = true
            textGridParam.text = qsTr("栅格排序参数已启用")
            textGridParam.color = "white"
            textDirect.color = "white"
            textPathType.color = "white"
            areaSpace.tag_color = "white"
        }
        else{
            rectSortGrid.enabled = false
            textGridParam.text = qsTr("栅格排序参数已禁用")
            textGridParam.color = "gray"
            textDirect.color = "gray"
            textPathType.color = "gray"
            areaSpace.tag_color = "gray"
        }
        if(nEnablePieceOutsideSort===0){
            outSide.enabled = false

        }
        else{
            outSide.enabled = true
        }
        btnBetween.enabled = outSide.enabled
        if(nEnablePieceInsideSort===0){
            inSide.enabled = false
        }
        else{
            inSide.enabled = true
        }
        btnIn.enabled = inSide.enabled
        if(nEnablePieceInsideSort===0&&nEnablePieceOutsideSort===0){
            allowChangeStart.enabled = false
        }
        else{
            allowChangeStart.enabled = true
        }
    }
}
