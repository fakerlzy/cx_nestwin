import QtQuick 2.8
import QtQuick.Controls 2.2
import JHQML 1.0

 ScrollView {
    id: scrollView
//    implicitWidth: 300
//    implicitHeight: 300

    property int max_lines:  1000
    property int mark_lines: max_lines*0.51

    property int line_index: 0
    property int line_count: 0
    property int show_text: 0 //值为1时表示需要把串口16进制数据以文本显示

    property var fontsize:10.5
    property alias textArea: ttextArea

    TextEdit {  //TextArea
        id: ttextArea
        anchors.fill: parent
        font.pointSize: fontsize*dShowRatio_Min
        font.family: localFont.name
        textFormat: TextEdit.RichText
         wrapMode: Text.WordWrap
        color: "white"
        clip: true

        Connections {
            target: cpp_signal
            onQml_serial_recv:{//显示16进制接收数据
                if(show_text===0){
                    ttextArea.append("<font color='black'>" + cpp_log.get_time() + str + "</font> ")
                    count_log()
                }
            }
            onQml_serial_recv_text:{//显示文本接收数据
                if(show_text===1){
//                    var newStr = "0"+str+"0"
                    ttextArea.append("<font color='black'>" + cpp_log.get_time() + str + "</font> ")
//                    ttextArea.text=str
                    count_log()
                }
            }
            // grbl
            onQml_serial_recv_grbl:
            {
                if (show_text === 2)
                {
                    ttextArea.append("<font color='black'>" + cpp_log.get_time() + ": " + str + "</font> ")
                    count_log()
                }

            }
        }
    }

    function count_log(){
        line_count++
        if(line_count >= max_lines){
            ttextArea.remove(0, line_index+1)
            line_count = max_lines-mark_lines
        }
        if(line_count <= mark_lines){
            line_index = ttextArea.length
        }
    }
}
