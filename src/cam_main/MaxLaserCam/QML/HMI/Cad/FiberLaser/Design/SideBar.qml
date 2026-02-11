import QtQuick 2.9
import QtQuick.Controls 2.2
import QtQuick.Dialogs 1.2
import JHQML 1.0
import "../CAD"
Item {
    width: 50*dShowRatio_W
    implicitHeight: 600*dShowRatio_H
    property var gridwidth: 42*dShowRatio_W
    // 上面两个按钮
    Flow {
        id: tfiledo
        x:5*dShowRatio_W
        y: 5*dShowRatio_H
        width: parent.width
        height: 290*dShowRatio_H
        spacing: 14*dShowRatio_H

//        JColor_Icon {
//            icon_src: "qrc:/Image/design/model.png"
//            icon_normal_color: "#9ac6ff"
//            tips: qsTr("材料库")
//        }

        JColor_Icon {
            icon_src: "qrc:/Cad2D/FiberLaser/Image/design/new.png"
            icon_checked_src:"qrc:/Cad2D/FiberLaser/Image/design/new_check.png"
            icon_normal_color: "gray"//"#9ac6ff"
            offset: 16*dShowRatio_W
            width: gridwidth//42*dShowRatio_W
            height:gridwidth// 42*dShowRatio_W
            tips: qsTr("新建")
            onClick: {
                add_qml("qrc:/Cad2D/FiberLaser/CAD/AddNewCad.qml",m_front)
            }
        }

        JColor_Icon {
            icon_src: "qrc:/Cad2D/FiberLaser/Image/design/save.png"
            icon_checked_src:"qrc:/Cad2D/FiberLaser/Image/design/save_check.png"
            icon_normal_color: "gray"//"#9ac6ff"
            offset: 16*dShowRatio_W
            width: gridwidth//42*dShowRatio_W
            height:gridwidth// 42*dShowRatio_W
            tips: qsTr("保存")
            onClick: {
                cpp_tool.send_cmd("ProcessCad2D","Qml##savefile")
            }
        }

        JColor_Icon {
            icon_src: "qrc:/Cad2D/FiberLaser/Image/design/saveas.png"
            icon_checked_src:"qrc:/Cad2D/FiberLaser/Image/design/saveas_check.png"
            icon_normal_color: "gray"//"#9ac6ff"
            offset: 16*dShowRatio_W
            width: gridwidth//42*dShowRatio_W
            height:gridwidth// 42*dShowRatio_W
            tips: qsTr("另存为")
            onClick: {
                cpp_tool.send_cmd("ProcessCad2D","Qml##saveas")
            }
            //visible: false
        }
        JColor_Icon {
            icon_src: "qrc:/Cad2D/FiberLaser/Image/design/open.png"
            icon_checked_src:"qrc:/Cad2D/FiberLaser/Image/design/open_check.png"
            icon_normal_color: "gray"//"#9ac6ff"
            offset: 16*dShowRatio_W
            width: gridwidth//42*dShowRatio_W
            height:gridwidth// 42*dShowRatio_W
            tips: qsTr("打开")
            onClick: {
                cpp_tool.send_cmd("ProcessCad2D","Qml##openfile")
            }
        }

        JColor_Icon { //导入文件
            icon_src: "qrc:/Cad2D/FiberLaser/Image/design/import.png"
            icon_checked_src:"qrc:/Cad2D/FiberLaser/Image/design/import_check.png"
            icon_normal_color: "gray"//"#9ac6ff"
            offset: 16*dShowRatio_W
            width: gridwidth//42*dShowRatio_W
            height:gridwidth// 42*dShowRatio_W
            tips: qsTr("插入图形")
            onClick: {
                //cpp_tool.send_cmd("CadMgr2D","readdxf")
                //20230623注释 替换成系统的读取文件
                //add_qml("qrc:/FilePage/FilePage.qml", m_front)
                var filepath = cpp_main.get_filename("导入文件", "D:/Files/dxf", "DXF Files (*.dxf)")
                if(filepath){
                    ProcessCad2D.simple_cmd("openfile##"+filepath+"##"+"cadqml_"+m_para.cur_name_text)
                }
            }
        }
    }

    // 中间隔断线
    Rectangle {
        id: seg
        width: parent.width
        height: 1
        anchors.top: tfiledo.bottom
//        y: 280*dShowRatio_W
        color: "lightgray"
    }

    // 下面功能图标
    Flow {
        x:6*dShowRatio_W
        id: tool_flow
        width: parent.width
        anchors.bottomMargin: 0
        anchors.top: seg.bottom
        anchors.topMargin: 5*dShowRatio_H
        anchors.bottom: parent.bottom
        spacing: 14*dShowRatio_H

        JColor_Icon { //手型选项
            id:selHand
            icon_src: "qrc:/Cad2D/FiberLaser/Image/design/hand.png"
            icon_checked_src: "qrc:/Cad2D/FiberLaser/Image/design/hand_check.png"
            tips: qsTr("拖动画布")
            checkable: true
            icon_checked_color: "#80BAFF" //"#0ac6ff"
            icon_normal_color: "gray"
            offset: 16*dShowRatio_W
            width: gridwidth//42*dShowRatio_W
            height:gridwidth// 42*dShowRatio_W
            onClick: {
                cpp_tool.set_cursor(":/Cad2D/FiberLaser/Image/cursor/cursor1.png")
                cpp_tool.send_cmd("ProcessCad2D","Qml##mouse##2")
                selMouse.update_btn_color(false)
                eageMouse.update_btn_color(false)
                ptEditMouse.update_btn_color(false)
            }
        }
        JColor_Icon { //鼠标选择
            id:selMouse
            icon_src: "qrc:/Cad2D/FiberLaser/Image/design/select.png"
            icon_checked_src: "qrc:/Cad2D/FiberLaser/Image/design/select_check.png"
            tips: qsTr("选择")
            checkable: true
            icon_checked_color: "#80BAFF"//"#0ac6ff"
            icon_normal_color: "gray"
            offset: 16*dShowRatio_W
            width: gridwidth//42*dShowRatio_W
            height:gridwidth// 42*dShowRatio_W
            onClick: {
                cpp_main.set_cursor("default")
                cpp_main.send_cmd("ProcessCad2D","Qml##mouse##0");
                selHand.update_btn_color(false)
                eageMouse.update_btn_color(false)
                ptEditMouse.update_btn_color(false)
                selMouse.update_btn_color(true)
            }
            Component.onCompleted: {
                update_btn_color(true)
            }
        }
        JColor_Icon { //提取轮廓
            id:eageMouse
            icon_src: "qrc:/Cad2D/FiberLaser/Image/design/提取轮廓.png"
            icon_checked_src: "qrc:/Cad2D/FiberLaser/Image/design/提取轮廓.png"
            tips: qsTr("提取轮廓")
            visible: false
            checkable: true
            icon_checked_color: "#0ac6ff"
            icon_normal_color: "gray"
            onClick: {
                cpp_tool.set_cursor("default")
                cpp_tool.send_cmd("ProcessCad2D","Qml##mouse#4");
                selMouse.update_btn_color(false)
                selHand.update_btn_color(false)
                ptEditMouse.update_btn_color(false)
                eageMouse.update_btn_color(true)
            }
        }
        JColor_Icon { //节点编辑
            id:ptEditMouse
            icon_src: "qrc:/Cad2D/FiberLaser/Image/design/节点编辑.png"
            icon_checked_src: "qrc:/Cad2D/FiberLaser/Image/design/节点编辑.png"
            tips: qsTr("节点编辑")
            checkable: true
            icon_checked_color: "#0ac6ff"
            icon_normal_color: "gray"
//            visible: false
            onClick: {
                cpp_tool.set_cursor(":/Cad2D/FiberLaser/Image/cursor/cursor_edit.png")
                cpp_tool.send_cmd("ProcessCad2D","Qml##mouse##3");
                selHand.update_btn_color(false)
                selMouse.update_btn_color(false)
                eageMouse.update_btn_color(false)
                ptEditMouse.update_btn_color(true)
            }
        }
        JColor_Icon { //形状选择
            id: shape
            icon_src: "qrc:/Cad2D/FiberLaser/Image/design/shape4.png"
            icon_normal_color: "gray"
            tips: qsTr("多边形")
            offset: 16*dShowRatio_W
            width: gridwidth//42*dShowRatio_W
            height:gridwidth// 42*dShowRatio_W
            onClick: {
                shape_page.triggle_icon()
                selMouse.update_btn_color(true)
                selHand.update_btn_color(false)
                eageMouse.update_btn_color(false)
                ptEditMouse.update_btn_color(false)
            }
            onFocusChanged: {
                if(!focus){
                    shape_page.visible = false                    
                }
            }
            //加右下角
            Image {
                source: "qrc:/Cad2D/FiberLaser/Image/design/corner.png"
                width: 15*dShowRatio_W
                height: 15*dShowRatio_H
                anchors.right: parent.right
                anchors.bottom: parent.bottom
            }
            MouseArea {
                width: 18*dShowRatio_W
                height: 18*dShowRatio_H
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                hoverEnabled: true
                onClicked: {
                    //shape_page.show_shape_page()
                    //shape.forceActiveFocus()
                    selMouse.update_btn_color(true)
                    selHand.update_btn_color(false)
                    eageMouse.update_btn_color(false)
                    ptEditMouse.update_btn_color(false)

                }
                onEntered: {
                    shape_page.show_shape_page()
                    shape.forceActiveFocus()
                }
                onExited: {

                }
            }
        }
        JColor_Icon { //文本选项
            icon_src: "qrc:/Cad2D/FiberLaser/Image/design/text.png"
            icon_checked_src:"qrc:/Cad2D/FiberLaser/Image/design/text_check.png"
            icon_normal_color: "gray"
            offset: 16*dShowRatio_W
            width: gridwidth//42*dShowRatio_W
            height:gridwidth// 42*dShowRatio_W
            tips: qsTr("文字")
            onClick: {
                cpp_tool.set_cursor(":/Cad2D/FiberLaser/Image/design/cursorText.png")
                cpp_tool.send_cmd("ProcessCad2D","Qml##draw##Text")
            }
        }
        JColor_Icon { //缩放选项
            id: zoom
            icon_src: "qrc:/Cad2D/FiberLaser/Image/design/zoom.png"
            icon_checked_src:"qrc:/Cad2D/FiberLaser/Image/design/zoom_check.png"
            icon_normal_color: "gray"
            tips:qsTr("显示幅面")
            onClick: zoom_page.triggle_icon()
            offset: 20*dShowRatio_W
            width: gridwidth//42*dShowRatio_W
            height:gridwidth// 42*dShowRatio_W
            onFocusChanged: {
                if(!focus){
                    zoom_page.visible = false
                }
            }
            //加右下角
            Image {
                source: "qrc:/Cad2D/FiberLaser/Image/design/corner.png"
                width: 15*dShowRatio_W
                height: 15*dShowRatio_H
                anchors.right: parent.right
                anchors.bottom: parent.bottom
            }
            MouseArea {
                width: 18*dShowRatio_W
                height: 18*dShowRatio_H
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                hoverEnabled: true
                onClicked: {
//                    zoom_page.show_zoom_page()
//                    zoom.forceActiveFocus()
                }
                onEntered: {
                    zoom.forceActiveFocus()
                    zoom_page.show_zoom_page()
//                    zoom.forceActiveFocus()
                }
                onExited: {

                }
            }

        }

        JColor_Icon { //撤销和取消撤销选项
            id: undo
            icon_src: "qrc:/Cad2D/FiberLaser/Image/design/undo.png"
            icon_checked_src:"qrc:/Cad2D/FiberLaser/Image/design/undo_check.png"
             icon_normal_color: "gray"
             offset: 16*dShowRatio_W
             width: gridwidth//42*dShowRatio_W
             height:gridwidth// 42*dShowRatio_W
             tips: qsTr("回退")
            onClick: undo_page.triggle_icon()
            onFocusChanged: {
                if(!focus){
                    undo_page.visible = false
                }
            }
            //加右下角
            Image {
                source: "qrc:/Cad2D/FiberLaser/Image/design/corner.png"
                width: 15*dShowRatio_W
                height: 15*dShowRatio_H
                anchors.right: parent.right
                anchors.bottom: parent.bottom

            }
            MouseArea {
                width: 18*dShowRatio_W
                height: 18*dShowRatio_H
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                hoverEnabled: true
                onClicked: {
//                    undo_page.show_undo_page()
//                    undo.forceActiveFocus()
                }
                onEntered: {
                    undo_page.show_undo_page()
                    undo.forceActiveFocus()
                }
                onExited: {

                }
            }

        }

        JColor_Icon { //复制粘贴
            id: display
            icon_src: "qrc:/Cad2D/FiberLaser/Image/design/copy.png"
            icon_checked_src:"qrc:/Cad2D/FiberLaser/Image/design/copy_check.png"
            icon_normal_color: "gray" //"#9ac6ff"
            offset: 16*dShowRatio_W
            width: gridwidth//42*dShowRatio_W
            height:gridwidth// 42*dShowRatio_W
            tips: qsTr("复制")
            onClick:{
                display_page.triggle_icon()
            }
            onFocusChanged: {
                if(!focus){
                    display_page.visible = false
                }
            }
            //加右下角
            Image {
                source: "qrc:/Cad2D/FiberLaser/Image/design/corner.png"
                width: 15*dShowRatio_W
                height: 15*dShowRatio_H
                anchors.right: parent.right
                anchors.bottom: parent.bottom
            }
            MouseArea {
                width: 18*dShowRatio_W
                height: 18*dShowRatio_H
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                hoverEnabled: true
                onClicked: {
//                    display_page.show_display_page()
//                    display.forceActiveFocus()
                }
                onEntered: {
                    display_page.show_display_page()
                    display.forceActiveFocus()
                }
                onExited: {

                }
            }

        }
        JColor_Icon { //cad对齐
            id: align
            icon_src: "qrc:/Cad2D/FiberLaser/Image/manage_bar/移动到中心.png"
            tips: qsTr("移到中心")

            onClick: align_page.triggle_icon()
            visible: false
            onFocusChanged: {
                if(!focus){
                    align_page.visible = false
                }
            }
            //加右下角
            Image {
                source: "qrc:/Cad2D/FiberLaser/Image/design/corner.png"
                width: 15*dShowRatio_W
                height: 15*dShowRatio_H
                anchors.right: parent.right
                anchors.bottom: parent.bottom
            }
            MouseArea {
                width: 18*dShowRatio_W
                height: 18*dShowRatio_H
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                hoverEnabled: true
                onClicked: {
//                    align_page.show_align_page()
//                    align.forceActiveFocus()
                }
                onEntered: {
                    align_page.show_align_page()
                    align.forceActiveFocus()
                }
                onExited: {
                    //align_page.show_align_page()
                }
            }

        }
        JColor_Icon { //cad图形变换
            id: mtransform
            icon_src: "qrc:/Cad2D/FiberLaser/Image/manage_bar/水平镜像.png"
            tips: qsTr("水平镜像")
            onClick: mtransform_page.triggle_icon()
            visible: false
            onFocusChanged: {
                if(!focus){
                    mtransform_page.visible = false
                }
            }
            //加右下角
            Image {
                source: "qrc:/Cad2D/FiberLaser/Image/design/corner.png"
                width: 15*dShowRatio_W
                height: 15*dShowRatio_H
                anchors.right: parent.right
                anchors.bottom: parent.bottom
            }
            MouseArea {
                width: 18*dShowRatio_W
                height: 18*dShowRatio_H
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                onClicked: {
                    mtransform_page.show_mtransform_page()
                    mtransform.forceActiveFocus()
                }
            }
        }

        JColor_Icon { //图层选色
            id: color_pen
            icon_src: "qrc:/Cad2D/FiberLaser/Image/design/layer.png"
            icon_checked_src:"qrc:/Cad2D/FiberLaser/Image/design/layer_check.png"
            icon_normal_color: m_para.pen_color
            offset: 16*dShowRatio_W
            width: gridwidth//42*dShowRatio_W
            height:gridwidth// 42*dShowRatio_W
            tips: qsTr("图层选色")
            onClick: {
                pen_page.select_color(pen_page.mindex)

            }
            onFocusChanged: {
                if(!focus){
                    pen_page.visible = false
                }

            }
            onEnter: {
//                pen_page.show_pen_page()
//                color_pen.forceActiveFocus()//执行此函数才能让color_pen接收到鼠标焦点变化消息
            }
//            onExit: {

//            }

            //加右下角
            Image {
                source: "qrc:/Cad2D/FiberLaser/Image/design/corner.png"
                width: 15*dShowRatio_W
                height: 15*dShowRatio_W
                anchors.right: parent.right
                anchors.bottom: parent.bottom
            }
            MouseArea {
                width: 18*dShowRatio_W
                height: 18*dShowRatio_W
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                hoverEnabled: true
                onClicked: {
//                    pen_page.show_pen_page()
//                    color_pen.forceActiveFocus()//执行此函数才能让color_pen接收到鼠标焦点变化消息
                }
                onEntered: {
                    pen_page.show_pen_page()
                    color_pen.forceActiveFocus()//执行此函数才能让color_pen接收到鼠标焦点变化消息
//                    pen_page.select_color(pen_page.mindex)
                }
                onExited: {

                }
            }

        }

    }

    // 显示笔界面
    PenPage {
        id: pen_page
        x: parent.width-2
        y: color_pen.y+tool_flow.y-height+color_pen.height
    }

    // 显示曲线界面
    ShapePage {
        id: shape_page
        x: parent.width
        y: shape.y+tool_flow.y-height+shape.height
    }
    ZoomPage {
        id:zoom_page
        x:parent.width
        y:zoom.y + tool_flow.y-height+zoom.height
    }

    // 显示undo界面
    UndoPage {
        id: undo_page
        x: parent.width
        y: undo.y + tool_flow.y-height+undo.height
    }
    DisplayPage {
        id:display_page
        x:parent.width
        y:display.y + tool_flow.y-height+display.height
    }
    AlignPage {
        id:align_page
        x:parent.width
        y:align.y + tool_flow.y-height+align.height
    }
    MTransformPage {
        id:mtransform_page
        x:parent.width
        y:mtransform.y + tool_flow.y-height+mtransform.height
    }

    Connections {
        target: cpp_signal

        onUpdate_color:{ //(color)
            m_para.pen_color = color
        }

    }



}
