import QtQuick 2.8
import QtQuick.Controls 2.2

Item {
    // 软件配置参数
    property var  software_width: 1024
    property var  software_height: 600
    property var  software_title: SOFTWARE+"程序"
    property var  qml_src: "qrc:/"+SOFTWARE+"/Module/MainFrame.qml"
    property bool isShowDebugWindow: false
    property bool isShowMax: false

    property var mainwin: ""
    // CAD控件需要使用到的东西
    property var pen_color: cpp_main.get_ini_para("Color_0")  //CAD控件的默认画笔颜色
    property var pen_color_index
    property int cad_creat_index: 0
    property int cad_max_num: 0
    property var cur_name_text: ""

    // 其它属性
}
