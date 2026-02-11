import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0
import "../TechLibrary/Tool"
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
    property var nType: 1 //
    property var material_sel_height: 60 //
    clip: true
    color:bkColor

    Item {
        id: material_sel
        height: nType===1?material_sel_height:0
        visible: nType===1
        JColor_Icon { //新增材质
            id:taddtex
            anchors.left: texturesel.right
            anchors.top: texturesel.top
            anchors.leftMargin: 0
            //x:826
            height: 34
            anchors.topMargin: 0
            width: 30
            icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/design/addmaterial.png"
            icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/design/addmaterial_check.png"
            icon_normal_color: "#9ac6ff"
            tips: qsTr("新增材质")
            //visible: !tuseAxisW.check_box.checked
            visible: true
            onClick: {
                var textureName =""
                add_qml("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/TechLibrary/AddNewTexture.qml",m_front,{"textureName":textureName})

            }
        }

        TComboBox {
            id:texturesel
            //anchors.right: taddtex.left
            //anchors.rightMargin: 10
            anchors.left: parent.left
            anchors.leftMargin: 0
            width: 196
            height: 33
            anchors.verticalCenter: parent.verticalCenter
            text_width: 35
            tag: qsTr("材质")
            para_name: "m_strMaterialName"
    //        visible: !tuseAxisW.check_box.checked
            onActivate:{
                //发送材质信息给下位机
                if(!tuseAxisW.check_box.checked){
                    cpp_tool.send_cmd("param_mge","Qml##material_change##"+texturesel.cbox.displayText)
                }
                param_mge.refresh_para()

            }
            Component.onCompleted: {
                //界面生成的时候，把材质厚度发给halconDKJ，用于打开软件后直接生成Map文件
                cpp_tool.send_cmd("HalconDKJ","current_material#"+texturesel.cbox.displayText)
                cpp_tool.send_cmd("param_mge","Qml##current_material##"+texturesel.cbox.displayText)

            }

        }
    }
    Item {
        id:layer_item
        width: parent.width
        anchors.top:  parent.top
        anchors.topMargin: nType===1?material_sel_height:0
        anchors.bottom: parent.bottom

        LayerManage {
            id: layer_manage
            width: parent.width
            height:  parent.height-40
            x: 0
            y: 30
        }
        JColor_Icon {
            x:0
            y:5
            width: 90
            height: 24
            icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/manage_bar/LayerUp.png"
            icon_normal_color: "white"
            icon_checked_color: "lightgray"
            tips: qsTr("上移图层")
            offset: 0
            onClick: {
                var arr
                for(var i=0; i<m_para.layer_items.count; i++) {
                    if(m_para.layer_items.get(i)["isSelect"]){
                        arr=i
                        break
                    }
                }
                //cad_tool.moveLayerPosition(0,arr)
                cpp_tool.send_cmd("ProcessCad2D","Qml##move_layer_position##0##"+arr)

            }
        }
        JColor_Icon {
            id:btDown
            x:100
            y:5
            width: 90
            height: 24
            icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/manage_bar/LayerDown.png"
            icon_normal_color: "white"
            icon_checked_color: "lightgray"
            tips: qsTr("下移图层")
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
                    cpp_tool.send_cmd("ProcessCad2D","Qml##move_layer_position##1##"+arr)
                }
            }
        }


    }
    Connections {
        target: cpp_signal


    }

}
