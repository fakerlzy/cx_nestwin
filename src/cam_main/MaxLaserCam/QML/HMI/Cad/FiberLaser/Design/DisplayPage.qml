import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Rectangle {
    width: 80*dShowRatio_W
    height: 40*dShowRatio_H
    visible: false
    border.width: 1*dShowRatio_Min


    // 数据部分
    ListModel {
        id: m_data
        ListElement { disp_type: "user_copy";mtips:qsTr("复制"); icon: "qrc:/Cad2D/FiberLaser/Image/design/copy.png";} //font.family:localFont.name}
        ListElement { disp_type: "user_cut";mtips:qsTr("粘贴"); icon: "qrc:/Cad2D/FiberLaser/Image/manage_bar/剪切.png"; }//font.family:localFont.name}
    }

    // 代理界面部分
    Component {
        id: m_delegate
        JColor_Icon {
            icon_src: icon
            tips: mtips
            onClick:{
                // 设置GridView的当前索引
                grid_view.currentIndex = index
                // 告诉C++当前绘制的曲线类型
                cpp_tool.set_cursor(Qt.DragCopyCursor)

                cpp_tool.send_cmd("ProcessCad2D", "Qml##"+disp_type)//
                // 切换主界面的图标
                display.icon_src = icon
                display.icon_checked_src = icon
                display.tImage.source = icon
                // 关闭这个界面
                display_page.visible = false
                display.tips = mtips
            }
        }
    }
    // 总控件部分
    GridView {
        id: grid_view
        anchors.fill: parent
        model: m_data
        delegate: m_delegate
        cellWidth: 40*dShowRatio_Min
        cellHeight: 40*dShowRatio_Min
        focus: true
        currentIndex:0
    }

    // 功能函数
    function show_display_page(){
        display_page.visible = !display_page.visible
    }

    function triggle_icon(){
        // 获取对象
        var ele = m_data.get(grid_view.currentIndex)
        // 告诉C++当前绘制的曲线类型
        cpp_tool.set_cursor(Qt.DragCopyCursor)

        cpp_tool.send_cmd("ProcessCad2D", "Qml##"+ele.disp_type);//
        // 关闭这个界面
        display_page.visible = false
    }
}
