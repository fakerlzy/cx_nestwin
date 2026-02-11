import QtQuick 2.8
import QtQuick.Controls 2.2

Item {
    // 软件配置参数
    property var  software_width: 1280
    property var  software_height: 800
    property var  software_title: SOFTWARE+"程序"
    property var  qml_src: "qrc:/"+SOFTWARE+"/Module/MainFrame.qml"
    property bool isShowDebugWindow: false
    property bool isShowMax: false

    // 其它属性
}
