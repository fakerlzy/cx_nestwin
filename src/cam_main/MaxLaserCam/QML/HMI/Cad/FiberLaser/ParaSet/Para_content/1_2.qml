import QtQuick 2.9
import QtQuick.Controls 2.2
import QtQuick.Dialogs 1.2
import JHQML 1.0
import "../Tool"

Page {
    property string appendfix: "0"
    property var viewwidth: 0
    width: parent.width
    height: parent.height
    property var item_width: 40
    property var nCtrlIndex: 0


    property var mindex:0
    //数据部分
    property var pen_color: [
        cpp_para.get_para("Color_0"),
        cpp_para.get_para("Color_1"),
        cpp_para.get_para("Color_2"),
        cpp_para.get_para("Color_3"),
        cpp_para.get_para("Color_4"),
        cpp_para.get_para("Color_5"),
        cpp_para.get_para("Color_6"),
        cpp_para.get_para("Color_7"),
        cpp_para.get_para("Color_8"),
        cpp_para.get_para("Color_9"),
        cpp_para.get_para("Color_10"),
        cpp_para.get_para("Color_11"),

        cpp_para.get_para("Color_12"),
        cpp_para.get_para("Color_13"),
        cpp_para.get_para("Color_14"),
        cpp_para.get_para("Color_15"),
        cpp_para.get_para("Color_16"),
        cpp_para.get_para("Color_17"),
        cpp_para.get_para("Color_18"),
        cpp_para.get_para("Color_19"),
        cpp_para.get_para("Color_20"),
        cpp_para.get_para("Color_21"),
        cpp_para.get_para("Color_22"),
        cpp_para.get_para("Color_23")
    ]



    ScrollView {
        x:0
        y:0
        anchors.margins: 3
        anchors.topMargin: 35
        height: 600
        anchors.rightMargin: 0
        contentHeight: 2000
        contentWidth: parent.width-6
        //visible: false
        clip: true

        ScrollBar.vertical:ScrollBar {
            anchors.right: parent.right
            anchors.rightMargin: 5
            height: parent.height
            width:20
            policy: ScrollBar.AlwaysOn
        }


        ListModel {
            id: tlayer_model
        }

        Component {
            id: pen_delegate
            Rectangle {
                id: clr_item
                x:0
                y:0
                width: 350
                height: 107
                color: "#00000000"
                JTitleLine{
                    x:8
                    y:8
                    width: 500
                    height: 30
                    title: colors_index+qsTr("号图层颜色")
                }
                JButton_Text
                {
                    id: clr_btn
                    x: 10
                    y: 56
                    width: item_width
                    height: item_width
                    btn_text: ""
                    radius: 0
                    border_width: 1
                    border_color: "black"
                    bkcolor: layer_colors
                    hover_color:layer_colors
                    onClick:
                    {
                        nCtrlIndex = colors_index
                        colorDialog.tColor = bkcolor
                        colorDialog.open()
                    }
                    Connections {
                        target: cpp_signal
                        onQml_fresh_parameter:{
                            clr_btn.color = layer_colors
                            clr_btn.bkcolor = layer_colors
                            clr_btn.hover_color = layer_colors
                        }
                    }
                }

                JInput_Autoset {
                    id:color_input
                    x: 76
                    y: 54
                    height: 40
                    width: 200
                    tag: index + qsTr("号图层色值")
                    textInput.text: layer_colors
                    para_name: "Color_"+colors_index
                    enabled: false

                }
            }
        }
        //总控件部分
        GridView {
            id: gridView
            anchors.fill: parent
            anchors.margins: 1
            model: tlayer_model
            delegate: pen_delegate
            cellWidth: 350
            cellHeight: 107
            focus: true
        }

        Component.onCompleted: {
            initLayer()
        }
    }

    TColorDialog{
        id:colorDialog
        x:10
        y:10
        width: 460
        height: 460
        rect_title:qsTr("选择颜色")
        visible: false
        onColorChange: {

            var obj = tlayer_model.get(nCtrlIndex)
            obj["layer_colors"] = colorDialog.tColor.toString()
            cpp_para.set_para("Color_"+nCtrlIndex,colorDialog.tColor.toString())
            cpp_tool.send_cmd("ProcessCad2D","Qml##qml_fresh")


        }

        Component.onCompleted: {
            hide()
        }
    }

    function initLayer(){
        for(var i=0;i<24;i++){   //原是 i<12
            var obj = {
                "colors_index": i,
                "layer_colors": cpp_para.get_para("Color_"+i)
            }
            tlayer_model.append(obj)
        }

    }
}
