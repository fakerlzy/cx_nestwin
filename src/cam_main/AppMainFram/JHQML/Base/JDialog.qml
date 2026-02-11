import QtQuick 2.8
import QtQuick.Controls 2.2

Rectangle {
    id: frame_root
    property string component_src: "" //记录控件路径，同时用于防止控件多次弹出
    property var    input_para        //传入的参数
    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        onClicked: frame_root.forceActiveFocus()
        onWheel: {}
    }
}
