import QtQuick 2.9
import QtQuick.Controls 2.2

Item {
    id: root
    // 通用属性
    property var ptype: "JRadioButton"
//    property var Index_old: "0"

    // 个性属性
    property var cell_width:  30*dShowRatio_Min
    property var cell_height: 30*dShowRatio_Min
    property var models: []
    property var sources: [""]
    property var value: ""
    property var tspace: 10*dShowRatio_Min
    property string para_name: ""             //用于参数配置的名字
    property var text_size: 16
    property var tag_color: "black"

    Component {
        id: radioDelegate
        Rectangle{
            color: "white"
            radius: 10*dShowRatio_Min
            width: cell_width
            height: cell_height
            RadioButton {
                id:tradio
                x: 0
                y:0
                width: cell_height
                height: cell_height
                text: models[index]
                checked: grid.currentIndex == index
                indicator: Rectangle {
                    height: parent.height
                    width:  height
                    radius: height
                    x: 0
                    y: 0
                    border.width: 1
                    border.color: "#9AC6FF"
                    anchors.verticalCenter: parent.verticalCenter
                    color: "#00000000"
                    Rectangle {
                        height: parent.height-4
                        width:  parent.width-4
                        radius: parent.height-4
                        x: 2
                        border.width: 0
                        border.color: "#00000000"
                        anchors.verticalCenter: parent.verticalCenter
                        color: tradio.checked ? "#9AC6FF":"#00000000"
                    }
                }
//                font.pixelSize: text_size
                font.pointSize: text_size*0.75
                onClicked: {
                    var CommType_Index = cpp_para.try_get_para("m_nCommType","0")
//                    var CommType_Index = cpp_para.try_get_para("Radiobtn_CommType_Index","0")
                    cpp_para.set_para(para_name,index)
                    update_ui(index)
                    //0718
                    if(CommType_Index !== index && para_name==="m_nCommType"){ //切换联机模式，执行一次联网
                        cpp_para.set_para("m_nCommType",index)
                        cpp_tool.send_cmd("ComTcpClient","Qml##connect")
                    }
                }
            }
            Text {
                id: name
                anchors.left: tradio.right
                anchors.leftMargin: 10*dShowRatio_W
                anchors.top: tradio.top
                text: models[index]
//                font.pixelSize: text_size
                font.pointSize: text_size*0.75
                font.family: localFont.name
                color: tag_color

            }
            Image {
                id: icon
                width: 25*dShowRatio_Min
                height: 25*dShowRatio_Min
                fillMode: Image.PreserveAspectFit; //按比列填充，不会变形
                anchors.left: tradio.right
                anchors.leftMargin: 10*dShowRatio_Min
                anchors.top: tradio.top
                source: sources[index]  //右上角联网图标显示
            }

        }

    }

    GridView {
        id: grid
        width: parent.width
        height: parent.height
        cellWidth: cell_width
        cellHeight: cell_height
        delegate: radioDelegate
        model: models
    }

    Connections {
        target: cpp_signal

    }

    Component.onCompleted: {
        // 如果没绑定数据库则放弃
        // 初始化控件
        var tIndex = cpp_para.try_get_para(para_name,"0")
        update_ui(tIndex)

    }

    function update_ui(tIndex){
        var nIndex = parseInt(tIndex)
        grid.currentIndex = nIndex
        if(para_name==="m_nCommType"){
            cpp_para.set_para("m_nCommType",tIndex)
        }

        //grid.children[nIndex].checked = true
    }

}
