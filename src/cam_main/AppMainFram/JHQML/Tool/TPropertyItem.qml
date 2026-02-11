import QtQuick 2.8

Item {

    implicitHeight: 28
    implicitWidth: 240

    // 对外参数
    property string tag: qsTr("参数名称")       //用于界面显示的中文提示
    property string para_name: "null"          //用于参数配置的名字
    property string init_text: ""              //用于设置初始化显示的参数
    signal edit_finished(var key, var value)   //用于界面控制修改控件参数

    // 自己参数
    property var text_width: width*0.4

    // 输入框左边文字部分
    Text {
        width: text_width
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
        x: text_width+5
        width: parent.width-text_width-5
        height: parent.height
        color: Qt.rgba(1.0,1.0,1.0,0.1)
        radius: 4
        border.color: "gray"
        border.width: 1

        TextInput{
            id: textInput
            clip: true
            anchors.fill: parent
            selectionColor: "#808000"
            selectByMouse: true
            color: "black"
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: parent.height-12
            font.family:localFont.name
            text: init_text
            onEditingFinished: {
                textInput.focus = false
                edit_finished(para_name, textInput.text)
            }
        }
    }
}
