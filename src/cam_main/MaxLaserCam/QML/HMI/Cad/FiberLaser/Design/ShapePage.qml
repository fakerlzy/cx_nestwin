import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Rectangle {
    width: 160*dShowRatio_Min
    height: 80*dShowRatio_Min
    visible: false
    border.width: 1

    // 数据部分
    ListModel {
        id: m_data
        ListElement { shape_type: "Square"; mtips:qsTr("正方形"); icon: "qrc:/Cad2D/FiberLaser/Image/design/shape4.png"; cursor: ":/Cad2D/FiberLaser/Image/design/shape4_cursor.png"; }
        ListElement { shape_type: "Rectangle"; mtips:qsTr("矩形"); icon: "qrc:/Cad2D/FiberLaser/Image/design/shape3.png"; cursor: ":/Cad2D/FiberLaser/Image/design/shape3_cursor.png"; }
        ListElement { shape_type: "Circle"; mtips:qsTr("整圆"); icon: "qrc:/Cad2D/FiberLaser/Image/design/shape6.png"; cursor: ":/Cad2D/FiberLaser/Image/design/shape6_cursor.png"; }
        ListElement { shape_type: "Ellipse"; mtips:qsTr("椭圆"); icon: "qrc:/Cad2D/FiberLaser/Image/design/shape5.png"; cursor: ":/Cad2D/FiberLaser/Image/design/shape5_cursor.png"; }
        ListElement { shape_type: "Line"; mtips:qsTr("直线"); icon: "qrc:/Cad2D/FiberLaser/Image/design/shape9.png"; cursor: ":/Cad2D/FiberLaser/Image/design/shape9_cursor.png"; }
        ListElement { shape_type: "Spline"; mtips:qsTr("曲线"); icon: "qrc:/Cad2D/FiberLaser/Image/design/shape2.png"; cursor: ":/Cad2D/FiberLaser/Image/design/shape2_cursor.png"; }
        ListElement { shape_type: "Polyline"; mtips:qsTr("多边形"); icon: "qrc:/Cad2D/FiberLaser/Image/design/shape1.png"; cursor: ":/Cad2D/FiberLaser/Image/design/shape1_cursor.png"; }
        //ListElement { shape_type: "Point"; mtips:qsTr("点"); icon: "qrc:/Cad2D/FiberLaser/Image/design/shape8.png"; cursor: ":/Cad2D/FiberLaser/Image/design/shape8_cursor.png"; }
        ListElement { shape_type: ""; mtips:qsTr(""); icon: ""; cursor: ""; }
    }

    // 代理界面部分
    Component {
        id: m_delegate
        JColor_Icon {
            icon_src: icon
            tips: mtips
            onClick:{
                if(cursor!==""){
                    // 设置GridView的当前索引
                    grid_view.currentIndex = index
                    // 切换图标
                    cpp_main.set_cursor(cursor)
                    // 告诉C++当前绘制的曲线类型
                    cpp_main.send_cmd("ProcessCad2D", "Qml##draw##"+shape_type);//折线
                    // 切换主界面的图标
                    shape.icon_src = icon
                    shape.icon_checked_src =icon
                    shape.tImage.source = icon
                    shape.tips = mtips
                    // 关闭这个界面
                    shape_page.visible = false
                    selMouse.update_btn_color(true)
                    selHand.update_btn_color(false)
                    eageMouse.update_btn_color(false)
                    ptEditMouse.update_btn_color(false)

                    //cpp_main.setCadFocus();//选择绘制类型后自动把焦点转移到CAD
                }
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
    function show_shape_page(){
        shape_page.visible = !shape_page.visible
    }

    function triggle_icon(){
        // 获取对象
        var ele = m_data.get(grid_view.currentIndex)
        if(ele.cursor!==""){
            // 切换图标
            cpp_main.set_cursor(ele.cursor)
            // 告诉C++当前绘制的曲线类型
            cpp_main.send_cmd("ProcessCad2D", "Qml##draw##"+ele.shape_type);//折线
            // 关闭这个界面
            shape_page.visible = false
            selMouse.update_btn_color(true)
            selHand.update_btn_color(false)
            eageMouse.update_btn_color(false)
            ptEditMouse.update_btn_color(false)

            //cpp_main.setCadFocus();
        }
    }
}
