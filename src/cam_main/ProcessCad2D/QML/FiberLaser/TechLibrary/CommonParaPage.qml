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
            x: 5
            focus: true
            width: 443 //parent.width=456
            spacing: 10

            // 在这里面添加参数控件
            TInput {
                tag: qsTr("激光功率")
                para_name: "power"
            }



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
