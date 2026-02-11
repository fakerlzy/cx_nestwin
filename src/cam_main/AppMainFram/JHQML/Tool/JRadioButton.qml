import QtQuick 2.9
import QtQuick.Controls 2.2

Item {
    id: root
    // 通用属性
    property var ptype: "JRadioButton"
//    property var Index_old: "0"

    // 个性属性
    property var tag:""
    property var cell_width:  30*dShowRatio_Min
    property var cell_height: 30*dShowRatio_Min
    property var models: []
    property var sources: [""]
    property var value: ""
    property var tspace: 10*dShowRatio_W
    property string para_name: ""             //用于参数配置的名字
    property var text_size: 16*dShowRatio_Min
    property var tag_color: "black"
    property var para_value:0
    property var showinmage:false
    property var bk_color: "white"
    property var radio_border_color: "#9AC6FF"
    property var radio_sel_color: "#9AC6FF"
    property alias grid: grid

    signal click(var tIndex)

    Component {
        id: radioDelegate
        Rectangle{
            color: bk_color
            radius: 10*dShowRatio_H
            width: cell_width
            height: cell_height
            RadioButton {
                id:tradio
                x: 0
                y:0
                width: cell_height-tspace
                height: cell_height-tspace
                text: models[index]
                checked: grid.currentIndex == index
                indicator: Rectangle {
                    height: parent.height
                    width:  height
                    radius: height/2
                    x: 0
                    y: 0
                    border.width: 1*dShowRatio_W
                    border.color: radio_border_color
                    anchors.verticalCenter: parent.verticalCenter
                    color: "#00000000"
                    Rectangle {
                        height: parent.height-4*dShowRatio_H
                        width:  parent.width-4*dShowRatio_W
                        radius: parent.height-4*dShowRatio_H
                        x: 2*dShowRatio_W
                        border.width: 0
                        border.color: "#00000000"
                        anchors.verticalCenter: parent.verticalCenter
                        color: tradio.checked ? radio_sel_color:"#00000000"
                    }
                }
                font.pixelSize: text_size
                onClicked: {
                    tradio.forceActiveFocus() // 让输入框失去焦点
                    if(para_name!==""){
                        var CommType_Index = cpp_para.try_get_para(para_name,"0")
                        cpp_para.set_para(para_name,index)
                    }
                    update_ui(index)

                    click(index)
                }
            }
            Text {
                id: name
                anchors.left: tradio.right
                anchors.leftMargin: 10*dShowRatio_W
                anchors.top: tradio.top
                anchors.topMargin: 0
                verticalAlignment: Text.AlignTop
                text: models[index]
                font.pixelSize: text_size
                font.family: localFont.name
                color: tag_color

            }
            Image {
                id: icon
                width: 25*dShowRatio_W
                height: 25*dShowRatio_H
                fillMode: Image.PreserveAspectFit; //按比列填充，不会变形
                anchors.left: tradio.right
                anchors.leftMargin: 10*dShowRatio_W
                anchors.top: tradio.top
                Component.onCompleted: {
                    if(showinmage){
                        icon.source = sources[index]
                    }
                }

                visible: showinmage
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
        var nMax = grid.count
        if(nIndex>=(nMax-1)){
            nIndex = nMax -1
        }

        grid.currentIndex = nIndex
        value = nIndex
//        if(para_name==="m_nCommType")
//            cpp_para.set_para("m_nCommType",tIndex)
        //grid.children[nIndex].checked = true
    }

}
