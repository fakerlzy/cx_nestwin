import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Item {
    id: manger
    width: 230*dShowRatio_W
    property var propertyvisiable: true //是否显示属性界面
    property var layerMsgvisiable: true //是否显示层管理器

    property var toffset:30*dShowRatio_H //属性和管理界面的内容Y轴起点位置
    property var commType:0 //联网模式，由comType控件赋值
    property var iconSrc:""
    property var isCamopen: false
    property var isCardconnect: false
    property var waittype: 0 //0-连接中  1-拍照中
    property var tabItemWidth: 100


    clip: true
//    Component.onCompleted: {
//        var nEnableLayerMge = parseInt(cpp_para.try_get_para("m_nEnableLayerMge","0"))
//        if(nEnableLayerMge===0){
//            layer_btn.visible = false
//            tabItemWidth = (parent.width -3)/2
//        }
//        else{
//            tabItemWidth = (parent.width -4)/3
//        }
//    }


    JTabBar {
        id: tabbar
        anchors.top:  parent.top
        anchors.topMargin: 36
        height: 26
        width: tabItemWidth
        JTabButton{
            id:parts_btn
            anchors.left: parent.left
            anchors.leftMargin: 1
            width: tabItemWidth
            text_size: 10
            btn_text: qsTr("模板库")
        }

        Component.onCompleted: {
            tabbar.check(0)
        }

    }

    SwipeView {
        id: swipeView
        anchors.top: tabbar.bottom
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.right: parent.right

        currentIndex: tabbar.currentIndex
        onCurrentIndexChanged: tabbar.check(currentIndex)
        Page {

            TemplateManageBox {
                id: template_lib
                anchors.fill: parent

            }
        }

    }
    Connections {
        target: cpp_signal


    }

}
