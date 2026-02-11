import QtQuick 2.8
import QtQuick.Controls 2.2

Item {
    implicitWidth: 120*dShowRatio_W
    implicitHeight: 30*dShowRatio_H

    property string para_name: ""             //用于参数配置的名字
    property alias box: box                   //用于外界直接使用属性
    property var value_mode: 0             //组框值的类型，0.保存组框文字  1.保存组框项索引

    signal index_change(var index)            //用于对外传输信号

    ComboBox {
        id: box
        anchors.fill: parent
        background: Rectangle {color: "#00000000"; border.width: 1}
        font.family: localFont.name
        font.pointSize: 12*dShowRatio_Min
        onActivated:  {
            if(para_name != ""){
                displayText = model[currentIndex]
                if(value_mode===0){
                    cpp_para.set_para(para_name, displayText)
                }
                else if(value_mode===1){
                    cpp_para.set_para(para_name, currentIndex)
                }
            }
            index_change(currentIndex)
        }

        Component.onCompleted: {
            if(para_name != ""){
                if(value_mode===0){
                    box.displayText = cpp_para.try_get_para(para_name,"")
                }
                else if(value_mode===1){
                    box.currentIndex = cpp_para.try_get_para(para_name, "0")
                    box.displayText = box.model[box.currentIndex]
                }
            }
        }
    }

    // 绑定更新参数的信号
    Connections {
        target: cpp_signal
        onQml_fresh_parameter:{
            if(para_name != ""){
                if(value_mode===0){
                    box.displayText = cpp_para.try_get_para(para_name,"")
                }
                else if(value_mode===1){
                    box.currentIndex = cpp_para.try_get_para(para_name, "0")
                    box.displayText = box.model[box.currentIndex]
                }
            }
        }
    }
}
