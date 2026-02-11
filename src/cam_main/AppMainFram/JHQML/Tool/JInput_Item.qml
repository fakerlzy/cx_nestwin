import QtQuick 2.8

Item {

    implicitHeight: 28
    implicitWidth: 200

    property string tag:  qsTr("参数名称")
    property string text: textInput.text
    property int    x_dis: 85 //调整文字显示长度
    property alias  textInput: textInput
    property string valueText: ""
    property var boardcolor:"gray"
    signal edit_finished

    // 输入框左边文字部分
    Text {
        width: x_dis-5
        height: parent.height
        wrapMode: Text.WordWrap
        color: "black"
//        font.pixelSize: height-14
        font.pointSize: 10.5
        font.family:localFont.name
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignRight
        text: tag
    }

    // 输入框部分
    Rectangle{
        x: x_dis
        width: parent.width-x_dis
        height: parent.height
        color: Qt.rgba(1.0,1.0,1.0,0.1)
        radius: 4
        border.color: boardcolor
        border.width: 1

        TextInput{
            id: textInput
            clip: true
            text: valueText
            anchors.fill: parent
            selectionColor: "#808000"
            selectByMouse: true
            color: "black"
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
//            font.pixelSize: parent.height-12
            font.pointSize: 12
            font.family:localFont.name
            onEditingFinished: {
                textInput.focus = false
                edit_finished()
            }

        }
    }
}
