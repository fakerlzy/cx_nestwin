import QtQuick.Window 2.2
import QtQuick 2.9
import QtQuick.Controls 2.2
//import StandardQml 1.0

Window {
    width: 430
    height: m_root.height
    x: 100
    y: 100
    visible: m_para.isShowDebugWindow
    title: "调试窗口"

    // 控制按钮部分
    Flow {
        anchors.fill: parent
        anchors.bottomMargin: 200
        spacing: 10

        Button {
            text: "导入jht"
            //onClicked: cpp_tool.send_cmd("Communicate", "zdyz#test")
            onClicked: {
                cpp_tool.send_cmd("OneLaser","readjthlog")
            }
        }
        Button{
            text: "刷新图片"
            onClicked: refresh_img()
        }
        Button{
            text:"生成点胶数据"
            onClicked: {
                cpp_tool.send_cmd("OneGlue","creatJht")
            }
        }

        Button{
            text: "拍照"
            onClicked: cpp_tool.send_cmd("FileTransfer", "campic")
        }
    }


    // 日志窗口部分
    Rectangle {
        id:textshow
        x: 5
        y: 45
        width: parent.width-10
        height: parent.height-y-205
        border.width: 1

//        JLogBox {
//            max_lines: 30000
//            anchors.fill: parent
//            textArea.selectByMouse: true
//        }
    }
    Image {
        id: showImg
        x:5
        y:parent.height-200
        width: parent.width
        height: 200
        fillMode: Image.PreserveAspectFit
        //source: "image://cppimg/thumbnail"
    }

    // 刷新图片
    function refresh_img(){
        showImg.source = "image://cppimg/thumbnail"+Math.random()
    }

    // 清空显示
    function clear_img(){
        showImg.source = ""
    }
}
