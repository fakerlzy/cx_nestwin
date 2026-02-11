import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Rectangle {
    width: 164*dShowRatio_Min
    height: 84*dShowRatio_Min
    visible: false
    border.width: 1//*dShowRatio_W

    property var mindex:0
    //数据部分
    property var pen_color: [
        cpp_para.get_para("Color_0"),
        cpp_para.get_para("Color_1"),
        cpp_para.get_para("Color_2"),
        cpp_para.get_para("Color_3"),
        cpp_para.get_para("Color_4"),
        cpp_para.get_para("Color_5"),
        cpp_para.get_para("Color_6"),
        cpp_para.get_para("Color_7")
//        cpp_para.get_para("Color_8"),
//        cpp_para.get_para("Color_9"),
//        cpp_para.get_para("Color_10"),
//        cpp_para.get_para("Color_11")
    ]

    //代理界面部分
    Component {
        id: pen_delegate
        Rectangle {
            width: 40*dShowRatio_Min
            height: 40*dShowRatio_Min
            border.width: 2*dShowRatio_Min
            border.color: "white"
            color: pen_color[index]
            MouseArea {
                anchors.fill: parent
                hoverEnabled: true
                onEntered: parent.border.color = "#9ac6ff"
                onExited: parent.border.color = "white"
                onClicked: {
                    select_color(index)
                    mindex = index
                }
            }
        }
    }
    //总控件部分
    GridView {
        id: gridView
        anchors.fill: parent
        anchors.margins: 1
        model: pen_color
        delegate: pen_delegate
        cellWidth: 40*dShowRatio_Min
        cellHeight: 40*dShowRatio_Min
        focus: true
    }

    // 功能函数
    function show_pen_page(){
        pen_page.visible = !pen_page.visible
    }

    function select_color(index){
        // 将父类的图标颜色变换一下
        m_para.pen_color = pen_color[index]
        var color = pen_color[index]
        // 通知C++改变颜色
        //pen后面特地增加一个#，与颜色本身的#结合变成分隔符
        cpp_main.send_cmd("ProcessCad2D","Qml##pen#"+pen_color[index]+"##"+index);
        // 关闭选择界面
        pen_page.visible = false
        color_pen.update_btn_color(false)
    }

    Component.onCompleted: {
        m_para.pen_color = pen_color[6]
        cpp_main.send_cmd("ProcessCad2D","Qml##pen#"+pen_color[6]+"##"+6+"##clearSel");
    }
}
