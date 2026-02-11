import QtQuick 2.9
import QtQuick.Controls 2.2

Item {

//    implicitWidth: 216
//    implicitHeight: 30
    property int text_width: 0

    property string para_name: ""  //参数名
    property string tag: ""
    property var cbox_model
    property alias cbox: cbox
    property var cbox_bg_color: "#00000000"
    // 私有变量,外界不要配置
    property bool isInited: false
    property string m_tag:   para_name+"_tag"
    property string m_model: para_name+"_value"
    property string m_index: para_name+"_index"

    signal indexChange
    signal activate

    Text {
        text: tag
        font.pixelSize: 14*dShowRatio_Min
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignRight
        width: text_width
        height: parent.height
    }

    ComboBox {
        id: cbox
        x: text_width
        width: parent.width-x
        height: parent.height
        background: Rectangle{color: cbox_bg_color; border.color:"lightgray"}
        font.pixelSize: 22*dShowRatio_Min

        model: cbox_model
        indicator: Image {
            x: cbox.width - width - cbox.rightPadding
            y: cbox.topPadding + (cbox.availableHeight - height) / 2
            width: 16*dShowRatio_W
            height: 16*dShowRatio_H
            source: "qrc:/Image/manage_bar/down.png"
        }
        delegate: ItemDelegate {
                    width: cbox.width-20
                    contentItem: Text {
                        text: modelData
                        color: "#787878"
                        font: cbox.font
                        elide: Text.ElideRight
                        verticalAlignment: Text.AlignVCenter




                    }
                    highlighted: cbox.highlightedIndex === index
                }
        popup: Popup {
                    id:tpopup
                    y: cbox.height
                    width: cbox.width
                    implicitHeight: contentItem.implicitHeight + 20*dShowRatio_H
                    padding: 4*dShowRatio_W

                    contentItem: ListView {
                        id:tlistview
                        clip: true
                        implicitHeight: contentHeight
                        model: cbox.popup.visible ? cbox.delegateModel : null
                        currentIndex: cbox.highlightedIndex
                        ScrollIndicator.vertical: ScrollIndicator {

                            width: 20*dShowRatio_W
                            //active:mouseArea.pressed
                        }


                    }

                    background: Rectangle {
                        border.color: "#B4C8DA"
                        radius: 4*dShowRatio_Min
                    }
                }

        currentIndex: 0
        onCurrentIndexChanged: {
        }
        onActivated: {
            if(isInited && para_name != ""){

                displayText = model[currentIndex]
                 cpp_para.set_para(para_name,currentIndex)
                activate()
            }
            isInited = true
        }
    }
    // 绑定更新参数的信号
    Connections {
        target: cpp_signal
        onQml_fresh_parameter:{
            if(para_name != ""){
                var selNo
                selNo = cpp_para.try_get_para(para_name,"0")
                cbox.currentIndex = parseInt(selNo)
                cbox.displayText = cbox_model[selNo]
            }
        }
    }
}
