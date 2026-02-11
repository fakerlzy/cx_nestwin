import QtQuick 2.8

Rectangle{
    implicitWidth: 100
    implicitHeight: 28
    color: Qt.rgba(1.0,1.0,1.0,0.1)
    radius: 4
    border.color: "gray"
    border.width: 1

    property string text: textInput.text

    signal edit_finished

    TextInput{
        id: textInput
        clip: true
        anchors.fill: parent
        selectionColor: "#808000"
        selectByMouse: true
        color: "black"
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
//        font.pixelSize: parent.height-10
        font.pointSize: 13.5
        font.family:localFont.name
        onEditingFinished: {
            textInput.focus = false
            edit_finished()
        }
    }
}
