import QtQuick 2.8

Item {

    implicitHeight: 28*dShowRatio_H
    implicitWidth: 200*dShowRatio_W

    property string tag: qsTr("参数名称")       //用于界面显示的中文提示
    property string para_name: ""             //用于参数配置的名字
    property string para_table:"General"
    property var text_width: width*0.45*dShowRatio_W  //用于设置左侧文字的宽度
    property var fontheight: 16*dShowRatio_Min
    property alias textInput: textInput
    property var bordercolor: "gray"
    property var tag_color: "black"
    property var value_color: "gray"
    property var radius_value: 4*dShowRatio_W

    property bool isEditing: false

    signal edit_finished

    // 输入框左边文字部分
    Text {
        width: text_width
        height: parent.height
//      wrapMode: Text.WordWrap
        color: tag_color
//        font.pixelSize: fontheight
        font.pointSize: fontheight*0.75
        font.family:localFont.name
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignRight
        text: tag
    }

    // 输入框部分
    Rectangle{
        x: text_width+5*dShowRatio_W
        width: parent.width-text_width-5*dShowRatio_W
        height: parent.height
        color: Qt.rgba(1.0,1.0,1.0,0.1)
        radius: radius_value
        border.color: bordercolor
        border.width: 1

        TextInput{
            id: textInput
            clip: true
            anchors.fill: parent
            selectionColor: "#808000"
            selectByMouse: true
            color: value_color
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
//            font.pixelSize: parent.height-12
//            font.pointSize: parent.height-16
            font.pointSize: fontheight*0.75
            font.family:localFont.name
            onFocusChanged: {
                isEditing = true
                if(focus){
                    textInput.selectAll()
                }
                else{
                    textInput.select(textInput.text.length,textInput.text.length)

                }
                if(focus&&m_para.enableShowMoveKeyBoard){

                    m_para.targetInput = textInput    //设置输入对象
                    m_para.isShowMoveKeyBoard = true  //显示输入键盘
                    m_para.open_keyboard()//显示输入键盘
                    m_para.targetName = tag
                }
                if(focus===false){
                    edit_finished()
                }

//                else {
//                    isEditing = false
//                    if(m_para.targetInput === textInput){
//                        m_para.targetInput = ""       //设置输入对象
//                        m_para.isShowMoveKeyBoard = false //关闭输入键盘
//                    }
//                }
            }

            onEditingFinished: {
                if(para_name != ""){
                    if(text===""){
                        text="0"
                    }
                     cpp_para.set_para(para_name, text) //进行参数永久化存储
                }
                textInput.focus = false
            }

            Component.onCompleted: {
                if(para_name != ""){
                    textInput.text = cpp_para.try_get_para(para_name,"0")
                    if(textInput.text===""){
                        textInput.text="0"
                        cpp_para.set_para(para_name,"0")
                    }

                    console.log("init", para_name, textInput.text)
                }
            }
        }
    }

    // 在需要更新参数时，重新刷新参数
    Connections {
        target: cpp_signal
        onQml_fresh_parameter:{
            if(para_name != ""){
                textInput.text = cpp_para.try_get_para(para_name,"0",para_table)
                if(textInput.text===""){
                    textInput.text="0"
                    cpp_para.set_para(para_name,"0")
                }
                console.log("fresh", para_name, textInput.text)
            }
        }
    }
}
