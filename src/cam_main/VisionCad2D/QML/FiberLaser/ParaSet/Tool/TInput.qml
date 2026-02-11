import QtQuick 2.9
import QtQuick.Controls 2.2

Item {
    implicitWidth: 260
    implicitHeight: 30
    property int text_width: 150

    property string para_name:  ""  //参数名
    property string table_name: ""  //数据库表名

    // 私有变量,外界不要配置
    property string m_value:  para_name+"_value"

    Text {
        text: para_name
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
                cpp_tool.set_para(m_value, input.text, table_name)
            }
        }
    }

    Component.onCompleted: {
        if(para_name != ""){
            input.text += cpp_tool.get_para(m_value, table_name)
        }
    }

//    Connections {
//        target: tech_tool
//        function onUpdate_para(tname, tvalue){
//            if(tname === m_text   &&   tvalue !== input.text){
//                input.text = tvalue
//            }
//        }
//        function onUpdate_all_para(){
//            if(para_name != ""){
//                input.text = tech_tool.get_tech_para(m_text)
//            }
//        }
//    }
}
