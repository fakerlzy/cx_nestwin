import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

JWidget {
    title_text: qsTr("参数操作")
    width: 300*dShowRatio_W
    height: 350*dShowRatio_H
    Text {
        x: 8*dShowRatio_W
        y: 49*dShowRatio_H
        width: 74*dShowRatio_W
        height: 21*dShowRatio_H
        text: qsTr("一级参数")
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignRight
//        font.pixelSize: 14
        font.pointSize: 10.5*dShowRatio_W
        font.family: localFont.name
    }

    TextField {
        id: layer1
        x: 88*dShowRatio_W
        y: 45*dShowRatio_H
        width: 200*dShowRatio_W
        height: 30*dShowRatio_H
//        font.pixelSize: 14
        font.pointSize: 10.5*dShowRatio_W
        font.family: localFont.name
        selectByMouse: true
    }

    Text {
        x: 8*dShowRatio_W
        y: 95*dShowRatio_H
        width: 74*dShowRatio_W
        height: 21*dShowRatio_H
        text: qsTr("二级参数")
//        font.pixelSize: 14
        font.pointSize: 10.5*dShowRatio_W
        font.family: localFont.name
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignRight
    }

    TextField {
        id: layer2
        x: 88*dShowRatio_W
        y: 91*dShowRatio_H
        width: 200*dShowRatio_W
        height: 30*dShowRatio_H
//        font.pixelSize: 14
        font.pointSize: 10.5*dShowRatio_W
        font.family: localFont.name
        selectByMouse: true
    }

    Button {
        id: add_layer_btn
        x: 88*dShowRatio_W
        y: 133*dShowRatio_H
        width: 200*dShowRatio_W
        height: 30*dShowRatio_H
        text: qsTr("添加参数表")
//        font.pixelSize: 16
        font.pointSize: 12*dShowRatio_W
        font.family: localFont.name
        onClicked: add_table()
    }

    Text {
        x: 8*dShowRatio_W
        y: 179*dShowRatio_H
        width: 74*dShowRatio_W
        height: 21*dShowRatio_H
        text: qsTr("参数名")
//        font.pixelSize: 14
        font.pointSize: 10.5*dShowRatio_W
        font.family: localFont.name
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignRight
    }

    TextField {
        id: para_name
        x: 88*dShowRatio_W
        y: 175*dShowRatio_H
        width: 200*dShowRatio_W
        height: 30*dShowRatio_H
//        font.pixelSize: 14
        font.pointSize: 10.5*dShowRatio_W
        font.family: localFont.name
        selectByMouse: true
    }

    Text {
        x: 8*dShowRatio_W
        y: 224*dShowRatio_H
        width: 74*dShowRatio_W
        height: 21*dShowRatio_H
        text: qsTr("参数值")
//        font.pixelSize: 14
        font.pointSize: 10.5*dShowRatio_W
        font.family: localFont.name
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignRight
    }

    TextField {
        id: para_value
        x: 88*dShowRatio_W
        y: 220*dShowRatio_H
        width: 200*dShowRatio_W
        height: 30*dShowRatio_H
//        font.pixelSize: 14
        font.pointSize: 10.5*dShowRatio_W
        font.family: localFont.name
        selectByMouse: true
    }

    Text {
        x: 8*dShowRatio_W
        y: 270*dShowRatio_H
        width: 74*dShowRatio_W
        height: 21*dShowRatio_H
        text: qsTr("参数类型")
//        font.pixelSize: 14
        font.pointSize: 10.5*dShowRatio_W
        font.family: localFont.name
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignRight
    }

    ComboBox {
        id: para_type
        x: 88*dShowRatio_W
        y: 265*dShowRatio_H
        width: 200*dShowRatio_W
        height: 30*dShowRatio_H
//        font.pixelSize: 14
        font.pointSize: 10.5*dShowRatio_W
        font.family: localFont.name
        model: ["Input", "ComboBox", "CheckBox", "SegLine", "PlaceHolder","RadioButton"]
    }

    Button {
        id: add_para_btn
        x: 88*dShowRatio_W
        y: 305*dShowRatio_H
        width: 200*dShowRatio_W
        height: 30*dShowRatio_H
        text: qsTr("添加具体参数")
//        font.pixelSize: 16
        font.pointSize: 12*dShowRatio_W
        font.family: localFont.name
        onClicked: add_para()
    }


    // 进行处理参数
    function add_table(){ //添加参数表
        // 往一级参数表里面添加二级参数表
        cpp_tool.set_para(layer2.text, "", layer1.text)
        // 新建一个二级参数表
        cpp_tool.create_table(layer1.text+"_"+layer2.text)
    }

    function add_para(){ //添加具体参数
        // 添加参数
        var table  =  layer1.text+"_"+layer2.text
        var pname  =  para_name.text
        var ptype  =  para_type.currentText
        var pvalue =  para_value.text
        // 设置参数
        cpp_tool.set_para("add_"+pname, ptype, table)
        cpp_tool.set_para(pname+"_value", pvalue, table)
        // 设置补充
        if(ptype === "ComboBox"){
            cpp_tool.set_para(pname+"_index", "0", table)
        }

    }
}
