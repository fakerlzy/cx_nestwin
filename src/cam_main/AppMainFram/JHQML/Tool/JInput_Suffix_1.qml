import QtQuick 2.8

Item {

    implicitHeight: 28*dShowRatio_H
    implicitWidth: 200*dShowRatio_W

    property string tag: qsTr("参数名称")       //用于界面显示的中文提示
    property var suffix: qsTr("后缀")       //用于显示输入框的后缀，一般为数据的单位
    property string para_name: ""             //用于参数配置的名字
    property string para_table:"General"
    property var tag_width: width*0.35        //左边文字的宽度
    property var suffix_width: width*0.2
    property var tfontsize: 16*dShowRatio_W
    property var bk_color:"#00000000"
    property var value_color:"black"
    property var bordercolor: "gray"
    property var borderwidth: 1*dShowRatio_W

    property alias textInput: textInput

    property bool isEditing: false

    signal edit_finished

    // 输入框左边文字部分
    Text {
        id: i_tag
        width: tag_width
        height: parent.height
        wrapMode: Text.WordWrap
        color: "black"
        font.pixelSize: tfontsize//height-14
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignRight
        text: tag
        visible: tag_width===0?false:true
    }

    Text {
        id: i_suffix
        x: i_input.x+i_input.width+5*dShowRatio_W
        width: suffix_width
        height: parent.height
        wrapMode: Text.WordWrap
        color: "black"
        font.pixelSize: tfontsize//height-14
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignLeft
        text: suffix
    }

    // 输入框部分
    Rectangle{
        id: i_input
        x: i_tag.width+5*dShowRatio_W
        width: parent.width-i_tag.width-i_suffix.width-10
        height: parent.height
        color: bk_color//Qt.rgba(1.0,1.0,1.0,0.1)
        radius: 0
        border.color: bordercolor
        border.width: borderwidth

        TextInput{
            id: textInput
            clip: true
            anchors.fill: parent
            selectionColor: "#808000"
            selectByMouse: true
            color: value_color

            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.pixelSize:tfontsize
//            onFocusChanged: {
//                if(focus){
//                    isEditing = true
//                    m_para.targetInput = textInput    //设置输入对象
//                    m_para.isShowKeyBoard = true  //显示输入键盘
//                }
//                else {
//                    isEditing = false
//                    if(m_para.targetInput === textInput){
//                        m_para.targetInput = ""       //设置输入对象
//                        m_para.isShowKeyBoard = false //关闭输入键盘
//                    }
//                }
//            }

            onFocusChanged: {
                isEditing = true
                if(focus&&m_para.enableShowMoveKeyBoard){
                    m_para.targetInput = textInput    //设置输入对象
                    m_para.isShowMoveKeyBoard = true  //显示输入键盘
                    m_para.open_keyboard()//显示输入键盘
                    m_para.targetName = tag
                    focus = false
                }
//                else {
//                    isEditing = false
//                    if(m_para.targetInput === textInput){
//                        m_para.targetInput = ""       //设置输入对象
//                        m_para.isShowMoveKeyBoard = false //关闭输入键盘
//                        m_para.close_keyboard()//关闭输入键盘
//                    }

//                }
            }


            onEditingFinished: {
                textInput.focus = false
                edit_finished()
            }

            onTextChanged: {//实现鼠标焦点不需要消失，直接能保存修改的参数，
                if(para_name!="" && isEditing){
                     cpp_para.set_para(para_name, text, para_table) //进行参数永久化存储
                }
            }

            Component.onCompleted: {
                if(para_name != ""){
                    textInput.text = cpp_para.try_get_para(para_name,"0",para_table)
                }
            }
        }
    }

    // 在需要更新参数时，重新刷新参数
    Connections {
        target: cpp_log
        onQml_fresh_parameter:{
            if(para_name != ""){
                textInput.text = cpp_para.try_get_para(para_name,"0",para_table)
                console.log("fresh", para_name, textInput.text)
            }
        }
    }

    // 在需要更新参数时，重新刷新参数
    Connections {
        target: cpp_signal
        onQml_fresh_parameter:{
            if(para_name != ""){
                var text= 0.0
                text = cpp_para.try_get_para(para_name,"0")
                textInput.text  = text
                console.log("fresh", para_name, textInput.text)
            }
        }
    }
}

