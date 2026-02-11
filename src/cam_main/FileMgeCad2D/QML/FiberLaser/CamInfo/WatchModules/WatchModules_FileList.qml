import QtQuick 2.12
import QtQuick.Window 2.2
import QtQuick.Controls 2.2
//import Qt.labs.platform 1.0
import Qt.labs.folderlistmodel 2.1
import JHQML 1.0
import YS.FileMgeCad2D 1.0

import "../../../FiberLaser/CamTechOperator"
import "../../../FiberLaser/Layer"
Popup {
    id: popWindow


    implicitWidth: 1024
    implicitHeight: 600
    x: (parent.width-width)*0.5
    y: (parent.height-height)*0.5
    visible: true
    modal: true
    closePolicy: Popup.NoAutoClose

    Behavior on width { PropertyAnimation {duration: 200} }
    Behavior on height { PropertyAnimation {duration: 200} }

    property var iSearchHeight: 20
    property var strDisk: cpp_main.tool_GetDiskName()
    property var strSelectPath:   cpp_main.tool_GetSelPath() //"file:///"
    property var strSelectName: ""

    property var techWinHeight: 100
    property var layerWinWidth: 32

    property var strProgressValue: 0.75
    property var progressWidth: 200
    property var progressHeight: 24

    signal signal_ImportSelectFile(string strFilePath)
    signal signalQml_PathChanged(string strNewPath)

//    MouseArea{
//        anchors.fill: parent
//        property real startX:0
//        property real startY:0
//        property real startWidth:parent.width
//        property real startHeight:parent.height
//        property bool isResizing:false
//        onPressed: {
//            startX=mouse.x
//            startY = mouse.y
//            isResizing = true
//        }
//        onPositionChanged: {
//            if(isResizing){
//                var dx = mouse.x - startX
//                var dy = mouse.y - startY
//                if(mouse.x <10 && mouse.y <10){//左上角缩放
//                    parent.width = Math.max(50,startWidth - dx)
//                    parent.height = Math.max(50,startHeight - dy)
//                }
//                else if(mouse.x>parent.width -10 && mouse.y<10){//右上角缩放
//                    parent.width = Math.max(50,startWidth + dx)
//                    parent.height = Math.max(50,startHeight - dy)
//                }
//                else if(mouse.x<10 && mouse.y> parent.height - 10){//左下角缩放
//                    parent.width = Math.max(50,startWidth - dx)
//                    parent.height = Math.max(50,startHeight + dy)
//                }
//                else if(mouse.x> parent.width-10 && mouse.y> parent.height - 10){//右下角缩放
//                    parent.width = Math.max(50,startWidth + dx)
//                    parent.height = Math.max(50,startHeight + dy)
//                }
//                else{//普通拖动移动Popup位置，不是缩放操作
//                    isResizing = false //重置为普通拖动状态，避免误判为缩放状态
//                }
//            }
//        }
//    }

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
                text: qsTr("导入图形")
                color: "#FFFFFF"
                font.family: localFont.name
                font.pixelSize: 16

                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignLeft
                anchors.fill: parent
                anchors.leftMargin: 5
                Component.onCompleted: {
                    if(m_para.import_file_type===0){
                        titleText.text = qsTr("导入零件")
                    }
                    else if(m_para.import_file_type===1){
                        titleText.text = qsTr("导入板材")
                    }
                    else if(m_para.import_file_type===2){
                        titleText.text = qsTr("导入模板")
                    }
                    else if(m_para.import_file_type===3){
                        titleText.text = qsTr("导入加工图形")
                    }
                    else if(m_para.import_file_type===4){
                        titleText.text = qsTr("导入套料图形")
                    }
                    else if(m_para.import_file_type===5){
                        titleText.text = qsTr("导入模板编辑")
                    }
                    else if(m_para.import_file_type===6){
                        titleText.text = qsTr("打开文件")
                    }
                }
            }


            CamProgressBar
            {
                id: workProgress
                anchors.right: btnType_professional.left
                anchors.rightMargin: 5
                anchors.verticalCenter: parent.verticalCenter
                width: progressWidth
                height: progressHeight

                Connections {
                    target: cpp_signal
                    onUpdate_function_progress:{
                        workProgress.progress_value = value
                        if(value>=1.0){
                            console.log("FileMgeCad2D算法执行完成")

                        }
                    }
                }
            }
            //按钮栏
            CamButton_Normal
            {
                id: btnType_professional
                width: 56
                height: 24
                anchors.right: parent.right
                anchors.rightMargin: 6
                anchors.top: title.top
                anchors.topMargin: 6
                visible: false
                strText: qsTr("专业的")

                onBtnClicked:
                {
                    if(btnType_simple.visible === false){
                        btnType_simple.visible = true
                        btnType_professional.visible = false

                        popWindow.width = popWindow.parent.width
                        popWindow.height = popWindow.parent.height

                    }

                }
            }
            //按钮栏
            CamButton_Normal
            {
                id: btnType_simple
                width: 56
                height: 24
                anchors.right: parent.right
                anchors.rightMargin: 6
                anchors.top: title.top
                anchors.topMargin: 6
                visible: false
                strText: qsTr("简易的")

                onBtnClicked:
                {

                    if(btnType_professional.visible === false){
                        btnType_professional.visible = true
                        btnType_simple.visible = false
                        popWindow.width = 1024
                        popWindow.height = 600
                    }

                }
            }

            MouseArea
            {
                //hoverEnabled: true
                focus: true
                anchors.fill: parent
                anchors.rightMargin: 60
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

        CamTechOperator
        {
            id: camTech
            x: 1
            anchors.top: title.bottom
            width: parent.width-2
            height: btnType_simple.visible?techWinHeight:0
            visible: btnType_simple.visible

        }
        Layer
        {
            id: camLayer
            anchors.top: watchBack.top
            anchors.topMargin: -2
            anchors.right: camTech.right
            width: btnType_simple.visible?layerWinWidth:0
            anchors.bottom: parent.bottom
            visible: btnType_simple.visible
            //height: parent.height - 30
        }

        //按钮栏
        CamButton_Normal
        {
            id: btnHome
            width: 36
            height: 36
            anchors.left: title.left
            anchors.leftMargin: 6
            anchors.top: camTech.bottom
            anchors.topMargin: 6

            strText: "Home"

            onBtnClicked:
            {
                cpp_para.set_para("m_strImportFolder","")

                strSelectPath = "file:///"
                //
                folderModel.folder = strSelectPath

            }
            Component.onCompleted: {
                strDisk = MaxLaserCam.tool_GetDiskName()
            }
        }

        //按钮栏
        CamButton_Normal
        {
            id: btnBack
            width: 36
            height: 36
            anchors.left: btnHome.right
            anchors.leftMargin: 4
            anchors.top: btnHome.top

            strText: "←"

            onBtnClicked:
            {
                var tmpStr = strSelectPath.substring(strSelectPath.lastIndexOf("/"), 0)
                tmpStr = tmpStr.substring(tmpStr.lastIndexOf("/"), 0)
                if(tmpStr === "file:/"){
                    tmpStr = "file://"
                }
                strSelectPath = tmpStr + "/"

                if(strSelectPath !== "file:///")
                {
                    folderModel.folder = strSelectPath
                    cpp_para.set_para("m_strImportFolder",strSelectPath)
                }
                else if(strSelectPath === "file:///")
                {
                    cpp_para.set_para("m_strImportFolder","")

                    strSelectPath = "file:///"
                    strDisk = MaxLaserCam.tool_GetDiskName()
                    folderModel.folder = strSelectPath
                }

            }
        }

        CamButton_Normal
        {
            id: btnSearch
            width: 36
            height: 36
            anchors.left: btnBack.right
            anchors.leftMargin: 4
            anchors.top: btnBack.top

            strText: "🔍"

            onBtnClicked:
            {
                if(searchBack.visible)
                {
                    searchBack.visible = false
                    watchBack.anchors.top = pathBack.bottom
                }
                else
                {
                    searchBack.visible = true
                    watchBack.anchors.top = searchBack.bottom
                }
                update_with_search()

            }
        }
        JCheckBox{
            id:btnEnableDxf
            width: 100
            height: 25
            anchors.left: btnSearch.right
            anchors.leftMargin: 20
            anchors.top: btnBack.top
            anchors.topMargin: 5
            tag_size: 10
            visible: m_para.import_file_type!==6
            tag_color: "white"
            tag: qsTr("启用dxf格式")
            para_name: "m_nEnableDxf"
            onClick: {
                update_with_search()

            }
        }
        JCheckBox{
            id:btnEnableNc
            width: 100
            height: 25
            anchors.left: btnEnableDxf.right
            anchors.leftMargin: 20
            anchors.top: btnBack.top
            anchors.topMargin: 5
            visible: m_para.import_file_type!==6
            tag_size: 10
            tag_color: "white"
            tag: qsTr("启用nc格式")
            para_name: "m_nEnableNc"
            onClick: {
                update_with_search()

            }
        }
        JCheckBox{
            id:btnEnableYzt
            width: 100
            height: 25
            anchors.left: btnEnableNc.right
            anchors.leftMargin: 10
            anchors.top: btnBack.top
            anchors.topMargin: 5
            tag_size: 10
            tag_color: "white"
            tag: qsTr("启用yzt格式")
            para_name: "m_nEnableYzt"
            onClick: {
                update_with_search()

            }
            Component.onCompleted: {
                if(m_para.import_file_type===6){
                    btnEnableYzt.visible = false
                }
            }
        }
        JCheckBox{
            id:btnEnablePlt
            width: 100
            height: 25
            anchors.left: btnEnableYzt.right
            anchors.leftMargin: 10
            anchors.top: btnBack.top
            anchors.topMargin: 5
            visible: m_para.import_file_type!==6
            tag_size: 10
            tag_color: "white"
            tag: qsTr("启用plt格式")
            para_name: "m_nEnablePlt"
            onClick: {
                update_with_search()

            }
        }

        JCheckBox{
            id:btnGetPiece
            width: 141
            height: 25
            anchors.left: btnEnablePlt.right
            anchors.leftMargin: 10
            anchors.top: btnBack.top
            anchors.topMargin: 5
            tag_size: 10
            tag_color: "white"
            tag: qsTr("导入时自动组合零件")
            para_name: "m_nGetPiece"
            onClick: {


            }
        }

        CamButton_Combo
        {
            id: btnShowPage

            width: 100
            height: 36
            anchors.right: btnShow.left
            anchors.rightMargin: 20
            anchors.top: btnShow.top
            visible: !btnType_simple.visible

            bAllowChoose: true
            strText: qsTr("幅面")
            icon_src: "qrc:/FileMgeCad2D/FiberLaser/Image/manage_bar/show_page.png"
            icon_checked_src: "qrc:/FileMgeCad2D/FiberLaser/Image/manage_bar/show_page.png"
            offset: 12
            Component.onCompleted:
            {
                btnShowPage.insertItem(qsTr("显示全部"), false)
                btnShowPage.insertItem(qsTr("显示选中"), false)
                btnShowPage.insertItem(qsTr("显示框选"), false)
            }

            onClick: {
                cpp_tool.send_cmd("FileMgeCad2D","Qml##zoom_type##breadth")//显示幅面
                btnShowPage.resetComboStyle()
            }

            onCurrentSelectChange:
            {
                if(iSelectIndex === 0)//显示全部
                {
                    cpp_tool.send_cmd("FileMgeCad2D","Qml##zoom_type##drawdatarange")
                }
                else if(iSelectIndex === 1)//显示选中
                {
                    cpp_tool.send_cmd("FileMgeCad2D","Qml##zoom_type##seldatarange")
                }
                else if(iSelectIndex === 2)//显示框选
                {
                    cpp_tool.send_cmd("FileMgeCad2D","Qml##zoom_type##rectdatarange")
                }
                btnShowPage.resetComboStyle()

            }

            Connections
            {
                target: cpp_signal
                onQml_FinishDraw:
                {
                    btnShowPage.resetComboStyle()
                }
            }
        }

        CamButton_Combo
        {
            id: btnShow

            width: 100
            height: 36
            anchors.right: parent.right
            anchors.rightMargin: 20
            anchors.top: btnSearch.top
            visible: !btnType_simple.visible
            bAllowChoose: true
            strText: qsTr("显示")
            icon_src: "qrc:/FileMgeCad2D/FiberLaser/Image/cam_btn/Display.png"
            icon_checked_src: "qrc:/FileMgeCad2D/FiberLaser/Image/cam_btn/Display.png"
            offset: 10
            Component.onCompleted:
            {
                button_width = 0
                btnShow.insertItem_with_name(qsTr("显示起点"), true,"user_showstart")
                btnShow.insertItem_with_name(qsTr("显示节点"), true,"user_shownode")
                btnShow.insertItem_with_name(qsTr("序号(按层级)"), true,"user_shownum")
                btnShow.insertItem_with_name(qsTr("序号(按图形)"), true,"user_show_curve_num")
                btnShow.insertItem_with_name(qsTr("序号(按零件)"), true,"user_show_piece_num")
                btnShow.insertItem_with_name(qsTr("显示加工路径"), true,"user_curvepath")
                btnShow.insertItem_with_name(qsTr("显示空移路径"), true,"user_showjumppath")
                btnShow.insertItem_with_name(qsTr("显示边框"), true,"user_showrect")
                btnShow.insertItem_with_name(qsTr("红色显示非闭合"), true,"user_showUnclosed")
                btnShow.insertItem_with_name(qsTr("显示零件外观"), true,"user_showgroup")
                btnShow.insertItem_with_name(qsTr("显示模拟路径"), true,"user_showGluePoint")
                //btnShow.insertItem_with_name(qsTr("微连标记"), true,"user_showstart")

            }

            onCurrentSelectChange:
            {
                if(iSelectIndex === 0)//显示起点
                {
                    if(cpp_para.get_para("user_showstart")==="0"){
                        cpp_para.set_para("user_showstart","1")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_start##1")
                    }
                    else{
                        cpp_para.set_para("user_showstart","0")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_start##0")
                    }
                }
                else if(iSelectIndex === 1)//显示节点
                {
                    if(cpp_para.get_para("user_shownode")==="0"){
                        cpp_para.set_para("user_shownode","1")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_node##1")
                    }
                    else{
                        cpp_para.set_para("user_shownode","0")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_node##0")
                    }
                }
                else if(iSelectIndex === 2)//序号(按层级)
                {
                    if(cpp_para.get_para("user_shownum")==="0"){
                        cpp_para.set_para("user_shownum","1")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_num##1")

                        //取消按图形显示
                        cpp_para.set_para("user_show_curve_num","0")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_curve_num##0")
                        //取消按零件显示
                        cpp_para.set_para("user_show_piece_num","0")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_piece_num##0")


                    }
                    else{
                        cpp_para.set_para("user_shownum","0")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_num##0")
                    }
                }
                else if(iSelectIndex === 3)//序号(按图形)
                {
                    if(cpp_para.get_para("user_show_curve_num")==="0"){
                        cpp_para.set_para("user_show_curve_num","1")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_curve_num##1")

                        //取消按层级显示
                        cpp_para.set_para("user_shownum","0")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_num##0")
                        //取消按零件显示
                        cpp_para.set_para("user_show_piece_num","0")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_piece_num##0")

                    }
                    else{
                        cpp_para.set_para("user_show_curve_num","0")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_curve_num##0")
                    }
                }
                else if(iSelectIndex === 4)//序号(按零件)
                {
                    if(cpp_para.get_para("user_show_piece_num")==="0"){
                        cpp_para.set_para("user_show_piece_num","1")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_piece_num##1")

                        //取消按层级显示
                        cpp_para.set_para("user_shownum","0")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_num##0")
                        //取消按图形显示
                        cpp_para.set_para("user_show_curve_num","0")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_curve_num##0")

                    }
                    else{
                        cpp_para.set_para("user_show_piece_num","0")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_piece_num##0")
                    }
                }
                else if(iSelectIndex === 5)//显示加工路径
                {
                    if(cpp_para.get_para("user_curvepath")==="0"){
                        cpp_para.set_para("user_curvepath","1")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_curve_path##1")
                    }
                    else{
                        cpp_para.set_para("user_curvepath","0")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_curve_path##0")
                    }
                }
                else if(iSelectIndex === 6)//显示空移路径
                {
                    if(cpp_para.get_para("user_showjumppath")==="0"){
                        cpp_para.set_para("user_showjumppath","1")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_jump_path##1")
                    }
                    else{
                        cpp_para.set_para("user_showjumppath","0")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_jump_path##0")
                    }
                }
                else if(iSelectIndex === 7)//显示边框
                {
                    if(cpp_para.get_para("user_showrect")==="0"){
                        cpp_para.set_para("user_showrect","1")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_rect##1")
                    }
                    else{
                        cpp_para.set_para("user_showrect","0")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_rect##0")
                    }
                }
                else if(iSelectIndex === 8)//红色显示非闭合
                {
                    if(cpp_para.get_para("user_showUnclosed")==="0"){
                        cpp_para.set_para("user_showUnclosed","1")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_unclosed##1")
                    }
                    else{
                        cpp_para.set_para("user_showUnclosed","0")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_unclosed##0")
                    }
                }
                else if(iSelectIndex === 9)//显示零件外观
                {
                    if(cpp_para.get_para("user_showgroup")==="0"){
                        cpp_para.set_para("user_showgroup","1")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_piece##1")
                    }
                    else{
                        cpp_para.set_para("user_showgroup","0")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_piece##0")
                    }
                }
                else if(iSelectIndex === 10)//显示模拟路径
                {
                    if(cpp_para.get_para("user_showGluePoint")==="0"){
                        cpp_para.set_para("user_showGluePoint","1")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_glue_point##1")
                    }
                    else{
                        cpp_para.set_para("user_showGluePoint","0")
                        cpp_tool.send_cmd("FileMgeCad2D","Qml##show##show_glue_point##0")
                    }
                }
                btnShow.resetComboStyle()

            }

            Connections
            {
                target: cpp_signal
                onQml_FinishDraw:
                {
                    btnShow.resetComboStyle()
                }
            }
        }


        //路径栏
        Rectangle
        {
            id: pathBack
            anchors.left: btnHome.left
            anchors.top: btnHome.bottom
            anchors.topMargin: 6
            width: parent.width - 12
            height: 20

            color: "#373737"
            border.color: "#A3A3A3"

            Text
            {
                id: textPath
                anchors.fill: parent
                anchors.leftMargin: 5
                verticalAlignment: Text.AlignVCenter

                font.pixelSize: 14
                font.family: "黑体"
                color: "#FFFFFF"
                text: strSelectPath === "file:///" ? "" : strSelectPath.split("file:///")[1]
            }
        }

        //搜索栏
        Rectangle
        {
            id: searchBack
            anchors.left: pathBack.left
            anchors.top: pathBack.bottom
            anchors.topMargin: 6
            width: parent.width - 12
            height: iSearchHeight

            visible: false

            color: "#373737"
            border.color: "#A3A3A3"

            TextInput
            {
                id: editSearch
                anchors.fill: parent
                anchors.leftMargin: 5
                verticalAlignment: Text.AlignVCenter
                selectByMouse: true

                font.pixelSize: 14
                font.family: "黑体"
                color: "#FFFFFF"
                text: ""

                onTextChanged:
                {
                    update_with_search()

                    //folderModel.nameFilters = ["*" + text + "*.dxf", "*" + text + "*.png", "*" + text + "*.nc", "*" + text + "*.yzt"]
                }
            }
        }

        //文件列表 + 预览
        Rectangle
        {
            id: watchBack

            anchors.left: pathBack.left
            anchors.top: pathBack.bottom
            anchors.topMargin: 6
            anchors.bottom: btnOk.anchors.top
            anchors.bottomMargin: 6
            anchors.right: camLayer.left
            //width: title.width - 12

            Rectangle
            {
                id: fileList
                anchors.left: parent.left
                anchors.top: parent.top
                width: 342
                height: parent.height

                color: "#373737"
                border.color: "#808080"
                border.width: 1

                ListView
                {
                    id: fileListView
                    clip: true
                    anchors.fill: parent
                    anchors.margins: 1

                    model: strSelectPath === "file:///" ? strDisk : folderModel
                    Component.onCompleted: {
                        if(strSelectPath==="file:///"){
                            //strSelectPath = strDisk
                        }
                        else{
                            folderModel.folder = strSelectPath
                            //strSelectPath = folderModel
                        }
                            var nEnableDxf = parseInt(cpp_para.try_get_para("m_nEnableDxf","0"))
                        var nEnableNc = parseInt(cpp_para.try_get_para("m_nEnableNc","0"))
                        var nEnableYzt = parseInt(cpp_para.try_get_para("m_nEnableYzt","0"))
                        var nEnablePlt = parseInt(cpp_para.try_get_para("m_nEnablePlt","0"))
                        var nIndex = 0
                        for(var i=0;i<10;i++){
                            folderModel.nameFilters[i] = "*.abcdef"
                            }
                            if(nEnableDxf===1 && m_para.import_file_type!==6){
                                folderModel.nameFilters[nIndex] = "*.dxf"
                                nIndex++
                                folderModel.nameFilters[nIndex] = "*.dxf"
                                nIndex++
                                folderModel.nameFilters[nIndex] = "*.DXF"
                                nIndex++
                                folderModel.nameFilters[nIndex] = "*.DXF"
                                nIndex++
                            }
                            if(nEnableNc===1 && m_para.import_file_type!==6){
                                folderModel.nameFilters[nIndex] = "*.nc"
                                nIndex++
                                folderModel.nameFilters[nIndex] = "*.nc"
                                nIndex++
                                folderModel.nameFilters[nIndex] = "*.NC"
                                nIndex++
                                folderModel.nameFilters[nIndex] = "*.NC"
                                nIndex++
                            }
                            if(nEnableYzt===1 || m_para.import_file_type===6){
                                folderModel.nameFilters[nIndex] = "*.yzt"
                                nIndex++
                                folderModel.nameFilters[nIndex] = "*.yzt"//放两行同样的指令，用于解决偶尔丢失筛选的问题
                                nIndex++
                            }
                            if(nEnablePlt===1 && m_para.import_file_type!==6){
                                folderModel.nameFilters[nIndex] = "*.plt"
                                nIndex++
                                folderModel.nameFilters[nIndex] = "*.plt"//放两行同样的指令，用于解决偶尔丢失筛选的问题
                                nIndex++
                                folderModel.nameFilters[nIndex] = "*.PLT"
                                nIndex++
                                folderModel.nameFilters[nIndex] = "*.PLT"//放两行同样的指令，用于解决偶尔丢失筛选的问题
                                nIndex++
                            }

                    }

                    FolderListModel
                    {
                        id: folderModel
                        folder: strSelectPath

//                        nameFilters: ["*.dxf", "*.png", "*.nc", "*.yzt"]

                        showDirs: true
                        showDirsFirst: true
                    }

                    delegate: CamItem_WatchList
                    {
                        height: 25
                        width: parent.width

                        bIsFolder: strSelectPath === "file:///" ? false : fileIsDir
                        strText: strSelectPath === "file:///" ? modelData : fileName
                        pathIcon: strSelectPath === "file:///" ? itemType(bIsFolder, modelData) : itemType(bIsFolder, fileName)

                        onBtnClicked:
                        {
                            //磁盘选择
                            if(strSelectPath === "file:///")
                            {
                                //修改路径->更换模型->重新构建托管内容->当前按钮已经被丢弃,此时再修改原list内容报错->model内容无法再修改
                                signalQml_PathChanged("file:///" + modelData)
                            }
                            else
                            {
                                if(bIsFolder)
                                {
                                    strSelectPath = strSelectPath + fileName + "/"
                                    folderModel.folder = strSelectPath
                                    cpp_para.set_para("m_strImportFolder",strSelectPath)
                                }
                                else
                                {

                                    //文件选择
                                    if(fileListView.currentIndex !== -1)
                                    {
                                        var lastBtn = fileListView.currentItem
                                        if(lastBtn!==null){
                                            lastBtn.resetButtonStyle(false)
                                        }
                                    }
                                    fileListView.currentIndex = index
                                    strSelectName = fileName
                                    tfilename.value = fileName
                                    cpp_main.send_cmd("FileMgeCad2D","Qml##openfile##"+strSelectPath.split("file:///")[1] + strSelectName+"##"+m_para.cur_name_text+"##"+m_para.import_file_type)
                                    //cpp_main.send_cmd("FileMgeCad2D","Qml##demo##"+strSelectPath.split("file:///")[1] + strSelectName+"##"+m_para.cur_name_text)
                                }
                            }
                        }

                        function itemType(paramIsFolder, paramFileName)
                        {
                            var strIcon;
                            if(paramIsFolder)
                            {
                                strIcon = "qrc:/JHQML/Image/FileIcon/floder.png"
                            }
                            else
                            {
                                if(strSelectPath === "file:///")//盘符,用户文件夹
                                {
                                    if(paramFileName.split(":").length > 1)
                                        strIcon = "qrc:/FileMgeCad2D/FiberLaser/Image/fileIcon/DISK_icon.png"
                                    else
                                        strIcon = "qrc:/JHQML/Image/FileIcon/floder.png"
                                }
                                else//正常文件图标
                                {
                                    var listName = paramFileName.split(".")
                                    var typeName
                                    if(listName.length > 1)
                                        typeName = paramFileName.split(".")[listName.length-1]

                                    if(typeName === "dxf")
                                        strIcon = "qrc:/FileMgeCad2D/FiberLaser/Image/fileIcon/DXF_icon.png"
                                    else if(typeName === "png")
                                        strIcon = "qrc:/FileMgeCad2D/FiberLaser/Image/fileIcon/PNG_icon.png"
                                    else if(typeName === "bmp")
                                        strIcon = "qrc:/FileMgeCad2D/FiberLaser/Image/fileIcon/BMP_icon.png"
                                    else
                                        strIcon = "qrc:/FileMgeCad2D/FiberLaser/Image/fileIcon/FILE_icon.png"
                                }
                            }

                            return strIcon
                        }
                    }
                }

            }

            YSFileMgeCad2D
            {
                id:twatch_cad
                name: "file_watch"

                anchors.left: fileList.right
                anchors.top: fileList.top
                width: parent.width - 342
                height: parent.height

                fillColor: "lightgray"

                property var index: 1

                Component.onCompleted:
                {
                    console.log(width)
                    console.log("qml Cad Name:", name)
                    init(name)

                    m_para.cur_name_text = name
                    cpp_main.send_cmd("FileMgeCad2D","Qml##import_file_cad_name##"+name+"##file_mge")
                }
                onWidthChanged: {
                    cpp_tool.send_cmd("FileMgeCad2D","Qml##reload_cad_size##"+width+"##"+height)
                }
                onHeightChanged: {
                    cpp_tool.send_cmd("FileMgeCad2D","Qml##reload_cad_size##"+width+"##"+height)
                }

            }
        }
        //确定取消区域

        JText{
            id:tfilename
            anchors.top: btnOk.top
            anchors.right: btnOk.left
            anchors.rightMargin: 60
            width: 500
            height: 36
            tag_width: 50
            tag: qsTr("文件名:")
            text_size: 13
            tag_color: "white"
            value_color: "white"
            value_align: "left"
        }

        CamButton_Normal
        {
            id: btnOk

            width: 54
            height: 36
            anchors.right: btnCancel.left
            anchors.rightMargin: 8
            anchors.top: btnCancel.top
            anchors.bottomMargin: 6

            strText: "确定"

            onBtnClicked:
            {

                if(m_para.import_file_type===3){
                    cpp_tool.send_cmd("FileMgeCad2D","Qml##send_data_process")
                }
                else if(m_para.import_file_type===4){
                    cpp_tool.send_cmd("FileMgeCad2D","Qml##send_data_nest")
                }
                else if(m_para.import_file_type===5){
                    cpp_tool.send_cmd("FileMgeCad2D","Qml##send_data_vision")
                }
                else if(m_para.import_file_type===6){
                    cpp_tool.send_cmd("FileMgeCad2D","Qml##cover_data_process")
                }
                else if(m_para.import_file_type===0){
                    cpp_tool.send_cmd("FileMgeCad2D","Qml##import_part_list")
                }
                else if(m_para.import_file_type===1){
                    cpp_tool.send_cmd("FileMgeCad2D","Qml##import_board_list")
                }
                else if(m_para.import_file_type===2){
                    cpp_tool.send_cmd("FileMgeCad2D","Qml##import_template_list")
                }
                else if(m_para.import_file_type===7){
                    cpp_tool.send_cmd("FileMgeCad2D","Qml##graphic_selection")
                }

                var tmpPath = strSelectPath.split("file:///")[1]
                signal_ImportSelectFile(tmpPath + strSelectName)

                cpp_tool.send_cmd("FileMgeCad2D","Qml##clear_cad_data##" + tmpPath + strSelectName)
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
                cpp_tool.send_cmd("FileMgeCad2D","Qml##remove_cad##"+twatch_cad.name)
                //m_para.import_file_type = 3
                //m_para.file_mge_open_std = 0
                popWindow.close()
            }
        }


    }


    onSignalQml_PathChanged:
    {
        var strPath = strNewPath.split("file:///")[1]
        var strName = strPath.split(":")[0]
        if(strName === "0")
        {
            strSelectPath = "file:///" + MaxLaserCam.tool_GetUserPath(strPath) + "/"
        }
        else if(strName ==="1"){
            strSelectPath = "file:///" + MaxLaserCam.tool_GetUserPath(strPath) + "/"
        }
        else
        {
            strSelectPath = strNewPath
        }
        folderModel.folder = strSelectPath
        cpp_para.set_para("m_strImportFolder",strSelectPath)

    }

    Component.onCompleted: {
        //m_para.file_mge_open_std = 1
//        var strImportFolder = cpp_para.try_get_para("m_strImportFolder", "");

//        if (strImportFolder.indexOf("file:///") === -1) {
//            strImportFolder = "file:///" + strImportFolder;
//        }
//        strSelectPath = strImportFolder;

    }

    function setCurrentSelectFile(iIndex)
    {
        fileListView.currentIndex = iIndex
        var lastBtn = fileListView.currentItem
        lastBtn.resetButtonStyle(true)
    }

    function update_with_search(){
        var nEnableDxf = parseInt(cpp_para.try_get_para("m_nEnableDxf","0"))
        var nEnableNc = parseInt(cpp_para.try_get_para("m_nEnableNc","0"))
        var nEnableYzt = parseInt(cpp_para.try_get_para("m_nEnableYzt","0"))
        var nEnablePlt = parseInt(cpp_para.try_get_para("m_nEnablePlt","0"))
        var nIndex = 0
        for(var i=0;i<10;i++){
            folderModel.nameFilters[i] = "*.abcdef"
        }
        if(nEnableDxf===1 && m_para.import_file_type!==6){
            if(searchBack.visible===false){
                folderModel.nameFilters[nIndex] = "*.dxf"
                nIndex++
                folderModel.nameFilters[nIndex] = "*.dxf"
                nIndex++
                folderModel.nameFilters[nIndex] = "*.DXF"
                nIndex++
                folderModel.nameFilters[nIndex] = "*.DXF"

            }
            else{
                folderModel.nameFilters[nIndex] = "*" + editSearch.text + "*.dxf"
                nIndex++
                folderModel.nameFilters[nIndex] = "*" + editSearch.text + "*.DXF"
            }

            nIndex++
        }
        if(nEnableNc===1 && m_para.import_file_type!==6){
            if(searchBack.visible===false){
                folderModel.nameFilters[nIndex] = "*.nc"
                nIndex++
                folderModel.nameFilters[nIndex] = "*.nc"
                nIndex++
                folderModel.nameFilters[nIndex] = "*.NC"
                nIndex++
                folderModel.nameFilters[nIndex] = "*.NC"
            }
            else{
                folderModel.nameFilters[nIndex] = "*" + editSearch.text + "*.nc"
                nIndex++
                folderModel.nameFilters[nIndex] = "*" + editSearch.text + "*.NC"
            }

            nIndex++
        }
        if(nEnableYzt===1 || m_para.import_file_type===6){
            if(searchBack.visible===false){
                folderModel.nameFilters[nIndex] = "*.yzt"
                nIndex++
                folderModel.nameFilters[nIndex] = "*.yzt"
                nIndex++
                folderModel.nameFilters[nIndex] = "*.yzt"
                nIndex++
                folderModel.nameFilters[nIndex] = "*.yzt"
            }
            else{
                folderModel.nameFilters[nIndex] = "*" + editSearch.text + "*.yzt"
                nIndex++
                folderModel.nameFilters[nIndex] = "*" + editSearch.text + "*.yzt"
            }

            nIndex++
        }
        if(nEnablePlt===1 && m_para.import_file_type!==6){
            if(searchBack.visible===false){
                folderModel.nameFilters[nIndex] = "*.plt"
                nIndex++
                folderModel.nameFilters[nIndex] = "*.plt"
                nIndex++
                folderModel.nameFilters[nIndex] = "*.PLT"
                nIndex++
                folderModel.nameFilters[nIndex] = "*.PLT"
            }
            else{
                folderModel.nameFilters[nIndex] = "*" + editSearch.text + "*.plt"
                nIndex++
                folderModel.nameFilters[nIndex] = "*" + editSearch.text + "*.PLT"
            }

            nIndex++
        }

    }


}
