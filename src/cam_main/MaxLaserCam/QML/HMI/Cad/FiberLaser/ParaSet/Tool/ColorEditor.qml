import QtQuick 2.12
import QtQuick.Controls 2.2
import QtQuick.Layouts 1.12
import QtGraphicalEffects 1.0

Item {
    id: __layout
    implicitHeight: 28*dShowRatio_H
    implicitWidth: 90*dShowRatio_W


    property alias label: label.text
    property alias text: input.text
    property alias input_edit: input
    property alias validator: input.validator

    signal textEdited();
    signal accepted();
    signal editFinish()
    Text {
        id: label
        x:0
        y:0
        width: 30
        height: __layout.height
        font.family: "微软雅黑"
        color: "#222255"
        verticalAlignment: Text.AlignVCenter
        Layout.fillWidth: true
    }

    Rectangle {
        anchors.left: label.right
        y:0
        width: __layout.width-label.width
        height: __layout.height
        clip: true
        color: "#00000000"
        border.color: "#e6e6e6"
        border.width: 2
        Layout.fillHeight: true
        Layout.fillWidth: true

        TextInput {
            id: input
            leftPadding: 10
            rightPadding: 10
            selectionColor: "#398ed4"
            selectByMouse: true
            anchors.fill: parent
            color: "black"
            horizontalAlignment: TextInput.AlignRight
            verticalAlignment: TextInput.AlignVCenter
            onTextEdited: __layout.textEdited();
            onAccepted: __layout.accepted();
            onEditingFinished: {
                editFinish()
            }
        }
    }
}



