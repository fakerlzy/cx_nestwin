pragma Singleton

import QtQuick 2.8

Item {
    //uipara对应里面的id，ui对应外面访问的值
    //外面访问ui等同于本地访问uipara
    //外界使用 import JHQML 1.0    JParameter.ui.scale
    property alias ui: uipara

    QtObject {
        id: uipara
        // 软件界面基本参数
        property var background_color: "gray"
        property var scale: 1.0
    }

    // 基础工艺参数库
    property var basic_tools: [
        "qrc:/JHQML/Tool/TButton_Text.qml",
        "qrc:/JHQML/Tool/TButton_MT.qml",
        "qrc:/JHQML/Tool/Paint2D.qml",
        "qrc:/JHQML/Function/TLogBox.qml"
    ]
    // 高级工艺参数库
    property var advance_tools: [
        "qrc:/JHQML/Tool/TButton_Text.qml",
        "qrc:/JHQML/Tool/TButton_MT.qml",
        "qrc:/JHQML/Tool/Paint2D.qml",
        "qrc:/JHQML/Function/TLogBox.qml",
        "qrc:/JHQML/Function/TMotorCtrl.qml"
    ]

    property var propertyItem: null

    Component.onCompleted: {
        propertyItem = Qt.createComponent("qrc:/JHQML/Tool/TPropertyItem.qml")
    }
}
