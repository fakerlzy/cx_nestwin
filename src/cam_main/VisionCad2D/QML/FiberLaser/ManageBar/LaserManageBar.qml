import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Rectangle {
    id: manger
    width: 230*dShowRatio_W
    anchors.top: parent.top
    anchors.bottom: parent.bottom

    property var colorR: 75
    property var colorG: 75
    property var colorB: 75
    property var bkColor: Qt.rgba(colorR/255, colorG/255, colorB/255, 1)

    property var propertyvisiable: true //是否显示属性界面
    property var layerMsgvisiable: true //是否显示层管理器

    property var toffset:30*dShowRatio_H //属性和管理界面的内容Y轴起点位置
    property var commType:0 //联网模式，由comType控件赋值
    property var iconSrc:["qrc:/Image/machine/unwifi.png","qrc:/Image/machine/unusb.png"]
    property var isCamopen: false
    property var isCardconnect: false
    property var waittype: 0 //0-连接中  1-拍照中
    clip: true
    color:bkColor


    Item {
        width: parent.width
        height: parent.height
        anchors.top:  parent.top
//        anchors.topMargin: 30*dShowRatio_H
        JTitleLine {
            id:tManageLayer
            x:5*dShowRatio_Min
            y:0
            tfontsize: 12*dShowRatio_Min
            title: qsTr("层管理器")
            title_color: "white"
            width: parent.width
            visible: false
            //anchors.top: tbottombar.bottom
            //anchors.topMargin: 30
        }

        LayerManage {
            id: layer_manage
            width: parent.width
            height: m_para.m_CadPageType==="设计"? parent.height*0.3-38*dShowRatio_H :parent.height*1.0-38*dShowRatio_H
            anchors.top: parent.top
            anchors.topMargin: 40*dShowRatio_H
            visible: layerMsgvisiable
        }
        JColor_Icon {
            x:0
            y:10*dShowRatio_H
            width: 90*dShowRatio_W
            height: 24*dShowRatio_H
            icon_src: "qrc:/VisionCad2D/FiberLaser/Image/manage_bar/LayerUp.png"
            icon_normal_color: "white"
            icon_checked_color: "lightgray"
            tips: qsTr("上移图层")
            offset: 0
            visible: layerMsgvisiable
            onClick: {
                var arr
                for(var i=0; i<m_para.layer_items.count; i++) {
                    if(m_para.layer_items.get(i)["isSelect"]){
                        arr=i
                        break
                    }
                }
                //cad_tool.moveLayerPosition(0,arr)
                cpp_tool.send_cmd("VisionCad2D","Qml##move_layer_position##0##"+arr)

            }
        }
        JColor_Icon {
            id:btDown
            x:100*dShowRatio_W
            y:10*dShowRatio_H
            width: 90*dShowRatio_W
            height: 24*dShowRatio_H
            icon_src: "qrc:/VisionCad2D/FiberLaser/Image/manage_bar/LayerDown.png"
            icon_normal_color: "white"
            icon_checked_color: "lightgray"
            tips: qsTr("下移图层")
            visible: layerMsgvisiable
            offset: 0
            onClick: {
                var arr=0
                var bSel = false

                for(var i=0; i<m_para.layer_items.count; i++) {
                    if(m_para.layer_items.get(i)["isSelect"]){
                        arr=i
                        bSel = true
                        break
                    }
                }
                //cad_tool.moveLayerPosition(1,arr)
                if(bSel){
                    cpp_tool.send_cmd("VisionCad2D","Qml##move_layer_position##1##"+arr)
                }
            }
        }


    }
    Connections {
        target: cpp_signal


    }

}
