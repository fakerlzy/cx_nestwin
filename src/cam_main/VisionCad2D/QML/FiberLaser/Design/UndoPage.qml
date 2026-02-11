import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Rectangle {
    x: parent.width
    y: undo.y+tool_flow.y
    width: 80*dShowRatio_W
    height: 40*dShowRatio_H
    visible: false
    border.width: 1
    property var undo_type:"key#CZ"
    Flow {
        anchors.fill: parent
        JColor_Icon {
            icon_src: "qrc:/Cad2D/FiberLaser/Image/design/undo.png"
            icon_checked_src:"qrc:/Cad2D/FiberLaser/Image/design/undo_check.png"
            tips:qsTr("回退")
            onClick: {cpp_tool.send_cmd("CadMgr2D","key#CZ")
                undo.icon_src = icon_src;
                undo.icon_checked_src =icon_src
                undo.tImage.source = icon_src
                undo_type = "key#CZ"
                undo.tips = tips
            }
        }
        JColor_Icon {
            icon_src: "qrc:/Cad2D/FiberLaser/Image/design/redo.png"
            icon_checked_src: "qrc:/Cad2D/FiberLaser/Image/design/redo_check.png"
            tips:qsTr("前进")
            onClick: {cpp_tool.send_cmd("CadMgr2D","key#CY")
                undo.icon_src = icon_src;
                undo.icon_checked_src =icon_src
                undo.tImage.source = icon_src
                undo_type = "key#CY"
                undo.tips = tips
            }
        }
    }

    // 功能函数
    function show_undo_page(){
        undo_page.visible = !undo_page.visible
    }

    function triggle_icon(){
        // 获取对象

        // 切换图标

        // 告诉C++当前绘制的曲线类型
        cpp_tool.send_cmd("CadMgr2D", undo_type);
        // 关闭这个界面
        shape_page.visible = false
    }

}
