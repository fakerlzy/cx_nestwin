import QtQuick 2.8
import QtQuick.Controls 2.2
import JHQML 1.0

Item {
    id:root
    implicitWidth:80
    implicitHeight:30

    property var para_name:""

    property var bk_radius: root.height*0.5
    property var bt_radius: 5
    property var nButtonH:root.height-4
    property var nButtonW:root.height-4
    property var select_bt_color:"green"
    property var unselect_bt_color:"gray"

    property var select_bk_color: "orange"
    property var unselect_bk_color: "white"
    property var select_tag_color: "white"
    property var unselect_tag_color: "white"
    property var select_tag: qsTr("开")
    property var unselect_tag: qsTr("关")
    property var tag_size: 20


    property bool selected: false
    property bool selectAuto: true


    signal clicked

    MouseArea{
        id:mainMouse
        anchors.fill: parent
        onClicked: {
            root.clicked()
        }
        onReleased: {
            if(selectAuto){
                selected = !selected
                if(para_name != ""){
                    if(selected){
                        cpp_para.set_para(para_name,1)
                    }
                    else{
                        cpp_para.set_para(para_name,0)
                    }
                }
            }
        }
    }


    Rectangle{
        id:bk_rect
        anchors.fill: parent
        radius: bk_radius
        color: selected? select_bk_color:unselect_bk_color
        Rectangle{
            id:bt_rect
            x:selected ? bk_rect.width - bt_rect.width -2 :2
            y:2
            height: nButtonH
            width: nButtonW
            radius: (parent.height-4)/2
            color: selected? select_bt_color:unselect_bt_color

        }
    }
    Text {
        id: t_tag
        height: parent.height
        anchors.top: bk_rect.top
        anchors.bottom: bk_rect.bottom
        anchors.left: bk_rect.right
        width: 50
        font.pixelSize: tag_size
        text: selected? select_tag:unselect_tag
        color: selected?select_tag_color:unselect_tag_color
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignHCenter
    }

    Component.onCompleted: {
        if(para_name != "" && selectAuto===true){
            var curstd = cpp_para.try_get_para(para_name,"0")
            if(curstd===1 ||curstd==="1"){
                selected = true
            }else
            {
                selected = false
            }
        }

        if(para_name != "" && selectAuto===false){
            if(selected){
                cpp_para.set_para(para_name,1)
            }
            else{
                cpp_para.set_para(para_name,0)
            }
        }

    }
    Connections {
        target: cpp_signal
        onQml_fresh_parameter:{
            if(para_name != "" && selectAuto===true){
                var curstd = cpp_para.try_get_para(para_name,"0")
                if(curstd===1 ||curstd==="1"){
                    selected = true
                }else
                {
                    selected = false
                }
            }
            if(para_name != "" && selectAuto===false){
                if(selected){
                    cpp_para.set_para(para_name,1)
                }
                else{
                    cpp_para.set_para(para_name,0)
                }
            }

        }
    }
}
