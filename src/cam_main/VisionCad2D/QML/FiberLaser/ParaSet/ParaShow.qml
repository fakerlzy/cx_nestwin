import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Rectangle {
    id: rect
    border.width: 1

    property var widget_list: {
        "PInput":       Qt.createComponent("qrc:/JHQML/ParaSet/PInput.qml"),
        "PComboBox":    Qt.createComponent("qrc:/JHQML/ParaSet/PComboBox.qml"),
        "PCheckBox":    Qt.createComponent("qrc:/JHQML/ParaSet/PCheckBox.qml"),
        "PSegLine":     Qt.createComponent("qrc:/JHQML/ParaSet/PSegLine.qml"),
        "PGroupBox":    Qt.createComponent("qrc:/JHQML/ParaSet/PGroupBox.qml"),
        "PText":        Qt.createComponent("qrc:/JHQML/ParaSet/PText.qml"),
        "PButtonText":  Qt.createComponent("qrc:/JHQML/ParaSet/PButtonText.qml"),
        "PButtonIcon":  Qt.createComponent("qrc:/JHQML/ParaSet/PButtonIcon.qml"),
        "PRadioButton": Qt.createComponent("qrc:/JHQML/ParaSet/PRadioButton.qml"),
        "PIconTextBtn": Qt.createComponent("qrc:/JHQML/ParaSet/PIconTextBtn.qml")
    }

    ScrollView {
        anchors.fill: parent
        anchors.margins: 1
        contentHeight: 1000*dShowRatio_H
        contentWidth: 1600*dShowRatio_W
        clip: true

        Item {
            id: para_container
            anchors.fill: parent
        }
    }

    // 用于吸收焦点
    MouseArea {
        anchors.fill: parent
        propagateComposedEvents: true
        onPressed: {
            para_container.forceActiveFocus()
            mouse.accepted = false
        }
    }

/******************** 功能函数 ********************/
    // 清空参数列表
    function clear_para_show(){
        clear_childs(para_container)
    }

    // 获取列表中所有需要添加的控件，并且
    function get_para_items(table_name){
        // 先清空参数
        clear_para_show()
        // 开始添加参数
        var rtn = cpp_para.get_ui_items(table_name)
        for(var i=0; i<rtn.length; i+=9){
            //[1]获取Component对象
            var component = widget_list[rtn[i]]
            //[2]构建控件参数
            var ha = "hello"
            var para = {
                "pid": rtn[i+1],
                "x": rtn[i+3],
                "y": rtn[i+4],
                "width": rtn[i+5],
                "height": rtn[i+6],
                "visible": rtn[i+7].search(cpp_para.machine) !== -1
            }
            //[3]创建控件
            component.createObject(para_container, para)
        }
    }

    // 直接显示QML界面
    function show_qml(qmlsrc){
        // 先清空参数
        clear_para_show()
        // 显示界面
        Qt.createComponent(qmlsrc).createObject(para_container)
    }
}
