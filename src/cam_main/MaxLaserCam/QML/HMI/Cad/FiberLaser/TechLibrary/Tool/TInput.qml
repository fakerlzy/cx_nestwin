import QtQuick 2.9
import QtQuick.Controls 2.2

Item {
    implicitWidth: 216
    implicitHeight: 30
    property int text_width: 85

    property string para_name: ""  //参数名
    property string tag: ""

    // 私有变量,外界不要配置
    property string m_tag:   para_name+"_tag"
    property string m_text:  para_name+"_value"

    Text {
        text: tag
//        font.pixelSize: 14
        font.pointSize: 10.5
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignRight
        width: text_width
        height: parent.height
    }

    TextField {
        id: input
        x: text_width+5
        width: parent.width-x
        height: parent.height
//        font.pixelSize: 14
        font.pointSize: 10.5
        horizontalAlignment: Text.AlignHCenter
        selectByMouse: true

        onEditingFinished: {
            if(para_name != ""){
                input.focus = false
                tech_tool.set_tech_para(m_text, input.text)
            }
        }
    }

    Component.onCompleted: {
        if(para_name != ""){
            // 获取tag文字
            if(tag === ""){
                tag = tech_tool.get_tech_para(m_tag)
            }
            // 获取参数内容
            input.text += tech_tool.get_tech_para(m_text)
        }
    }

    Connections {
        target: tech_tool
        function onUpdate_para(tname, tvalue){
            if(tname === m_text   &&   tvalue !== input.text){
                input.text = tvalue
            }
        }
        function onUpdate_all_para(){
            if(para_name != ""){
                input.text = tech_tool.get_tech_para(m_text)
            }
        }
    }
}
