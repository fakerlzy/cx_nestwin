import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Item {
    implicitWidth: 216*dShowRatio_W
    implicitHeight: 30*dShowRatio_H
    property int text_width: 85*dShowRatio_W

    property string para_name: ""  //参数名
    property string tag: ""
    property var cbox_model: ""
    property alias cbox: cbox

    // 私有变量,外界不要配置
    property bool isInited: false
    property string m_tag:   para_name+"_tag"
    property string m_model: para_name+"_value"
    property string m_index: para_name+"_index"

    signal indexChange
    signal activate

    Text {
        text: tag
//        font.pixelSize: 14
        font.pointSize: 10.5*dShowRatio_W
        font.family:localFont.name
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignRight
        width: text_width
        height: parent.height
    }

    ComboBox {
        id: cbox
        x: text_width+5*dShowRatio_W
        width: parent.width-x
        height: parent.height
        background: Rectangle{color: "#00000000"; border.color:"lightgray"}
//        font.pixelSize: 14
        font.pointSize: 10.5*dShowRatio_W
        font.family:localFont.name

        //wrapMode: Text.WordWrap
        model: cbox_model
        indicator: Image {
            x: cbox.width - width - cbox.rightPadding
            y: cbox.topPadding + (cbox.availableHeight - height) / 2
            width: 16*dShowRatio_W
            height: 16*dShowRatio_H
            source: "qrc:/Image/manage_bar/down.png"
        }
        delegate: ItemDelegate {
                    width: cbox.width-20*dShowRatio_W
//                    height: cbox.height
                    contentItem: Text {
                        text: modelData
                        color: "#787878"
                        font: cbox.font
                        elide: Text.ElideRight
                        verticalAlignment: Text.AlignVCenter

                        JColor_Icon { //修改
                            x:108*dShowRatio_W
                            y:-12*dShowRatio_H
                            width: 30*dShowRatio_W
                            height: 40*dShowRatio_H
                            icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/design/pen.png"
                            icon_normal_color: "#9ac6ff"
                            tips: qsTr("修改")
                            visible: false
                            onClick: {

                            }
                        }
                        JColor_Icon { //删除
                            x:148*dShowRatio_W
                            y:-12*dShowRatio_H
                            width: 30*dShowRatio_W
                            height: 40*dShowRatio_H
                            icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/design/delete.png"
                            icon_normal_color: "#9ac6ff"
                            tips: qsTr("删除")
                            visible: false
                            onClick: {

                            }
                        }



                    }
                    highlighted: cbox.highlightedIndex === index
                }
        popup: Popup {
                    y: cbox.height
                    width: cbox.width
                    implicitHeight: contentItem.implicitHeight + 6*dShowRatio_H

                    padding: 1
                    font:cbox.font

                    contentItem: ListView {
                        id:tlistview
                        clip: true
                        implicitHeight: contentHeight
                        model: cbox.popup.visible ? cbox.delegateModel : null
                        currentIndex: cbox.highlightedIndex
//                        MouseArea {
//                                     id: mouseArea
//                                     drag.target: tlistview
//                                     drag.minimumX: tlistview.width - width
//                                     drag.minimumY: tlistview.height - height
//                                     drag.maximumX: 0
//                                     drag.maximumY: 0
//                                     anchors.fill: tlistview
//                                 }
                        ScrollIndicator.vertical: ScrollIndicator {
                            width: 20*dShowRatio_W
                            //active:mouseArea.pressed
                        }
                    }
                    background: Rectangle {
                        border.color: "#B4C8DA"
                        radius: 4
                    }
                }

        currentIndex: 0
        onCurrentIndexChanged: {
        }
        onActivated: {
            if(isInited && para_name != ""){
//                tech_tool.set_tech_para(m_index, currentIndex)
                displayText = model[currentIndex]
                param_mge.set_local_para(para_name, displayText)
                activate()
            }
            isInited = true
        }
    }

    Component.onCompleted: {
        if(para_name != ""){
            cbox_model = param_mge.get_dest_dirs(para_name)

            var tname = param_mge.try_get_local_para(para_name,"")

            //文件目录不为空
            if(cbox_model.length!==0){
                if(tname===""){
                    tname=cbox_model[0]
                    param_mge.set_local_para(para_name,tname)
                    cbox.currentIndex = 0
                    cbox.displayText = tname
                }
                else{
                    var bInit = false
                    for(var i=0;i<cbox_model.length;i++){
                        if(tname===cbox_model[i]){
                            cbox.currentIndex = i
                            cbox.displayText = tname
                            bInit = true
                        }
                    }
                    //配置文件记录与文件目录不一致，则以第一个工艺库为准
                    if(bInit===false){
                        tname=cbox_model[0]
                        param_mge.set_local_para(para_name,tname)
                        cbox.currentIndex = 0
                        cbox.displayText = tname
                    }
                }
            }
            isInited = true
        }

    }

    function onUpdate_active(){

    }

    function onUpdate_all_para(){
        if(para_name != ""){
            cbox_model = param_mge.get_dest_dirs(para_name)

            var tname = param_mge.try_get_local_para(para_name,"")

            //文件目录不为空
            if(cbox_model.length!==0){
                if(tname===""){
                    tname=cbox_model[0]
                    param_mge.set_local_para(para_name,tname)
                    cbox.currentIndex = 0
                    cbox.displayText = tname
                }
                else{
                    var bInit = false
                    for(var i=0;i<cbox_model.length;i++){
                        if(tname===cbox_model[i]){
                            cbox.currentIndex = i
                            cbox.displayText = tname
                            bInit = true
                        }
                    }
                    //配置文件记录与文件目录不一致，则以第一个工艺库为准
                    if(bInit===false){
                        tname=cbox_model[0]
                        param_mge.set_local_para(para_name,tname)
                        cbox.currentIndex = 0
                        cbox.displayText = tname
                    }
                }
            }
            isInited = true
            activate()
        }
    }

    Connections {
        target: param_mge
        function onUpdate_para(tname, tvalue){
            if(tname===m_index && tvalue !== cbox.currentIndex){
                //cbox.currentIndex = tech_tool.get_tech_para(m_index)
            }
            else if(tname===m_model && tvalue !== cbox.model){
                //cbox_model = tech_tool.get_tech_para(m_model)
            }
        }
    }
}
