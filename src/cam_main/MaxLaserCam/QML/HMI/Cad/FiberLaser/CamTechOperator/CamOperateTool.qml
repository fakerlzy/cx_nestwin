import QtQuick 2.0
import JHQML 1.0

Rectangle
{
    Rectangle
    {
        id: moduleTitle
        x: 0
        y: 0
        width: parent.width
        height: 20

        Text
        {
            text: qsTr("工具")

            anchors.fill: parent

            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignHCenter

            font.pixelSize: 16
            font.family: "黑体"

            color: "#FFFFFF"
        }
        color: "#5A5A5A"
    }


    CamButton_Combo
    {
        id: btnShowPage

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: moduleTitle.left
        anchors.top: moduleTitle.bottom


        bAllowChoose: true
        strText: qsTr("幅面")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/manage_bar/show_page.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/manage_bar/show_page.png"
        offset: 10
        Component.onCompleted:
        {
            btnShowPage.insertItem(qsTr("显示全部"), false)
            btnShowPage.insertItem(qsTr("显示选中"), false)
            btnShowPage.insertItem(qsTr("显示框选"), false)
        }

        onClick: {
            cpp_tool.send_cmd("ProcessCad2D","Qml##zoom_type##breadth")//显示幅面
            btnShowPage.resetComboStyle()
        }

        onCurrentSelectChange:
        {
            if(iSelectIndex === 0)//显示全部
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##zoom_type##drawdatarange")
            }
            else if(iSelectIndex === 1)//显示选中
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##zoom_type##seldatarange")
            }
            else if(iSelectIndex === 2)//显示框选
            {
                cpp_tool.send_cmd("ProcessCad2D","Qml##zoom_type##rectdatarange")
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

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: btnShowPage.left
        anchors.top: btnShowPage.bottom

        bAllowChoose: true
        strText: qsTr("显示")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Display.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Display.png"
        offset: 10
        Component.onCompleted:
        {
            button_width = 0
            btnShow.insertItem_with_name(qsTr("显示起点"), true,"user_showstart")
            btnShow.insertItem_with_name(qsTr("显示节点"), true,"user_shownode")
            btnShow.insertItem_with_name(qsTr("序号(按图形)"), true,"user_show_curve_num")
            btnShow.insertItem_with_name(qsTr("序号(按零件)"), true,"user_show_piece_num")
            btnShow.insertItem_with_name(qsTr("显示加工路径"), true,"user_curvepath")
            btnShow.insertItem_with_name(qsTr("显示空移路径"), true,"user_showjumppath")
            btnShow.insertItem_with_name(qsTr("显示边框"), true,"user_showrect")
            btnShow.insertItem_with_name(qsTr("红色显示非闭合"), true,"user_showUnclosed")
            btnShow.insertItem_with_name(qsTr("显示零件外观"), true,"user_showgroup")
            btnShow.insertItem_with_name(qsTr("显示模拟路径"), true,"user_showGluePoint")
//            btnShow.insertItem_with_name(qsTr("序号(按层级)"), true,"user_shownum")
            //btnShow.insertItem_with_name(qsTr("微连标记"), true,"user_showstart")

        }

        onCurrentSelectChange:
        {
            if(iSelectIndex === 0)//显示起点
            {
                if(cpp_para.get_para("user_showstart")==="0"){
                    cpp_para.set_para("user_showstart","1")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_start##1")
                }
                else{
                    cpp_para.set_para("user_showstart","0")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_start##0")
                }
            }
            else if(iSelectIndex === 1)//显示节点
            {
                if(cpp_para.get_para("user_shownode")==="0"){
                    cpp_para.set_para("user_shownode","1")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_node##1")
                }
                else{
                    cpp_para.set_para("user_shownode","0")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_node##0")
                }
            }
            else if(iSelectIndex === 2)//序号(按图形)
            {
                if(cpp_para.get_para("user_show_curve_num")==="0"){
                    cpp_para.set_para("user_show_curve_num","1")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_curve_num##1")

                    //取消按层级显示
                    cpp_para.set_para("user_shownum","0")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_num##0")
                    //取消按零件显示
                    cpp_para.set_para("user_show_piece_num","0")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_piece_num##0")

                }
                else{
                    cpp_para.set_para("user_show_curve_num","0")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_curve_num##0")
                }
            }
            else if(iSelectIndex === 3)//序号(按零件)
            {
                if(cpp_para.get_para("user_show_piece_num")==="0"){
                    cpp_para.set_para("user_show_piece_num","1")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_piece_num##1")

                    //取消按层级显示
                    cpp_para.set_para("user_shownum","0")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_num##0")
                    //取消按图形显示
                    cpp_para.set_para("user_show_curve_num","0")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_curve_num##0")

                }
                else{
                    cpp_para.set_para("user_show_piece_num","0")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_piece_num##0")
                }
            }
            else if(iSelectIndex === 4)//显示加工路径
            {
                if(cpp_para.get_para("user_curvepath")==="0"){
                    cpp_para.set_para("user_curvepath","1")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_curve_path##1")
                }
                else{
                    cpp_para.set_para("user_curvepath","0")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_curve_path##0")
                }
            }
            else if(iSelectIndex === 5)//显示空移路径
            {
                if(cpp_para.get_para("user_showjumppath")==="0"){
                    cpp_para.set_para("user_showjumppath","1")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_jump_path##1")
                }
                else{
                    cpp_para.set_para("user_showjumppath","0")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_jump_path##0")
                }
            }
            else if(iSelectIndex === 6)//显示边框
            {
                if(cpp_para.get_para("user_showrect")==="0"){
                    cpp_para.set_para("user_showrect","1")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_rect##1")
                }
                else{
                    cpp_para.set_para("user_showrect","0")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_rect##0")
                }
            }
            else if(iSelectIndex === 7)//红色显示非闭合
            {
                if(cpp_para.get_para("user_showUnclosed")==="0"){
                    cpp_para.set_para("user_showUnclosed","1")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_unclosed##1")
                }
                else{
                    cpp_para.set_para("user_showUnclosed","0")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_unclosed##0")
                }
            }
            else if(iSelectIndex === 8)//显示零件外观
            {
                if(cpp_para.get_para("user_showgroup")==="0"){
                    cpp_para.set_para("user_showgroup","1")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_piece##1")
                }
                else{
                    cpp_para.set_para("user_showgroup","0")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_piece##0")
                }
            }
            else if(iSelectIndex === 9)//显示模拟路径
            {
                if(cpp_para.get_para("user_showGluePoint")==="0"){
                    cpp_para.set_para("user_showGluePoint","1")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_glue_point##1")
                }
                else{
                    cpp_para.set_para("user_showGluePoint","0")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_glue_point##0")
                }
            }
            else if(iSelectIndex === 10)//序号(按层级)
            {
                if(cpp_para.get_para("user_shownum")==="0"){
                    cpp_para.set_para("user_shownum","1")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_num##1")

                    //取消按图形显示
                    cpp_para.set_para("user_show_curve_num","0")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_curve_num##0")
                    //取消按零件显示
                    cpp_para.set_para("user_show_piece_num","0")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_piece_num##0")


                }
                else{
                    cpp_para.set_para("user_shownum","0")
                    cpp_tool.send_cmd("ProcessCad2D","Qml##show##show_num##0")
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

    CamButton_Combo
    {
        id: btnMeasure

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: btnShow.left
        anchors.top: btnShow.bottom

        bAllowChoose: false
        strText: qsTr("测量")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Measure.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Measure.png"
        offset: 10
        Component.onCompleted:
        {
            //btnMeasure.insertItem(qsTr("直线测量"), false)
            btnMeasure.insertItem(qsTr("曲线测量"), false)
        }
        onClick: {
            cpp_tool.send_cmd("ProcessCad2D","Qml##draw##MeasureDist")
        }

        onCurrentSelectChange:
        {
            if(iSelectIndex === 0){//曲线测量
                cpp_tool.send_cmd("ProcessCad2D","Qml##draw##MeasureCurve")
            }

            btnMeasure.resetComboStyle()
        }

        Connections
        {
            target: cpp_signal
            onQml_FinishDraw:
            {
                btnMeasure.resetComboStyle()
            }
        }


    }



    CamButton_Combo
    {
        id: btnPiece

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: btnShow.right
        anchors.top: moduleTitle.bottom

        bAllowChoose: true
        strText: qsTr("零件")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/manage_bar/shape4.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/manage_bar/shape4.png"
        offset: 10
        Component.onCompleted:
        {
            button_width = 0
            btnPiece.insertItem(qsTr("设为零件"), false)
            btnPiece.insertItem(qsTr("选择所有零件"), false)
            btnPiece.insertItem(qsTr("打散选中零件"), false)
            btnPiece.insertItem(qsTr("打散全部零件"), false)
        }

        onCurrentSelectChange:
        {
            if(iSelectIndex === 0){//设为零件
                cpp_tool.send_cmd("ProcessCad2D","Qml##group##set_sel_piece")
            }
            else if(iSelectIndex === 1){//选择所有零件
                cpp_tool.send_cmd("ProcessCad2D","Qml##group##sel_all_piece")
            }
            else if(iSelectIndex === 2){//打散选中零件
                cpp_tool.send_cmd("ProcessCad2D","Qml##group##break_sel_piece")
            }
            else if(iSelectIndex === 3){//打散全部零件
                cpp_tool.send_cmd("ProcessCad2D","Qml##group##break_all_piece")
            }

            btnPiece.resetComboStyle()

        }

        Connections
        {
            target: cpp_signal
            onProperty_type: { // ttype
                if(ttype === "null"){
                    btnPiece.enabled = false
                }
                else {
                    if(ttype === "vector"){
                        btnPiece.enabled = true
                    }
                    else{
                        btnPiece.enabled = false
                    }
                }
            }
            onQml_FinishDraw:
            {
                btnPiece.resetComboStyle()
            }
        }
    }


    CamMenu
    {
        id: menuChange
        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: btnShow.right
        anchors.top: btnPiece.bottom

        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Geometric Transformation.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Geometric Transformation.png"
        offset: 10
        strText: qsTr("变换")
        property var menuBtnAlign:""
        property var menuBtnSizeAlign:""
        property var menuBtnMove:""
        property var menuBtnMoveTo:""
        property var menuBtnMirror:""
        property var menuBtnRotate:""
        property var menuBtnOptScale:""
        Component.onCompleted:
        {


            menuBtnMoveTo = menuChange.insertMenuButton("menuMoveTo", qsTr("移动到"), false, false)
            var menuBtnMoveToRT = menuBtnMoveTo.insertMenuButton(menuChange, "menuMoveToRT", qsTr("移动到右上角"), false, true)
            menuBtnMoveToRT.m_menuTop = menuChange
            menuBtnMoveToRT.menuParent = menuBtnMoveTo
            var menuBtnMoveToRB = menuBtnMoveTo.insertMenuButton(menuChange, "menuMoveToRB", qsTr("移动到右下角"), false, true)
            menuBtnMoveToRB.m_menuTop = menuChange
            menuBtnMoveToRB.menuParent = menuBtnMoveTo
            var menuBtnMoveToLT = menuBtnMoveTo.insertMenuButton(menuChange, "menuMoveToLT", qsTr("移动到左上角"), false, true)
            menuBtnMoveToLT.m_menuTop = menuChange
            menuBtnMoveToLT.menuParent = menuBtnMoveTo
            var menuBtnMoveToLB = menuBtnMoveTo.insertMenuButton(menuChange, "menuMoveToLB", qsTr("移动到左下角"), false, true)
            menuBtnMoveToLB.m_menuTop = menuChange
            menuBtnMoveToLB.menuParent = menuBtnMoveTo
            var menuBtnMoveToCen = menuBtnMoveTo.insertMenuButton(menuChange, "menuMoveToCen", qsTr("移动到中心"), false, true)
            menuBtnMoveToCen.m_menuTop = menuChange
            menuBtnMoveToCen.menuParent = menuBtnMoveTo


            menuBtnAlign = menuChange.insertMenuButton("menuAlign", qsTr("对齐"), false, false)
            var menuBtnAlign_1 = menuBtnAlign.insertMenuButton(menuChange, "menuBtnAlignLeft", qsTr("左对齐"), false, true)
            menuBtnAlign_1.m_menuTop = menuChange
            menuBtnAlign_1.menuParent = menuBtnAlign
            var menuBtnAlign_2 = menuBtnAlign.insertMenuButton(menuChange, "menuBtnAlignRight", qsTr("右对齐"), false, true)
            menuBtnAlign_2.m_menuTop = menuChange
            menuBtnAlign_2.menuParent = menuBtnAlign
            var menuBtnAlign_3 = menuBtnAlign.insertMenuButton(menuChange, "menuBtnAlignHCenter", qsTr("水平居中"), false, true)
            menuBtnAlign_3.m_menuTop = menuChange
            menuBtnAlign_3.menuParent = menuBtnAlign
            var menuBtnAlign_4 = menuBtnAlign.insertMenuButton(menuChange, "menuBtnAlignTop", qsTr("顶部对齐"), false, true)
            menuBtnAlign_4.m_menuTop = menuChange
            menuBtnAlign_4.menuParent = menuBtnAlign
            var menuBtnAlign_5 = menuBtnAlign.insertMenuButton(menuChange, "menuBtnAlignBottom", qsTr("底部对齐"), false, true)
            menuBtnAlign_5.m_menuTop = menuChange
            menuBtnAlign_5.menuParent = menuBtnAlign
            var menuBtnAlign_6 = menuBtnAlign.insertMenuButton(menuChange, "menuBtnAlignVCenter", qsTr("垂直居中"), false, true)
            menuBtnAlign_6.m_menuTop = menuChange
            menuBtnAlign_6.menuParent = menuBtnAlign
            var menuBtnAlign_7 = menuBtnAlign.insertMenuButton(menuChange, "menuBtnAlignHVCenter", qsTr("居中对齐"), false, true)
            menuBtnAlign_7.m_menuTop = menuChange
            menuBtnAlign_7.menuParent = menuBtnAlign

            menuBtnSizeAlign = menuChange.insertMenuButton("menuBtnSizeAlign", qsTr("尺寸对齐"), false, false)
            var menuBtnSizeAlignColumn = menuBtnSizeAlign.insertMenuButton(menuChange, "menuSizeAlignColumn", qsTr("纵向等间距"), false, true)
            menuBtnSizeAlignColumn.m_menuTop = menuChange
            menuBtnSizeAlignColumn.menuParent = menuBtnSizeAlign
            var menuBtnSizeAlignRow = menuBtnSizeAlign.insertMenuButton(menuChange, "menuSizeAlignRow", qsTr("横向等间距"), false, true)
            menuBtnSizeAlignRow.m_menuTop = menuChange
            menuBtnSizeAlignRow.menuParent = menuBtnSizeAlign
            var menuBtnSizeAlignSameWidth = menuBtnSizeAlign.insertMenuButton(menuChange, "menuSizeAlignSameWidth", qsTr("等宽"), false, true)
            menuBtnSizeAlignSameWidth.m_menuTop = menuChange
            menuBtnSizeAlignSameWidth.menuParent = menuBtnSizeAlign
            var menuBtnSizeAlignSameHeight = menuBtnSizeAlign.insertMenuButton(menuChange, "menuSizeAlignSameHeight", qsTr("等高"), false, true)
            menuBtnSizeAlignSameHeight.m_menuTop = menuChange
            menuBtnSizeAlignSameHeight.menuParent = menuBtnSizeAlign
            var menuBtnSizeAlignSame = menuBtnSizeAlign.insertMenuButton(menuChange, "menuSizeAlignSame", qsTr("等尺寸"), false, true)
            menuBtnSizeAlignSame.m_menuTop = menuChange
            menuBtnSizeAlignSame.menuParent = menuBtnSizeAlign

            menuBtnMirror = menuChange.insertMenuButton("menuBtnMirror", qsTr("镜像"), false, false)
            var menuBtnXmirror = menuBtnMirror.insertMenuButton(menuChange, "menuXmirror", qsTr("水平镜像"), false, true)
            menuBtnXmirror.m_menuTop = menuChange
            menuBtnXmirror.menuParent = menuBtnMirror
            var menuBtnYmirror = menuBtnMirror.insertMenuButton(menuChange, "menuYmirror", qsTr("垂直镜像"), false, true)
            menuBtnYmirror.m_menuTop = menuChange
            menuBtnYmirror.menuParent = menuBtnMirror
//            var menuBtnOptMirror = menuBtnMirror.insertMenuButton(menuChange, "menuOptMirror", qsTr("任意角度镜像"), false, true)
//            menuBtnOptMirror.m_menuTop = menuChange
//            menuBtnOptMirror.menuParent = menuBtnMirror

            menuBtnRotate = menuChange.insertMenuButton("menuBtnRotate", qsTr("旋转"), false, false)
            var menuBtnRotateCCW = menuBtnRotate.insertMenuButton(menuChange, "menuCCW", qsTr("逆时针旋转90°"), false, true)
            menuBtnRotateCCW.m_menuTop = menuChange
            menuBtnRotateCCW.menuParent = menuBtnRotate
            var menuBtnRotateCW = menuBtnRotate.insertMenuButton(menuChange, "menuCW", qsTr("顺时针旋转90°"), false, true)
            menuBtnRotateCW.m_menuTop = menuChange
            menuBtnRotateCW.menuParent = menuBtnRotate
            var menuBtnRollOver = menuBtnRotate.insertMenuButton(menuChange, "menuRollOver", qsTr("旋转180°"), false, true)
            menuBtnRollOver.m_menuTop = menuChange
            menuBtnRollOver.menuParent = menuBtnRotate
//            var menuBtnOptRoll = menuBtnRotate.insertMenuButton(menuChange, "menuOptRoll", qsTr("任意角度旋转"), false, true)
//            menuBtnOptRoll.m_menuTop = menuChange
//            menuBtnOptRoll.menuParent = menuBtnRotate

//            menuBtnMove = menuChange.insertMenuButton("menuMove", qsTr("平移"), false, true)
//            menuBtnMove.m_menuTop = menuChange
//            menuBtnOptScale = menuChange.insertMenuButton("menuOptScale", qsTr("交互式缩放"), false, true)
//            menuBtnOptScale.m_menuTop = menuChange



        }
        onBtnclick:{
            menuBtnAlign.timerStart(false)
            menuBtnSizeAlign.timerStart(false)
            menuBtnMoveTo.timerStart(false)
            menuBtnMirror.timerStart(false)
            menuBtnRotate.timerStart(false)

            timerStart(false)

            if(strId==="menuMove"){

            }
            else if(strId === "menuOptScale"){

            }
            else if(strId === "menuBtnAlignLeft"){//左对齐
                cpp_tool.send_cmd("ProcessCad2D","Qml##align##menuBtnAlignLeft")
            }
            else if(strId === "menuBtnAlignRight"){//右对齐
                cpp_tool.send_cmd("ProcessCad2D","Qml##align##menuBtnAlignRight")
            }
            else if(strId === "menuBtnAlignHCenter"){//水平居中
                cpp_tool.send_cmd("ProcessCad2D","Qml##align##menuBtnAlignHCenter")
            }
            else if(strId === "menuBtnAlignTop"){//顶部对齐
                cpp_tool.send_cmd("ProcessCad2D","Qml##align##menuBtnAlignTop")
            }
            else if(strId === "menuBtnAlignBottom"){//底部对齐
                cpp_tool.send_cmd("ProcessCad2D","Qml##align##menuBtnAlignBottom")
            }
            else if(strId === "menuBtnAlignVCenter"){//垂直居中
                cpp_tool.send_cmd("ProcessCad2D","Qml##align##menuBtnAlignVCenter")
            }
            else if(strId === "menuBtnAlignHVCenter"){//居中对齐
                cpp_tool.send_cmd("ProcessCad2D","Qml##align##menuBtnAlignHVCenter")
            }
            else if(strId === "menuSizeAlignColumn"){//纵向等间距
                cpp_tool.send_cmd("ProcessCad2D","Qml##size_align##menuSizeAlignColumn")
            }
            else if(strId === "menuSizeAlignRow"){//横向等间距
                cpp_tool.send_cmd("ProcessCad2D","Qml##size_align##menuSizeAlignRow")
            }
            else if(strId === "menuSizeAlignSameWidth"){//等宽
                cpp_tool.send_cmd("ProcessCad2D","Qml##size_align##menuSizeAlignSameWidth")
            }
            else if(strId === "menuSizeAlignSameHeight"){//等高
                cpp_tool.send_cmd("ProcessCad2D","Qml##size_align##menuSizeAlignSameHeight")
            }
            else if(strId === "menuSizeAlignSame"){//等尺寸
                cpp_tool.send_cmd("ProcessCad2D","Qml##size_align##menuSizeAlignSame")
            }

            else if(strId === "menuXmirror"){//水平镜像
                cpp_tool.send_cmd("ProcessCad2D","Qml##mirror##menuXmirror")
            }
            else if(strId === "menuYmirror"){//垂直镜像
                cpp_tool.send_cmd("ProcessCad2D","Qml##mirror##menuYmirror")
            }
            else if(strId === "menuMoveToRT"){//移动到右上角
                cpp_tool.send_cmd("ProcessCad2D","Qml##moveto##menuMoveToRT")
            }
            else if(strId === "menuMoveToRB"){//移动到右下角
                cpp_tool.send_cmd("ProcessCad2D","Qml##moveto##menuMoveToRB")
            }
            else if(strId === "menuMoveToLT"){//移动到左上角
                cpp_tool.send_cmd("ProcessCad2D","Qml##moveto##menuMoveToLT")
            }
            else if(strId === "menuMoveToLB"){//移动到左下角
                cpp_tool.send_cmd("ProcessCad2D","Qml##moveto##menuMoveToLB")
            }
            else if(strId === "menuMoveToCen"){//移动到中心
                cpp_tool.send_cmd("ProcessCad2D","Qml##moveto##menuMoveToCen")
            }
            else if(strId === "menuCCW"){//逆时针旋转90度
                cpp_tool.send_cmd("ProcessCad2D","Qml##rotate##menuCCW")
            }
            else if(strId === "menuCW"){//顺时针旋转90度
                cpp_tool.send_cmd("ProcessCad2D","Qml##rotate##menuCW")
            }
            else if(strId === "menuRollOver"){//旋转180度
                cpp_tool.send_cmd("ProcessCad2D","Qml##rotate##menuRollOver")
            }

        }

        onSignalMenuSelected:
        {
            console.log(strMenuId.strText)
//            if(strMenuId.strText === "")
//            {

//            }

//            btnChange.resetComboStyle()
        }

        Connections
        {
            target: cpp_signal
            onQml_FinishDraw:
            {
//                btnChange.resetComboStyle()
            }
        }
    }

    CamButton_Combo
    {
        id: btnOptimization

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: menuChange.left
        anchors.top: menuChange.bottom

        bAllowChoose: true
        strText: qsTr("优化")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Optimize.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Optimize.png"
        offset: 10
        Component.onCompleted:
        {
            button_width = 0
            btnOptimization.insertItem(qsTr("干涉检查"), false)
            btnOptimization.insertItem(qsTr("曲线平滑"), false)
            btnOptimization.insertItem(qsTr("去除重复线"), false)
            btnOptimization.insertItem(qsTr("去除小图形"), false)
            btnOptimization.insertItem(qsTr("合并相连线"), false)
//            btnOptimization.insertItem(qsTr("强制闭合曲线"), false)
//            btnOptimization.insertItem(qsTr("简化节点"), false)
//            btnOptimization.insertItem(qsTr("填充"), false)
            //btnOptimization.insertItem(qsTr("修剪零件"), false)
            //btnOptimization.insertItem("切碎", false)
        }
        onCurrentSelectChange:
        {
            if(iSelectIndex === 0){//干涉检查
                cpp_tool.send_cmd("ProcessCad2D","Qml##curve_optimize##check_interference")
            }
            else if(iSelectIndex ===1){//曲线平滑
                Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Tech/SmoothCurve.qml").createObject(m_front)
            }
            else if(iSelectIndex ===2){//去除重复线
                Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Tech/ClearRepeatCurve.qml").createObject(m_front)
            }
            else if(iSelectIndex ===3){//去除小图形
                Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Tech/ClearMicroCurve.qml").createObject(m_front)
            }
            else if(iSelectIndex ===4){//合并相连线
                Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Tech/Combine.qml").createObject(m_front)
            }
            else if(iSelectIndex ===5){//强制闭合曲线
                Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Tech/CloseCurve.qml").createObject(m_front)
            }
            else if(iSelectIndex ===6){//简化节点
                cpp_tool.send_cmd("ProcessCad2D","Qml##curve_optimize##simplify_nodes")
            }
            else if(iSelectIndex ===7){//填充
                Qt.createComponent("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CamTechOperator/Tech/Fill.qml").createObject(m_front)
            }
            else if(iSelectIndex ===8){//修剪零件
                cpp_tool.send_cmd("ProcessCad2D","Qml##curve_optimize##trim_piece")
            }

            btnOptimization.resetComboStyle()

        }

        Connections
        {
            target: cpp_signal
            onQml_FinishDraw:
            {
                btnOptimization.resetComboStyle()
            }
        }

    }

    CamButton_Combo
    {
        id: btnGroup

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: menuChange.right
        anchors.top: btnPiece.top

        bAllowChoose: true
        strText: qsTr("群组")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Grouping.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Grouping.png"
        offset: 10
        Component.onCompleted:
        {
            button_width = 0
            btnGroup.insertItem(qsTr("设为群组"), false)
            btnGroup.insertItem(qsTr("选择所有群组"), false)
            btnGroup.insertItem(qsTr("打散选中群组"), false)
            btnGroup.insertItem(qsTr("打散全部群组"), false)
            btnGroup.insertItem(qsTr("炸开选中图形"), false)
//            btnGroup.insertItem("多轮廓共切群组", false)
//            btnGroup.insertItem("炸开多轮廓共切群组", false)
        }

        onCurrentSelectChange:
        {
            if(iSelectIndex === 0){//设为群组
                cpp_tool.send_cmd("ProcessCad2D","Qml##group##set_sel_group")
            }
            else if(iSelectIndex === 1){//选择所有群组
                cpp_tool.send_cmd("ProcessCad2D","Qml##group##sel_all_group")
            }
            else if(iSelectIndex === 2){//打散选中群组
                cpp_tool.send_cmd("ProcessCad2D","Qml##group##break_sel_group")
            }
            else if(iSelectIndex === 3){//打散全部群组
                cpp_tool.send_cmd("ProcessCad2D","Qml##group##break_all_group")
            }
            else if(iSelectIndex === 4){//炸开选中图形
                cpp_tool.send_cmd("ProcessCad2D","Qml##group##explode_sel_draw")
            }
            else if(iSelectIndex === 5){//多轮廓共切群组
                cpp_tool.send_cmd("ProcessCad2D","Qml##group##com_edge_grouop")
            }
            else if(iSelectIndex === 6){//炸开多轮廓共切群组
                cpp_tool.send_cmd("ProcessCad2D","Qml##group##explode_com_edge_grouop")
            }

            btnGroup.resetComboStyle()

        }

        Connections
        {
            target: cpp_signal
            onProperty_type: { // ttype
                if(ttype === "null"){
                    btnGroup.enabled = false
                }
                else {
                    if(ttype === "vector"){
                        btnGroup.enabled = true
                    }
                    else{
                        btnGroup.enabled = false
                    }
                }
            }
            onQml_FinishDraw:
            {
                btnGroup.resetComboStyle()
            }
        }
    }



    CamButton_Combo
    {
        id: btnSetting

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: btnGroup.left
        anchors.top: btnGroup.bottom


        //bAllowChoose: true
        strText: qsTr("设置")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Setup.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Setup.png"
        offset: 10
        onClick: {
            cpp_tool.send_cmd("ProcessCad2D","Qml##open_setting")
        }

        onCurrentSelectChange:{
            if(iSelectIndex === 0){//
                add_qml("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/ParaSet/ParaSet.qml",m_front)
            }
            else if(iSelectIndex === 1){
//                cpp_tool.send_cmd("ProcessCad2D","Qml##testing")
                cpp_tool.send_cmd("MaxLaserCam","Qml##autoSaveDxfFile")
            }
            else if(iSelectIndex === 2){//文件管理
                Qt.createComponent("qrc:/PreviewCad2D/FilePreview/FilePreviewInterface.qml").createObject(m_front);
            }

            btnSetting.resetComboStyle()

        }

        Component.onCompleted:
        {
            btnSetting.insertItem(qsTr("CAM设置"), false)
//            btnSetting.insertItem(qsTr("测试"), false)
//            btnSetting.insertItem(qsTr("文件管理"), false)

        }
        Connections
        {
            target: cpp_signal
            onQml_FinishDraw:
            {
                btnSetting.resetComboStyle()
            }
        }

    }

    // 串口通讯按钮
    CamButton_Normal
    {
        id: btnSerialPort

        visible: false // 隐藏此按钮

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: btnSetting.right
        anchors.top: btnSetting.top

        bAllowChoose: false
        strText: qsTr("通讯")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Settings.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Settings.png"
        offset: 10

        onBtnClicked: {
            // 通过主界面的属性切换串口面板显示状态
            if (m_para.mainwin) {
                m_para.mainwin.serialPanelVisible = !m_para.mainwin.serialPanelVisible
                if (m_para.mainwin.serialPanelVisible) {
                    m_para.mainwin.serialPanelWidth = 320
                } else {
                    m_para.mainwin.serialPanelWidth = 0
                }
            }
        }
    }

    CamButton_Normal
    {
        id: btnNestingMaterial

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: btnGroup.left
        anchors.top: btnSetting.bottom

        bAllowChoose: false
        strText: qsTr("套料")
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Nesting.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/Nesting.png"
        offset: 10
        visible:parseInt(cpp_para.try_get_para("m_nEnableNest","0"))===1

        onBtnClicked: {
            cpp_tool.send_cmd("ProcessCad2D","Qml##nesting##creat_nest_base_draw");
            Qt.createComponent("qrc:/NestCad2D/Module/MainFrame.qml").createObject(m_front);

        }
    }

    CamButton_Check
    {
        id: checkSelProcess

        anchors.left: btnNestingMaterial.right
        anchors.top: btnNestingMaterial.top
        anchors.topMargin: 6
        width: parent.width / 4
        height: 20//(parent.height - 20) / 3

        strText: qsTr("选中加工")
        para_name: "m_nEnableSelProcess"
        Component.onCompleted: {
            cpp_para.set_para("m_nEnableSelProcess","0")
        }
    }

    CamButton_Normal
    {
        id: btnMapLayer

        width: parent.width / 4
        height: (parent.height - 20) / 3
        anchors.left: btnSetting.left
        anchors.top: btnSetting.bottom

        bAllowChoose: true
        visible: false
        strText: qsTr("图层映射")
    }

//    CamButton_Check
//    {
//        id: btnChooseWork

//        width: parent.width / 3
//        height: (parent.height - 20) / 3
//        anchors.left: btnModify.left
//        anchors.top: btnModify.bottom

//        bAllowChoose: true
//        strText: "选中加工"
//    }
}
