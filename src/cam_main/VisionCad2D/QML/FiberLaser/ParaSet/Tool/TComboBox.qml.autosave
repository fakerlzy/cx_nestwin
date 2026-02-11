import QtQuick 2.9
import QtQuick.Controls 2.2

Item {
    implicitWidth: 260
    implicitHeight: 30
    property int text_width: 120

    property string para_name: ""   //参数名
    property string table_name: ""  //数据库表名

    // 私有变量,外界不要配置
    property bool   isInited: false
    property string m_value: para_name+"_value"
    property string m_index: para_name+"_index"

    Text {
        text: para_name
//        font.pixelSize: 14
        font.pointSize: 10.5
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignRight
        width: text_width
        height: parent.height
    }

    ComboBox {
        id: cbox
        x: text_width+5
        width: parent.width-x
        height: parent.height
        background: Rectangle{color: "#00000000"; border.color:"lightgray"}
//        font.pixelSize: 14
        font.pointSize: 10.5
        currentIndex: 0
        onCurrentIndexChanged: {
            if(isInited && para_name != ""){
                cpp_tool.set_para(m_index, currentIndex, table_name)
            }
            isInited = true
        }
    }

    Component.onCompleted: {
        if(para_name != ""){
            cbox.model = cpp_tool.get_para(m_value, table_name).split(",")
            cbox.currentIndex = cpp_tool.get_para(m_index, table_name)
            if(cbox.currentIndex === 0){
                isInited = true
            }
        }
    }

//    Connections {
//        target: tech_tool
//        function onUpdate_para(tname, tvalue){
//            if(tname===m_index && tvalue !== cbox.currentIndex){
//                cbox.currentIndex = tech_tool.get_tech_para(m_index)
//            }
//            else if(tname===m_model && tvalue !== cbox.model){
//                cbox_model = tech_tool.get_tech_para(m_model)
//            }
//        }
//        function onUpdate_all_para(){
//            if(para_name != ""){
//                cbox_model = tech_tool.get_tech_para(m_model)
//                cbox.currentIndex = tech_tool.get_tech_para(m_index)
//            }
//        }
//    }
}
