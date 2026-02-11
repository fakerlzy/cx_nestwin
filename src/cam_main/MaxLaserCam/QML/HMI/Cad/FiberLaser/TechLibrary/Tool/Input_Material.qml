import QtQuick 2.8

Item {

    implicitHeight: 30*dShowRatio_H
    implicitWidth: 260*dShowRatio_W

    property string tag: qsTr("参数名称")       //用于界面显示的中文提示
    property string para_name: ""             //用于参数配置的名字
    property string para_table:"General"
    property var text_width: width*0.2       //用于设置左侧文字的宽度
    property var fontheight: height-14*dShowRatio_Min
    property alias textInput: textInput
    property var bordercolor: "gray"
    property var tag_color: "black"
    property bool isEditing: false

    signal edit_finished

    // 输入框左边文字部分
    Text {
        width: text_width
        height: parent.height
        wrapMode: Text.WordWrap
        color: tag_color
//        font.pixelSize: fontheight
        font.pointSize: fontheight*0.75
        font.family: localFont.name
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
        radius: 4*dShowRatio_W
        border.color: bordercolor
        border.width: 1

        TextInput{
            id: textInput
            clip: true
            anchors.fill: parent
            selectionColor: "#808000"
            selectByMouse: true
            color: "gray"
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
//            font.pixelSize: parent.height-12
            font.pointSize: (parent.height-12*dShowRatio_Min)*0.75
            font.family: localFont.name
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

            onEditingFinished: {
//                if(para_name != ""){
//                     cpp_para.set_para(para_name, text) //进行参数永久化存储
//                }
                textInput.focus = false
                edit_finished()
            }
            onTextChanged: {//实现鼠标焦点不需要消失，直接能保存修改的参数，
                if(para_name!=""){
                    var  Configpath= param_mge.get_config_path()
                    var path = Configpath+"TechLibrary";
                    var packname = param_mge.get_local_para("m_strPackName")
                     param_mge.set_path_para(path,packname, "material.ini", para_name,textInput.text) //进行参数永久化存储
                }
            }

            Component.onCompleted: {
                if(para_name != ""){
                    var  Configpath= param_mge.get_config_path()
                    var path = Configpath+"TechLibrary";
                    var packname = param_mge.get_local_para("m_strPackName")
                    textInput.text = param_mge.try_get_path_para(path,packname, "material.ini", para_name,"0")
                }
            }
        }
    }

    // 在需要更新参数时，重新刷新参数
    Connections {
        target: cpp_signal
        onQml_fresh_parameter:{
            if(para_name != ""){
                var  Configpath= param_mge.get_config_path()
                var path = Configpath+"TechLibrary";
                var packname = param_mge.get_local_para("m_strPackName")
                textInput.text = param_mge.try_get_path_para(path,packname, "material.ini", para_name,"0")
                console.log("fresh", para_name, textInput.text)
            }
        }
    }
}
