import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Rectangle {
    width: 160*dShowRatio_W
    height: 40*dShowRatio_H
    visible: false
    border.width: 1

    // 数据部分
    ListModel {
        id: m_data
        ListElement { zoom_type: "breadth"; mtips:qsTr("显示幅面");     icon: "qrc:/Cad2D/FiberLaser/Image/design/showpage.png";}//页面范围
        ListElement { zoom_type: "drawdatarange"; mtips:qsTr("显示全部");  icon: "qrc:/Cad2D/FiberLaser/Image/design/showall.png"; }//数据范围
        ListElement { zoom_type: "seldatarange"; mtips:qsTr("显示已选");   icon: "qrc:/Cad2D/FiberLaser/Image/design/showselect.png";}//已选范围
        ListElement { zoom_type: "rectdatarange";mtips:qsTr("显示框选"); icon: "qrc:/Cad2D/FiberLaser/Image/design/showrange.png";  }//框选查看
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
                cpp_tool.send_cmd("ProcessCad2D","Qml##"+ zoom_type);//
                // 切换主界面的图标
                zoom.icon_src = icon
                zoom.icon_checked_src = icon
                zoom.tImage.source = icon
                // 关闭这个界面
                zoom_page.visible = false
                zoom.tips = mtips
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
    }

    // 功能函数
    function show_zoom_page(){
        zoom_page.visible = !zoom_page.visible
    }

    function triggle_icon(){
        // 获取对象
        var ele = m_data.get(grid_view.currentIndex)
        // 告诉C++当前绘制的曲线类型
        cpp_tool.send_cmd("ProcessCad2D", "Qml##"+ele.zoom_type);//
        if(grid_view.currentIndex==3){
            cpp_tool.set_cursor(ele.icon)
        }

        // 关闭这个界面
        zoom_page.visible = false
    }
}
