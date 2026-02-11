import QtQuick 2.8

Item {

    implicitHeight: 28*dShowRatio_H
    implicitWidth: 200*dShowRatio_W

    property string tag: qsTr("参数名称")       //用于界面显示的中文提示
    property var suffix: qsTr("后缀")       //用于显示输入框的后缀，一般为数据的单位
    property string para_name: ""             //用于参数配置的名字
    property string para_table:"General"
    property var tag_width: width*0.35       //左边文字的宽度
    property var suffix_width: width*0.2       //左边文字的宽度
    property var tfontsize: 12
    property var name_color: "black"
    property var value_color:"black"
    property var input_board_color:"black"
    property var enable_input_lmt:2  //0.不做任何限制  1.限制字符 2.只允许数字和小数点
    property var enable_value_lmt:0  //0.不做任何限制  1.限制数值范围
    property var max_value_lmt:99999  //
    property var min_value_lmt:0  //


    property var disable_name_color: "gray"
    property var disable_value_color: "gray"

    property alias textInput: textInput

    property bool isEditing: false

    signal edit_finished
    signal text_changed
    // 输入框左边文字部分
    Text {
        id: i_tag
        width: tag_width
        height: parent.height
        wrapMode: Text.WordWrap
        color: name_color
//        font.pixelSize: 16
        font.pointSize: tfontsize//12*dShowRatio_Min
        font.family: localFont.name
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignRight
        text: tag
    }

    Text {
        id: i_suffix
        x: i_input.x+i_input.width+5
        width: suffix_width
        height: parent.height
        wrapMode: Text.WordWrap
        color: name_color
//        font.pixelSize: 16
        font.pointSize: tfontsize//12*dShowRatio_Min
        font.family: localFont.name
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignLeft
        text: suffix
    }

    // 输入框部分
    Rectangle{
        id: i_input
        x: i_tag.width+5
        width: parent.width-i_tag.width-i_suffix.width-10
        height: parent.height
        color: Qt.rgba(1.0,1.0,1.0,0.1)
        radius: 0
        border.color: input_board_color
        border.width: 1

        TextInput{
            id: textInput
            clip: true
            anchors.fill: parent
            selectionColor: "#808000"
            selectByMouse: true
            color: value_color
            inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhPreferNumbers
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
//            font.pixelSize: tfontsize
            font.pointSize: tfontsize//12*dShowRatio_Min
            font.family: localFont.name

            // 值范围限制函数
            function applyValueLimit() {
                if(enable_value_lmt!=0){
                    var tmpValue = parseFloat(textInput.text)
                    if(isNaN(tmpValue)){
                        tmpValue = min_value_lmt
                    }
                    if(tmpValue>max_value_lmt){
                        tmpValue=max_value_lmt
                    }else if(tmpValue<min_value_lmt){
                        tmpValue = min_value_lmt
                    }
                    textInput.text = tmpValue
                }
            }

            onActiveFocusChanged: {//点击弹出键盘功能
                isEditing = true
                if(activeFocus){
                    textInput.selectAll()
                }
                else{
                    textInput.select(textInput.text.length,textInput.text.length)
                    // 失去焦点时应用值范围限制
                    applyValueLimit()
                    
                    if(para_name!==""){
                        if(text===""){
                            text="0"
                        }
                        cpp_para.set_para(para_name, text) //进行参数永久化存储
                    }
                    edit_finished()
                }

                if(activeFocus&&m_para.enableShowMoveKeyBoard){

                    m_para.targetInput = textInput    //设置输入对象
                    m_para.isShowMoveKeyBoard = true  //显示输入键盘
                    m_para.open_keyboard()//显示输入键盘
                    m_para.targetName = tag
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
                // 在按回车时进行值范围限制
                applyValueLimit()

                if(para_name!==""){
                    if(text===""){
                        text="0"
                    }

                    cpp_para.set_para(para_name, text) //进行参数永久化存储
                    console.log("para_name",para_name+"="+text)
                }
                textInput.focus = false
                edit_finished()
            }

            onTextChanged: {//实现鼠标焦点不需要消失，直接能保存修改的参数，

                if(enable_input_lmt!=0){
                    //限制输入数值必须是数字、小数点、负号
                    var tmpText = textInput.text
                    var tlength = tmpText.length
                    var destValue=""
                    for(var i=0;i<tlength;i++){
                        if(tlength===2){
                            if(i===0 && tmpText[0]==='0' && tmpText[1]!=='.'){
                                continue
                            }
                        }

                        if(i===0&&tmpText[i]==='.'){
                            continue
                        }
                        if(i!==0 && tmpText[i]==='-'){
                            continue
                        }
                        if(tmpText[i]>='0' && tmpText[i]<='9'){
                            destValue+=(tmpText[i])
                        }
                        if(tmpText[i]==='-' && enable_input_lmt==1){
                            destValue+=(tmpText[i])
                        }
                        if(tmpText[i]==='.'){
                            destValue+=(tmpText[i])
                        }
                    }
                    textInput.text = destValue

                    // 值范围限制已移至 onEditingFinished，输入过程中不限制

                }


                if(para_name!="" && isEditing){
                     cpp_para.set_para(para_name, text) //进行参数永久化存储
                    //如果是步进速度和距离参数改了才更新参数
//                    var nMachineType = cpp_para.try_get_para("m_nMachType","1")
                    if(para_name==="m_dJogStepLen"||para_name==="m_dJogStepSpeed"){
                        cpp_tool.send_cmd("GtsGlueMotion","updataParam")
                    }
                }
                text_changed()
            }

            Component.onCompleted: {
                if(para_name != ""){
                    textInput.text = cpp_para.try_get_para(para_name,"0")
                    if(textInput.text===""){
                        textInput.text="0"
                        cpp_para.set_para(para_name,"0")
                    }
                }
            }
        }
    }


    function setEnable(bEnable){
        if(bEnable){

        }
        else{

        }
    }

    // 在需要更新参数时，重新刷新参数
    Connections {
        target: cpp_signal
        onQml_fresh_parameter:{
            if(para_name != ""){
                textInput.text = cpp_para.try_get_para(para_name,"0")
                if(textInput.text===""){
                    textInput.text="0"
                    cpp_para.set_para(para_name,"0")
                }
                console.log("fresh", para_name, textInput.text)
            }
        }
    }
}

