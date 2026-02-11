import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0
import "./Tool"

Page {

    ScrollView {
        anchors.fill: parent
        clip: true

        Flow {
            id: tflow
            x: 5*dShowRatio_W
            focus: true
            width: 443*dShowRatio_W //parent.width=456
            spacing: 10*dShowRatio_H

            // 在这里面添加参数控件




        }
    }

    // 用于吸收焦点
    MouseArea {
        anchors.fill: parent
        propagateComposedEvents: true
        onPressed: {
            tflow.forceActiveFocus()
            mouse.accepted = false
        }
    }
}
