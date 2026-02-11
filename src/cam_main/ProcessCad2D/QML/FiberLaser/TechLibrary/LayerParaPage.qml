import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0
import "./Tool"

Page {

    ScrollView {
        id: scroll
        anchors.fill: parent
        contentHeight: height
        clip: true

//        Flow {
//            id: flow
//            x: 5
//            focus: true
//            width: 443 //parent.width=456
//            spacing: 10
//        }
        Item {
            id: para_container
            anchors.fill: parent
            anchors.margins: 5
        }
    }

    // 用于吸收焦点
    MouseArea {
        anchors.fill: parent
        propagateComposedEvents: true
        onPressed: {
            para_container.forceActiveFocus()
            mouse.accepted = false
        }
    }


}
