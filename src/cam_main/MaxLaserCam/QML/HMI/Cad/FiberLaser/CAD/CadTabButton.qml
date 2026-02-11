import QtQuick 2.8
import QtQuick.Controls 2.2
import JHQML 1.0

TabButton {
    id: tab_btn
    height: 25

    property var colorR: 55
    property var colorG: 55
    property var colorB: 55
    property var bkColor: Qt.rgba(colorR/255, colorG/255, colorB/255, 1)
    property var tag: "item"
    property var tag_normal_color: "lightgray"
    property var tag_checked_color: "white"
    property var bg_normal_color: bkColor//"#f0f0f0"
    property var bg_checked_color: "black"//"#e4e5e7"
    property var cad_name_text: ""

    JColor_Icon { //
        id:closecad
        anchors.right: parent.right
        y:0
        icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/design/close.png"
        icon_checked_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/design/close.png"
        tips: qsTr("关闭")
        checkable: false
        icon_checked_color: "#80BAFF"//"#0ac6ff"
        icon_normal_color: "gray"
        offset: 0
        tips_pos: 1
        width: 20//42*dShowRatio_W
        height:20// 42*dShowRatio_W
        onClick: {
            m_para.cur_name_text = cad_name_text
            cadContainer.get_cad_index()
            cadContainer.remove_cad(cad_name_text)
        }

    }
    background: Rectangle{
        id: bg
        anchors.fill: parent
        color: tab_btn.checked ? bg_checked_color : bg_normal_color
    }
    Text{
        id: tag_item
        text: tag
        anchors.fill: parent
        horizontalAlignment: Text.AlignHCenter

        verticalAlignment: Text.AlignVCenter
        color: tab_btn.checked ? tag_checked_color : tag_normal_color
        font.family:localFont.name
        font.pointSize: 11
    }

    onHoveredChanged: {
        if(!checked){
            bg.color = hovered ? bg_checked_color : bg_normal_color
        }
    }
    onCheckedChanged: {
        if(!checked){
            bg.color = bg_normal_color
        }
    }
    onClicked: {
        m_para.cur_name_text = cad_name_text
        cpp_main.send_cmd("ProcessCad2D","Qml##set_current_sel_cad_name##"+cad_name_text+"##"+tag )
    }

//    onClicked: {
//        repeater.itemAt(bar.lastIndex).imageSource = myModel.get(bar.lastIndex).modelSrc;
//        repeater.itemAt(bar.lastIndex).textColor = modelColor;

//        image.source = modelSrcG;
//        text.color = modelColorG;
//        bar.lastIndex = model.index;
//    }
}
