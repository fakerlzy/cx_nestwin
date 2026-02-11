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
    property var nEnableLayerMge : parseInt(cpp_para.try_get_para("m_nEnableLayerMge","0"))
    property var nEnableVisionTemplate : parseInt(cpp_para.try_get_para("m_nEnableVisionTemplate","0"))
    property var nEnableNest : parseInt(cpp_para.try_get_para("m_nEnableNest","0"))
//    property var tabItemWidth: parseInt(cpp_para.try_get_para("m_nEnableLayerMge","0"))===0?
//                                  (width -3)/2: (width -4)/3
    property var tabItemWidth: (width-nEnableLayerMge-nEnableVisionTemplate-nEnableNest*2)
                               /(/*nEnableLayerMge+nEnableVisionTemplate+*/nEnableNest*2)

    Component.onCompleted: {
//        var nSum = nEnableLayerMge+nEnableNest+nEnableVisionTemplate
//        if(nEnableNest===1){
//            nSum+=1
//        }
//        tabItemWidth = (width-(nSum+1))/nSum
    }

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
        JTabButton{
            id:parts_btn
            anchors.left: parent.left
            anchors.leftMargin: nEnableNest===1?1:0
            width: nEnableNest===1?tabItemWidth:0
            visible: nEnableNest===1
            text_size: 10
            btn_text: qsTr("零件库")
        }
        JTabButton{
            id:board_btn
            anchors.left: parts_btn.right
            anchors.leftMargin: nEnableNest===1?1:0
            width: nEnableNest===1?tabItemWidth:0
            visible: nEnableNest===1
            text_size: 10
            btn_text: qsTr("板材库")
            //visible: propertyvisiable
        }
//        JTabButton{
//            id:layer_btn
//            anchors.left: board_btn.right
//            anchors.leftMargin: nEnableLayerMge===1?1:0
//            width: nEnableLayerMge===1?tabItemWidth:0
//            visible: nEnableLayerMge===1
//            text_size: 10
//            btn_text: qsTr("图层管理")
//        }
//        JTabButton{
//            id:vision_btn
//            anchors.left: layer_btn.right
//            anchors.leftMargin: nEnableVisionTemplate===1?1:0
//            width: nEnableVisionTemplate===1?tabItemWidth:0
//            visible: nEnableVisionTemplate===1
//            text_size: 10
//            btn_text: qsTr("模板管理")
//        }

        Component.onCompleted: {
            if(nEnableNest===1){
                tabbar.check(0)
            }
            else{
                if(nEnableLayerMge===1){
                    tabbar.check(2)
                }
                else{
                    if(nEnableVisionTemplate===1){
                        tabbar.check(3)
                    }
                }
            }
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

            PartManageBox {
                id: parts_lib
                anchors.fill: parent

            }
        }
        Page {
            BoardManageBox {
                id: board_lib
                anchors.fill: parent
            }
        }
//        Page {

//            LaserManageBar {
//                id: layer_manage
//                anchors.fill: parent

//            }

//        }
//        Page{
//            TemplateManageBox {
//                id: vision_manage
//                anchors.fill: parent

//            }
//        }
    }
    Connections {
        target: cpp_signal
        onTemplate_show_scale:{

            clear_childs(m_front)
            add_qml("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/ManageBar/TemplateShowScale.qml",m_front,
                     {
                         "picture_size": nPix
                     })

        }

    }

}
