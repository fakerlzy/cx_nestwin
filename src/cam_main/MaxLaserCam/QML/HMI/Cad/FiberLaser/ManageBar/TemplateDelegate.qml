import QtQuick 2.8
import QtGraphicalEffects 1.0
import QtQuick.Controls 2.2
import JHQML 1.0

Component {
    id: layerDelegate

    Rectangle {
        property var colorR: 55
        property var colorG: 55
        property var colorB: 55
        property var bkColor: Qt.rgba(colorR/255, colorG/255, colorB/255, 1)
        width: parent.width
        height: 150
        color: bSelect ? "lightsteelblue" : bkColor
        property var techIndex:0
        property var delegateIndex:0
        property var drawIndex:nTemplateIndex

        Component.onCompleted: {
            delegateIndex = index
        }

        MouseArea {
            anchors.fill: parent
            onPressed: {


            }

            onDoubleClicked: {

            }
        }


//        // 图片
//        Image {
//            id:color_pic
//            x:0
//            y:6
//            width: 10
//            height: 80
//            source: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/manage_bar/layer_icon.png"
//            visible: false
//        }
//        ColorOverlay {
//            anchors.fill: color_pic
//            source:       color_pic
//            color:        "white"
//            anchors.bottomMargin: 0
//        }

        Rectangle{
            id:tTempIndex
            anchors.left: l_pic.left
            y: 5
            width: 70
            height: 20
            color: parent.color
            radius: 2
            border.color: parent.color
            border.width: 1
            Text {

                id: title_temp
                text: qsTr("模板号:")
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.rightMargin: 4
                anchors.bottomMargin: 0
                anchors.leftMargin: 4
                anchors.topMargin: 0
                width: 40
                height: parent.height
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                color: "white"
                font.pointSize: 10
                font.family: localFont.name
                enabled: false
            }
            Text {
                id:index_temp
                anchors.left: title_temp.right
                anchors.top: title_temp.top
                anchors.bottom: title_temp.bottom
                width: parent.width-title_temp.width
                text: nTemplateIndex
                anchors.rightMargin: 0
                anchors.bottomMargin: 0
                anchors.leftMargin: 0
                anchors.topMargin: 0
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                color: "white"
                font.pointSize: 13.5
                font.family: localFont.name
                enabled: false
            }
        }

        CamButton_Check {
            id: tneedwork
            anchors.left: tTempIndex.right
            anchors.top: tTempIndex.top
            width: 60
            height: 24
            strText: qsTr("选择")
            bChecked: bSelect?1:0
            colorNormal: bSelect ? "lightsteelblue" : bkColor
            nContainsMouse: 0
            enabled: true
            onBtnClicked: {
                var obj = m_para.template_items.get(index)

                if(obj["bSelect"]){
                    obj["bSelect"] = false
                }
                else{
                    obj["bSelect"] = true
                }
                var nValue = obj["bSelect"]?1:0
                cpp_tool.send_cmd("ProcessCad2D","Qml##template##set_template_select_std##"+nTemplateIndex+"##"+nValue)

            }
        }

        Image {
            id: l_pic
            x: 8
//            anchors.top: tTempIndex.bottom
//            anchors.topMargin: 5
//            anchors.left: parent.left
//            anchors.leftMargin: 1
            //            y: 5
            anchors.verticalCenter: parent.verticalCenter
            width: 130
            height: 100
            anchors.verticalCenterOffset: 14
            fillMode: Image.PreserveAspectFit
            Component.onCompleted: {
                var obj = m_para.part_items.get(index)
                source = "image://process_template_img/template_lib##"+index +"##"+ Math.random()
                //source = "image://cppimg/none"
            }
            MouseArea {
                anchors.fill: parent
                onPressed: {
                    cpp_tool.send_cmd("ProcessCad2D","Qml##template##show_scale_picture##"+nTemplateIndex)
                }

                onDoubleClicked: {

                }
            }
        }

        // 裁片属性编辑
         Flow {
             id: tproperty
             anchors.left: l_pic.right
             anchors.leftMargin: 1
             anchors.top: parent.top
             anchors.topMargin: parent.height*0.04
             anchors.right: parent.right
             height: parent.height//35*dShowRatio_H
             spacing: parent.height*0.04
             //anchors.verticalCenter: parent.verticalCenter
             flow: Flow.TopToBottom


             CamButton_Check {
                 id: tprocess
                 width: parent.width// 30*dShowRatio_W
                 height: parent.height*0.15//24*dShowRatio_H
                 strText: qsTr("是否加工")
                 bChecked: nEnableProcess
                 colorNormal: bSelect ? "lightsteelblue" : bkColor
                 nContainsMouse: 0
                 enabled: true
                 onBtnClicked: {

                    var obj = m_para.template_items.get(index)

                    if(obj["nEnableProcess"]===1){
                        obj["nEnableProcess"] = 0
                    }
                    else{
                        obj["nEnableProcess"] = 1
                    }
                    var nValue = obj["nEnableProcess"]
                    cpp_tool.send_cmd("ProcessCad2D","Qml##template##set_template_process##"+nTemplateIndex+"##"+nValue)

                 }

             }
             CamButton_Check {
                 id: tmirror
                 width: parent.width// 30*dShowRatio_W
                 height: parent.height*0.15//24*dShowRatio_H
                 strText: qsTr("左右镜像")
                 bChecked: nEnableAllMirror
                 colorNormal: bSelect ? "lightsteelblue" : bkColor
                 nContainsMouse: 0
                 enabled: true
                 onBtnClicked: {
                     var obj = m_para.template_items.get(index)

                     if(obj["nEnableAllMirror"]===1){
                         obj["nEnableAllMirror"] = 0
                     }
                     else{
                         obj["nEnableAllMirror"] = 1
                     }
                     var nValue = obj["nEnableProcess"]
                     cpp_tool.send_cmd("ProcessCad2D","Qml##template##set_template_all_mirror##"+nTemplateIndex+"##"+nValue)
                 }
             }
             CamButton_Check {
                 id: tchangeshape
                 width: parent.width// 30*dShowRatio_W
                 height: parent.height*0.15//24*dShowRatio_H
                 strText: qsTr("微变形")
                 bChecked: nChangeShape
                 colorNormal: bSelect ? "lightsteelblue" : bkColor
                 nContainsMouse: 0
                 enabled: true
                 onBtnClicked: {
                     var obj = m_para.template_items.get(index)

                     if(obj["nChangeShape"]===1){
                         obj["nChangeShape"] = 0
                     }
                     else{
                         obj["nChangeShape"] = 1
                     }
                     var nValue = obj["nChangeShape"]
                     cpp_tool.send_cmd("ProcessCad2D","Qml##template##set_template_shape##"+nTemplateIndex+"##"+nValue)
                 }

             }
             CamButton_Check {
                 id: tlimitangle
                 width: parent.width// 30*dShowRatio_W
                 height: parent.height*0.15//24*dShowRatio_H
                 strText: qsTr("限制匹配角度")
                 bChecked: nLimitAngle
                 colorNormal: bSelect ? "lightsteelblue" : bkColor
                 nContainsMouse: 0
                 enabled: true
                 onBtnClicked: {

                     var obj = m_para.template_items.get(index)

                     if(obj["nLimitAngle"]===1){
                         obj["nLimitAngle"] = 0
                     }
                     else{
                         obj["nLimitAngle"] = 1
                     }
                     var nValue = obj["nLimitAngle"]
                     cpp_tool.send_cmd("ProcessCad2D","Qml##template##set_template_lmt_angle##"+nTemplateIndex+"##"+nValue)
                 }
             }
             CamButton_Check {
                 id: tforcemirror
                 width: parent.width// 30*dShowRatio_W
                 height: parent.height*0.15//24*dShowRatio_H
                 strText: qsTr("强制镜像")
                 bChecked: nMustMirror
                 colorNormal: bSelect ? "lightsteelblue" : bkColor
                 nContainsMouse: 0
                 enabled: true
                 onBtnClicked: {
                     var obj = m_para.template_items.get(index)

                     if(obj["nMustMirror"]===1){
                         obj["nMustMirror"] = 0
                     }
                     else{
                         obj["nMustMirror"] = 1
                     }
                     var nValue = obj["nMustMirror"]
                     cpp_tool.send_cmd("ProcessCad2D","Qml##template##set_template_mirror##"+nTemplateIndex+"##"+nValue)

                 }
             }


         }




        // 底部分割线
        Rectangle {
            x: 5*dShowRatio_W
            width: parent.width-10*dShowRatio_W
            height: 1
            anchors.bottom: parent.bottom
            color: "gray"
        }
    }

}

