import QtQuick 2.8

Item {

    implicitHeight: 28*dShowRatio_H
    implicitWidth: 200*dShowRatio_W

    property string tag: qsTr("参数名称")       //用于界面显示的中文提示
    property var suffix: qsTr("后缀")       //用于显示输入框的后缀，一般为数据的单位
    property string para_name: ""             //用于参数配置的名字
    property string para_table:"General"
    property var tag_width: width*0.35        //左边文字的宽度
    property var tfontsize: 14*dShowRatio_Min
    property var nlayer: 0

    property var input_tech:"LaserCut" //工艺

    property alias textInput: textInput

    property bool isEditing: false
    property var m_nUseLayerSelfParam :""
    signal edit_finished

    // 输入框左边文字部分
    Text {
        id: i_tag
        width: tag_width
        height: parent.height
        wrapMode: Text.WordWrap
        color: "black"
//        font.pixelSize: tfontsize
        font.pointSize: tfontsize*0.75
        font.family: localFont.name
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignRight
        text: tag
    }

    Text {
        id: i_suffix
        x: i_input.x+i_input.width+5
        width: parent.width*0.2
        height: parent.height
        wrapMode: Text.WordWrap
        color: "black"
//        font.pixelSize: tfontsize
        font.pointSize: tfontsize*0.75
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
        border.color: "gray"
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
//            font.pixelSize:tfontsize
            font.pointSize: tfontsize*0.75
            font.family: localFont.name
            onFocusChanged: {
                if(focus){
                    isEditing = true
                    m_para.targetInput = textInput    //设置输入对象
                    m_para.isShowKeyBoard = true  //显示输入键盘
                }
                else {
                    isEditing = false
                    if(m_para.targetInput === textInput){
                        m_para.targetInput = ""       //设置输入对象
                        m_para.isShowKeyBoard = false //关闭输入键盘
                    }
                }
            }

            onEditingFinished: {
                focus = false
                edit_finished()
            }

            onTextChanged: {//实现鼠标焦点不需要消失，直接能保存修改的参数，
                if(para_name!="" && isEditing){
                    var packname = param_mge.get_local_para("m_strPackName")
                    var materialname = param_mge.get_local_para("m_strMaterialName")
                    //var techname = param_mge.get_local_para("m_strTechName")
                    var Configpath = param_mge.get_config_path()
                    var path = ""
                    if(m_nUseLayerSelfParam==="0"){
                        path = Configpath+"TechLibrary/"+packname
                        param_mge.set_path_para(path,materialname, input_tech+".ini", para_name,textInput.text) //进行参数永久化存储
                    }
                    else{
                        path = Configpath+"TechLibrary/"+packname+"/"+materialname
                        param_mge.set_path_para(path,input_tech, nlayer+".ini", para_name,textInput.text) //进行参数永久化存储
                    }
                }
            }
            Component.onCompleted: {
                 m_nUseLayerSelfParam = param_mge.try_get_ini_para("m_nUseLayerSelfParam","0")
                if(para_name != ""){
                    var packname = param_mge.get_local_para("m_strPackName")
                    var materialname = param_mge.get_local_para("m_strMaterialName")
                    //var techname = param_mge.get_local_para("m_strTechName")
                    var  Configpath= param_mge.get_config_path()
                    var path = ""
                    if(m_nUseLayerSelfParam==="0"){
                        path = "TechLibrary/"+packname
                        textInput.text = param_mge.try_get_path_para(path,materialname, input_tech+".ini", para_name,"0")
                    }
                    else{
                        path = Configpath+"TechLibrary/"+packname+"/"+materialname
                        textInput.text = param_mge.try_get_path_para(path,input_tech, nlayer+".ini", para_name,"0")
                    }

                }
            }
        }
    }

    // 在需要更新参数时，重新刷新参数
    Connections {
        target: cpp_signal
        onQml_fresh_parameter:{
            if(para_name != ""){
                var packname = param_mge.get_local_para("m_strPackName")
                var materialname = param_mge.get_local_para("m_strMaterialName")
                //var techname = param_mge.get_local_para("m_strTechName")
                var path = ""
                if(m_nUseLayerSelfParam==="0"){
                    path = "TechLibrary/"+packname
                    textInput.text = param_mge.try_get_path_para(path,materialname, input_tech+".ini", para_name,"0")
                }
                else{
                    path = "TechLibrary/"+packname+"/"+materialname
                    textInput.text = param_mge.try_get_path_para(path,input_tech, nlayer+".ini", para_name,"0")
                }
                console.log("fresh", para_name, textInput.text)
            }
        }
    }
}

