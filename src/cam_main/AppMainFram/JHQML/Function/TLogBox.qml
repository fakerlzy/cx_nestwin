import QtQuick 2.8
import QtQuick.Controls 2.2
import JHQML 1.0

JFrame_Basic {
    implicitWidth: 100
    implicitHeight: 100

    // Tool基础参数 x,y,width,height
    signal selected(var obj)                   //被选中的信号
    property var src_component: null           //源Component，用于构造自己
    property string tool_url: "qrc:/JHQML/Function/TLogBox.qml"


    property var tool_pare: {
        "x": qsTr("X坐标"),
        "y": qsTr("Y坐标"),
        "width": qsTr("宽度"),
        "height": qsTr("高度")
    }


    // 控件参数
    property bool   is_mask: false

    // 默认参数
    property int max_lines:  1000
    property int mark_lines: max_lines*0.51

    property int line_index: 0
    property int line_count: 0

    ScrollView {
        id: scrollView
        anchors.fill: parent

        TextArea {
            id: textArea
            anchors.fill: parent
            textFormat: TextEdit.RichText
            color: "white"

            Connections {
                target: cpp_log
                function onQml_vlog(str) {
                    if(!is_mask){
                        textArea.append("<font color='black'>" + cpp_log.get_time() + str + "</font> ")
                        count_log()
                    }
                }
                function onQml_dlog(str) {
                    if(!is_mask){
                        textArea.append("<font color='blue'>" + cpp_log.get_time() + str + "</font> ")
                        count_log()
                    }
                }
                function onQml_elog(str) {
                    if(!is_mask){
                        textArea.append("<font color='red'>" + cpp_log.get_time() + str + "</font> ")
                        count_log()
                    }
                }
            }
        }
    }

    function count_log(){
        line_count++
        if(line_count >= max_lines){
            textArea.remove(0, line_index+1)
            line_count = max_lines-mark_lines
        }
        if(line_count <= mark_lines){
            line_index = textArea.length
        }
    }

    //最下面插入TReactangle属性
    Rectangle {
        id: mask_rect
        anchors.fill: parent
        visible: is_mask
        implicitWidth: 200
        implicitHeight: 200
        color: "#00000000"
        border.color: "lightgreen"
        border.width: 0

        MouseArea {
            anchors.fill: parent
            onClicked: mask_rect.parent.selected(mask_rect.parent)
        }
    }

    function select() {
        mask_rect.border.width = 4
    }

    function unselect() {
        mask_rect.border.width = 0
    }
}


