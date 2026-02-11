import QtQuick 2.9
import QtQuick.Controls 2.2

Item {
    implicitWidth: 103
    implicitHeight: 30

    property string para_name: ""  //参数名
    property string tag: ""

    // 私有变量,外界不要配置
    property string m_tag:      para_name+"_tag"
    property string m_checked:  para_name+"_value"

    CheckBox {
        id: checkBox
        height: parent.height
        anchors.right: parent.right
        font.pixelSize: 14
        text: tag

        onClicked: {
            if(para_name != ""){
                tech_tool.set_tech_para(m_checked, checked)
            }
        }

        Component.onCompleted: {
            if(para_name != ""){
                // 获取tag文字
                if(tag === ""){
                    tag += tech_tool.get_tech_para(m_tag)
                }
                // 获取参数内容
                checkBox.checked = (tech_tool.get_tech_para(m_checked) == "true")
            }
        }

        Connections {
            target: tech_tool
            function onUpdate_para(tname, tvalue){
                if(tname === m_checked){
                    checkBox.checked = tvalue
                }
            }
            function onUpdate_all_para(){
                if(para_name != ""){
                    checkBox.checked = (tech_tool.get_tech_para(m_checked) == "true")
                }
            }
        }
    }
}

