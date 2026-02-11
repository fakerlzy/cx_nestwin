import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Rectangle {
    width: 200*dShowRatio_W
    height: 80*dShowRatio_H
    visible: false
    border.width: 1

    // 数据部分
    ListModel {
        id: m_data

       // ListElement { trans_type: "trans1";mtips:qsTr("图形并集");      icon: "qrc:/Cad2D/FiberLaser/Image/manage_bar/shape1.png";}
       // ListElement { trans_type: "trans2";mtips:qsTr("图形差集");      icon: "qrc:/Cad2D/FiberLaser/Image/manage_bar/shape2.png"; }
       // ListElement { trans_type: "trans3";mtips:qsTr("图形交集");      icon: "qrc:/Cad2D/FiberLaser/Image/manage_bar/shape3.png";}
       // ListElement { trans_type: "trans4";mtips:qsTr("图形补集");      icon: "qrc:/Cad2D/FiberLaser/Image/manage_bar/shape4.png";  }
        //ListElement { trans_type: "samewidth";mtips:qsTr("等宽变换");   icon: "qrc:/Cad2D/FiberLaser/Image/manage_bar/等宽变换.png"; }
        //ListElement { trans_type: "sameheight";mtips:qsTr("等高变换");  icon: "qrc:/Cad2D/FiberLaser/Image/manage_bar/等高变换.png";}
        //ListElement { trans_type: "samesize";mtips:qsTr("相同尺寸");    icon: "qrc:/Cad2D/FiberLaser/Image/manage_bar/相同尺寸变换.png";}
        ListElement { trans_type: "xmirror";mtips:qsTr("水平镜像");     icon: "qrc:/Cad2D/FiberLaser/Image/manage_bar/水平镜像.png"; }
        ListElement { trans_type: "ymirror";mtips:qsTr("垂直镜像");     icon: "qrc:/Cad2D/FiberLaser/Image/manage_bar/垂直镜像.png";}
       // ListElement { trans_type: "transdir";mtips:qsTr("设反方向");    icon: "qrc:/Cad2D/FiberLaser/Image/manage_bar/设反方向.png"; }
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
                cpp_tool.send_cmd("CadMgr2D", trans_type);//
                // 切换主界面的图标
                mtransform.icon_src = icon
                // 关闭这个界面
                mtransform_page.visible = false
                mtransform.tips = mtips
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
        currentIndex:7
    }

    // 功能函数
    function show_mtransform_page(){
        mtransform_page.visible = !mtransform_page.visible
    }

    function triggle_icon(){
        // 获取对象
        var ele =  m_data.get(grid_view.currentIndex)
        // 告诉C++当前绘制的曲线类型
        cpp_tool.send_cmd("CadMgr2D", ele.trans_type);//
        // 关闭这个界面
        mtransform_page.visible = false
    }
}
