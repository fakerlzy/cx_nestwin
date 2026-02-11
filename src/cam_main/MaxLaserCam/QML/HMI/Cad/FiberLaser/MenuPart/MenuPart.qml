import QtQuick 2.0

BasePart {
    id:tpart
    y: 30*dShowRatio_H
    width: 100*dShowRatio_W
    color: "#ffffff"
    border.color: "lightgray"
    border.width: 1

    //把所有菜单收集起来并传入PartItem里，用于每次鼠标滑入都
    //关闭所有二级菜单，然后打开自己的二级菜单
    property var    allSubDir:[]         //所有二级菜单
    property var    dirNum:0         //二级菜单数量

//    MouseArea{
//        id:menu_area
//        anchors.fill: parent
//        hoverEnabled: true

//        onEntered: {
//            mouse.accepted = true
//        }
//        onExited: {
//            checkclose("qrc:/MenuPart/MenuPart.qml",m_front)
//            checkclose("qrc:/MenuPart/VisionPart.qml",m_front)
//            checkclose("qrc:/MenuPart/ViewPart.qml",m_front)
//            checkclose("qrc:/MenuPart/CurvePart.qml",m_front)
//            checkclose("qrc:/MenuPart/HelpPart.qml",m_front)
//        }

//    }



    Component.onCompleted: {
        tcoorX = input_para["tcoorX"]
        tcoorY = input_para["tcoorY"]
        nType = input_para["nType"]
        x = tcoorX
        y = tcoorY


        //把二级菜单都赋值到数组
        allSubDir[0] = "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/MenuPart/VisionPart.qml"
        allSubDir[1] = "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/MenuPart/ViewPart.qml"
        allSubDir[2] = "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/MenuPart/PagePart.qml"
        allSubDir[3] = "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/MenuPart/HelpPart.qml"
        dirNum =4

        if(nType===0||nType===1){
            height = 90
            width = 100
        }
        else if(nType===2||nType===3){
            height = 150
            width = 150
        }
        else if(nType==5){
            //编辑节点模式
            height = 120
            width = 100
        }
    }

    Flow {
        id:tflow
        anchors.fill: parent
        anchors.margins: 1
        clip: true

//

        PartItem { //
            tag: qsTr("添加到零件库")
            item_dirNum: dirNum
            item_allSubDir: allSubDir
            visible: (nType===2 || nType===3)&&parseInt(cpp_para.try_get_para("m_nEnableNest","0"))===1
            onClick: {
                cpp_tool.send_cmd("ProcessCad2D","Qml##nesting##add_part")
                tpart.destroy()
            }
        }
        PartItem { //
            tag: qsTr("添加到板材库")
            item_dirNum: dirNum
            item_allSubDir: allSubDir
            visible: (nType===2 || nType===3)&&parseInt(cpp_para.try_get_para("m_nEnableNest","0"))===1
            onClick: {
                cpp_tool.send_cmd("ProcessCad2D","Qml##nesting##add_board")
                tpart.destroy()
            }
        }
//        PartItem { //
//            tag: qsTr("添加到模板库")
//            item_dirNum: dirNum
//            item_allSubDir: allSubDir
//            visible: (nType===2 || nType===3)&&parseInt(cpp_para.try_get_para("m_nEnableVisionTemplate","0"))===1
//            onClick: {
//                cpp_tool.send_cmd("ProcessCad2D","Qml##template##add_template")
//                tpart.destroy()
//            }
//        }
        PartItem { //
            tag: qsTr("取消选择")
            item_dirNum: dirNum
            item_allSubDir: allSubDir
            visible: nType===2 || nType===3
            onClick: {
                cpp_main.send_cmd("ProcessCad2D", "Qml##select##select_null");//取消选择
                tpart.destroy()
            }
        }
        PartItem { //
            id:tinput
            tag: qsTr("撤销")
            item_dirNum: dirNum
            item_allSubDir: allSubDir
            visible: true && nType!=5
            onClick: {
                cpp_tool.send_cmd("ProcessCad2D","key##CZ")
                tpart.destroy()
            }
        }
        PartItem {
            tag: qsTr("重做")
            item_dirNum: dirNum
            item_allSubDir: allSubDir
            visible:true && nType!=5
            onClick: {
                cpp_tool.send_cmd("ProcessCad2D","key##CY")
                tpart.destroy()
            }
        }
        PartItem {
            tag: qsTr("设置波形")
            item_dirNum: dirNum
            item_allSubDir: allSubDir
            visible:nType==5
            onClick: {
                cpp_tool.send_cmd("ProcessCad2D","Qml##edit_point##set_ldc_type")

                tpart.destroy()
            }
        }
        PartItem {
            tag: qsTr("重置全部")
            item_dirNum: dirNum
            item_allSubDir: allSubDir
            visible:nType==5
            onClick: {
                cpp_tool.send_cmd("ProcessCad2D","Qml##edit_point##reset_ldc_type_all")

                tpart.destroy()
            }
        }
        PartItem {
            tag: qsTr("删除节点")
            item_dirNum: dirNum
            item_allSubDir: allSubDir
            visible:nType==5
            onClick: {
                cpp_tool.send_cmd("ProcessCad2D","Qml##edit_point##delete_edit_point")
                tpart.destroy()
            }
        }
        PartItem {
            tag: qsTr("结束编辑")
            item_dirNum: dirNum
            item_allSubDir: allSubDir
            visible:nType==5
            onClick: {
                cpp_tool.send_cmd("ProcessCad2D","Qml##edit_point##finish_edit_mode")
                tpart.destroy()
            }
        }


        PartItem {//有二级菜单，响应功能都在二级菜单里
            tag: qsTr("缩放   >")
            item_dirNum: dirNum
            item_allSubDir: allSubDir
            parentX: tpart.x
            parentY: tpart.y
            visible: true && nType!=5
            subDir: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/MenuPart/PagePart.qml"
            parentDir:"qrc:/MaxLaserCam/HMI/Cad/FiberLaser/MenuPart/MenuPart.qml"

        }



        PartItem {//有二级菜单，响应功能都在二级菜单里
            id:tvision
            tag: qsTr("视觉功能       >")
            item_dirNum: dirNum
            item_allSubDir: allSubDir
            parentX: tpart.x
            parentY: tpart.y
            visible: sys_visiable||fac_visiable||bus_visiable
            subDir: "qrc:/GlassLaser_linux/MenuPart/VisionPart.qml"
            parentDir:"qrc:/GlassLaser_linux/MenuPart/MenuPart.qml"

        }
        PartItem {//有二级菜单，响应功能都在二级菜单里
            id:tview
            tag: qsTr("查看辅助       >")
            item_dirNum: dirNum
            item_allSubDir: allSubDir
            parentX: tpart.x
            parentY: tpart.y
            visible: sys_visiable||fac_visiable||bus_visiable
            subDir: "qrc:/GlassLaser_linux/MenuPart/ViewPart.qml"
            parentDir:"qrc:/GlassLaser_linux/MenuPart/MenuPart.qml"

        }

        PartItem {//有二级菜单，响应功能都在二级菜单里
            id:thelp
            tag: qsTr("帮助          >")
            item_dirNum: dirNum
            item_allSubDir: allSubDir
            parentX: tpart.x
            parentY: tpart.y
            visible: sys_visiable||fac_visiable||bus_visiable
            subDir: "qrc:/GlassLaser_linux/MenuPart/HelpPart.qml"
            parentDir:"qrc:/GlassLaser_linux/MenuPart/MenuPart.qml"

        }


    }


}
