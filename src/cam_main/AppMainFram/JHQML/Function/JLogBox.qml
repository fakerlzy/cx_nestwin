import QtQuick 2.8
import QtQuick.Controls 2.2
import JHQML 1.0

ScrollView {
    id: scrollView
    implicitWidth: 300
    implicitHeight: 300

    property int max_lines:  1000
    property int mark_lines: max_lines*0.51

    property int line_index: 0
    property int line_count: 0

    property alias textArea: textArea

    TextArea {
        id: textArea
        anchors.fill: parent
        textFormat: TextEdit.RichText
        color: "black"

        Connections {
            target: cpp_para
            onQml_vlog:{
                textArea.append("<font color='black'>" + cpp_para.get_time_z() + str + "</font> ")
                count_log()
            }
            onQml_dlog:{
                textArea.append("<font color='blue'>" + cpp_para.get_time_z() + str + "</font> ")
                count_log()
            }
            onQml_elog:{
                textArea.append("<font color='red'>" + cpp_para.get_time_z() + str + "</font> ")
                count_log()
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
}
