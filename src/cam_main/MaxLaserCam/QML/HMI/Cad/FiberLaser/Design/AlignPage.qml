import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Rectangle {
    width: 160*dShowRatio_W
    height: 160*dShowRatio_H
    visible: false
    border.width: 1

    // 数据部分
    ListModel {
        id: m_data
        ListElement { align_type: "alignLeft";mtips:qsTr("左对齐");   icon: "qrc:/Cad2D/FiberLaser/Image/manage_bar/align1.png";}//左对齐
        ListElement { align_type: "alignVer";mtips:qsTr("垂直对齐");    icon: "qrc:/Cad2D/FiberLaser/Image/manage_bar/align2.png"; }//垂直对齐
        ListElement { align_type: "alignRight";mtips:qsTr("右对齐");  icon: "qrc:/Cad2D/FiberLaser/Image/manage_bar/align3.png";}//右对齐
        ListElement { align_type: "alignBottom";mtips:qsTr("底部对齐"); icon: "qrc:/Cad2D/FiberLaser/Image/manage_bar/align4.png";  }//底部对齐
        ListElement { align_type: "alignHor";mtips:qsTr("水平对齐");    icon: "qrc:/Cad2D/FiberLaser/Image/manage_bar/align5.png"; }//水平对齐
        ListElement { align_type: "alignTop";mtips:qsTr("顶部对齐");    icon: "qrc:/Cad2D/FiberLaser/Image/manage_bar/align6.png";}//顶部对齐
        ListElement { align_type: "alignColun";mtips:qsTr("纵等间距");  icon: "qrc:/Cad2D/FiberLaser/Image/manage_bar/align7.png";}//纵向等间距
        ListElement { align_type: "alignRow";mtips:qsTr("纵等间距");    icon: "qrc:/Cad2D/FiberLaser/Image/manage_bar/align8.png"; }//横向等间距
        //ListElement { align_type: "alignMoveLT";mtips:qsTr("到左上角"); icon: "qrc:/Image/manage_bar/左上角.png";  }
        //ListElement { align_type: "alignMoveRT";mtips:qsTr("到右上角"); icon: "qrc:/Image/manage_bar/右上角.png"; }
        //ListElement { align_type: "alignMoveLB";mtips:qsTr("到左下角"); icon: "qrc:/Image/manage_bar/左下角.png";}
        //ListElement { align_type: "alignMoveRB";mtips:qsTr("到右下角"); icon: "qrc:/Image/manage_bar/右下角.png";}
        ListElement { align_type: "alignMoveCen";mtips:qsTr("移到中心");icon: "qrc:/Cad2D/FiberLaser/Image/manage_bar/移动到中心.png"; }
       // ListElement { align_type: "alignCen";mtips:qsTr("中心对齐");icon: "qrc:/Cad2D/FiberLaser/Image/manage_bar/align_center.png"; }
       // ListElement { align_type: "alignMoveCen";mtips:qsTr("");icon: ""; }
        //ListElement { align_type: "alignMoveCen";mtips:qsTr("");icon: ""; }
    }

    // 代理界面部分
    Component {
        id: m_delegate
        JColor_Icon {
            icon_src: icon
            tips: mtips
            onClick:{
                // 设置GridView的当前索引
                if(index<9){
                    grid_view.currentIndex = index
                    // 告诉C++当前绘制的曲线类型
                    cpp_tool.send_cmd("CadMgr2D", align_type);//
                    // 切换主界面的图标
                    align.icon_src = icon
                    // 关闭这个界面
                    align_page.visible = false
                    align.tips = mtips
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
        currentIndex:12
    }

    // 功能函数
    function show_align_page(){
        align_page.visible = !align_page.visible
    }

    function triggle_icon(){
        // 获取对象
        var ele = m_data.get(grid_view.currentIndex)
        // 告诉C++当前绘制的曲线类型
        cpp_tool.send_cmd("CadMgr2D", ele.align_type);//
        // 关闭这个界面
        align_page.visible = false
    }
}
