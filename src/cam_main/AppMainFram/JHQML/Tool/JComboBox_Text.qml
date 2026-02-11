import QtQuick 2.8
import QtQuick.Controls 2.2
import QtGraphicalEffects 1.0

Item {
    implicitWidth: 200*dShowRatio_W
    implicitHeight: 30*dShowRatio_H

    property string tag: qsTr("参数名称")       //用于界面显示的中文提示
    property var text_width: width*0.45       //用于设置左侧文字的宽度

    property string para_name: ""             //用于参数配置的名字
    property string para_table:"General"
    property alias box: cbox                   //用于外界直接使用属性

    property var text_color: "black"
    property var border_color: "black"
    property var tag_size: 12
    property var value_size: 12


    signal index_change(var index)            //用于对外传输信号
    signal active()
    Text {
        width: text_width
        height: parent.height
        wrapMode: Text.WordWrap
        color: text_color
        font.pointSize: tag_size
        font.family:localFont.name
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignRight
        text: tag
    }

    ComboBox {
        id: cbox
        x: text_width+5
        width: parent.width-text_width-5
        height: parent.height
        font.pointSize: 10.5
        font.family:localFont.name
        background: Rectangle {color: "#00000000"; border.width: 1;border.color: border_color;}
        indicator:
            Image {
                id:image
                x: cbox.width - width - cbox.rightPadding
                //y: cbox.topPadding + (cbox.availableHeight - height) / 2
                anchors.right: parent.right
                anchors.rightMargin: 5
                width: parent.height-5
                height: parent.height-5
                source: "qrc:/JHQML/Image/down.png"

                }
            ColorOverlay {
                id: mask
                anchors.fill:       image
                source:             image
                color:               border_color
            }


        contentItem: Text {
            color: text_color
            text: cbox.displayText
            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignHCenter
            font.pointSize: value_size
            font.family:localFont.name

        }
        onActivated: {
            if(para_name != ""){
                cpp_para.set_para(para_name, currentIndex)
            }
            index_change(currentIndex)
            active()
            displayText = model[currentIndex]
        }

        Component.onCompleted: {
            if(para_name != ""){
                cbox.currentIndex = parseInt(cpp_para.try_get_para(para_name,"0"))
                index_change(cbox.currentIndex)
            }
        }
    }

    // 绑定更新参数的信号
    Connections {
        target: cpp_signal
        onQml_fresh_parameter:{
            if(para_name != ""){
                cbox.currentIndex = parseInt(cpp_para.try_get_para(para_name,"0"))
                cbox.displayText = cbox.model[box.currentIndex]
            }
        }
    }
}
