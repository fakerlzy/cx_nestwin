import QtQuick 2.8

Rectangle
{
    property var strDescribe: qsTr("LineEdit")
    property var strValue: ""
    property var strParamName: ""


    property string tag: qsTr("参数名称")       //用于界面显示的中文提示
    property var suffix: qsTr("后缀")       //用于显示输入框的后缀，一般为数据的单位
    property string para_name: ""             //用于参数配置的名字
    property string para_table:"General"
    property var tag_width: width*0.35*dShowRatio_Min       //左边文字的宽度
    property var tag_color: "#FFFFFF"
    property var tfontsize: 12*dShowRatio_Min
    property bool isEditing: false
    property alias input: textInput
    property var enable_input_lmt:2  //0.不做任何限制  1.限制字符 2.只允许数字和小数点
    property var enable_value_lmt:0  //0.不做任何限制  1.限制数值范围
    property var max_value_lmt:99999  //
    property var min_value_lmt:0  //
    property var decimal_places: -1  //-1表示不限制小数位数，其他值表示限制的小数位数
    property var colorNormal: "#373737"

    signal text_changed
    signal edit_finished
    color: colorNormal

    Text
    {
        id: textDescribe

        anchors.left: parent.left
        anchors.top: parent.top
        width: contentWidth + 6
        height: parent.height

        verticalAlignment: Text.AlignVCenter

        font.pixelSize: 14
        font.family: "黑体"
        color: tag_color
        text: strDescribe
    }

    Rectangle
    {
        border.color: "#A3A3A3"
        border.width: 1
        color: colorNormal

        anchors.left: textDescribe.right
        anchors.top: textDescribe.top
        anchors.right: parent.right
        height: parent.height

        TextInput
        {
            id: textInput

            anchors.fill: parent

            selectByMouse: true
            clip: true
            inputMethodHints: Qt.ImhDigitsOnly

//            font.pixelSize: tfontsize
            color: tag_color
            text: ""


            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
//            font.pointSize: tfontsize//12*dShowRatio_Min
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

            onFocusChanged: {//点击弹出键盘功能
                isEditing = true
                if(focus){
                    textInput.selectAll()
                }
                else{
                    textInput.select(textInput.text.length,textInput.text.length)
                    // 失去焦点时应用值范围限制
                    applyValueLimit()
                    
                    if(para_name!==""){
                        cpp_para.set_para(para_name, text) //进行参数永久化存储
                        if(text===""){
                            text="0"
                        }
                        strValue = text
                    }
                    edit_finished()
                }

                if(focus&&m_para.enableShowMoveKeyBoard){

                    m_para.targetInput = textInput    //设置输入对象
                    m_para.isShowMoveKeyBoard = true  //显示输入键盘
                    m_para.open_keyboard()//显示输入键盘
                    m_para.targetName = tag
                }
                else{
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
                    cpp_para.set_para(para_name, text) //进行参数永久化存储
                    if(text===""){
                        text="0"
                    }

                    strValue = text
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
                    var hasDot = false  // 标记是否已经有小数点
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
                        if(tmpText[i]==='.' && !hasDot){
                            destValue+=(tmpText[i])
                            hasDot = true  // 标记已经添加了小数点
                        }
                    }
                    
                    // 限制小数位数
                    if(decimal_places >= 0){
                        var dotIndex = destValue.indexOf('.')
                        if(dotIndex !== -1 && destValue.length - dotIndex - 1 > decimal_places){
                            destValue = destValue.substring(0, dotIndex + decimal_places + 1)
                        }
                    }
                    
                    textInput.text = destValue

                    // 值范围限制已移至 onEditingFinished，输入过程中不限制

                }
                if(para_name!="" && isEditing){
                    if(text==="0"){
                        text="0"
                    }
                     cpp_para.set_para(para_name, text) //进行参数永久化存储
                    strValue = text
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
                    strValue = textInput.text
                }
            }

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

                strValue = textInput.text
                console.log("fresh", para_name, textInput.text)
            }
        }
    }
}
