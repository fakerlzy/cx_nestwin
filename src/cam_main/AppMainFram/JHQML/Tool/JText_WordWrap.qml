//import QtQuick 2.9
//import QtQuick.Controls 2.2
import QtQuick 2.8

Item {
    id: root
    // 通用属性
    property var ptype: "PText"
    property var pid: -1
    property var tag: ""
    property string folder_name: ""
    property string file_name: ""
    property string para_name: ""             //用于参数配置的名字
    property string para_table:"General"

    // 个性属性
    property var tag_color: "black"
    property var tag_width: 100*dShowRatio_W
    property var value: ""
    property var value_color: "black"
    property var value_align: "center"

    // 默认属性
    property var text_size:0
    property alias textl: l_tag
    property alias textr: r_tag




    Text { //左侧文字
        id: l_tag
        text: tag
//        font.pixelSize: text_size
        font.pointSize: text_size*0.75*dShowRatio_Min
        font.family:localFont.name
        color: tag_color
        wrapMode: Text.WordWrap
//        verticalAlignment: Text.AlignVCenter
//        horizontalAlignment: Text.AlignLeft
        width: tag_width
        height: parent.height

    }

    Text { //右侧文字
        id: r_tag
        text: value
        width: parent.width-tag_width
//        font.pixelSize: text_size
        font.pointSize: text_size*0.75*dShowRatio_Min
        font.family:localFont.name
        color: value_color
//        verticalAlignment: Text.AlignVCenter
        wrapMode: Text.WordWrap
//        horizontalAlignment:{
//        }
        //anchors.centerIn: parent
        height: parent.height
        anchors.left: l_tag.right
    }

    Component.onCompleted: {

        if(value_align==="center"){
        r_tag.horizontalAlignment = Text.AlignHCenter}
        else if(value_align==="left"){
            r_tag.horizontalAlignment = Text.AlignLeft}
        else if(value_align==="right"){
            r_tag.horizontalAlignment = Text.AlignRight}

        if(para_name != ""){
            value = cpp_para.try_get_para(para_name,"0")
        }
    }
    // 在需要更新参数时，重新刷新参数
    Connections {
        target: cpp_signal
        onQml_fresh_parameter:{
            if(para_name != ""){
                value = cpp_para.try_get_para(para_name,"0")
                console.log("fresh", para_name, value)
            }
        }
    }

}
