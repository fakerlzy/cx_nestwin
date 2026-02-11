import QtQuick 2.9
import QtQuick.Controls 2.2

Item {
    implicitWidth: 125
    implicitHeight: 30

    property string para_name: ""   //参数名
    property string table_name: ""  //数据库表名

    // 私有变量,外界不要配置
    property string m_value:  para_name+"_value"

    CheckBox {
        id: checkBox
        height: parent.height
        anchors.right: parent.right
//        font.pixelSize: 14
        font.pointSize: 10.5
        text: para_name

        onClicked: {
            if(para_name != ""){
                cpp_tool.set_para(m_value, checked?"true":"false", table_name)
            }
        }

        Component.onCompleted: {
            if(para_name != ""){
                checkBox.checked = (cpp_tool.get_para(m_value, table_name) === "true")
            }
        }
    }

//    Connections {
//        target: tech_tool
//        function onUpdate_para(tname, tvalue){
//            if(tname === m_checked){
//                checkBox.checked = tvalue
//            }
//        }
//        function onUpdate_all_para(){
//            if(para_name != ""){
//                checkBox.checked = (tech_tool.get_tech_para(m_checked) == "true")
//            }
//        }
//    }
}

