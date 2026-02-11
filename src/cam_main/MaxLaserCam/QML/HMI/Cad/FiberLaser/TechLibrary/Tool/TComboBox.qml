import QtQuick 2.2
import QtQuick.Controls 2.2
import JHQML 1.0

Item {
    id:tcontrol
    implicitWidth: 216*dShowRatio_W
    implicitHeight: 30*dShowRatio_H
    property int text_width: 85*dShowRatio_W

    property string para_name: ""  //参数名
    property string tag: ""
    property var cbox_model: ""
    property var cbox_width: parent.width//implicitWidth
    property alias cbox: cbox

    // 私有变量,外界不要配置
    property bool isInited: false
    property string m_tag:   para_name+"_tag"
    property string m_model: para_name+"_value"
    property string m_index: para_name+"_index"

    property color textColor: "white"          //文字颜色
     property color backgroundTheme: "white"
     property color backgroundColor: tcontrol.down
                                     ? Qt.darker(backgroundTheme)
                                     : tcontrol.hovered
                                       ? Qt.lighter(backgroundTheme)
                                       : backgroundTheme
     property color itemHighlightColor: Qt.darker(backgroundTheme)
     property color itemNormalColor: backgroundTheme
     property color indicatorColor: "white"     //勾选框颜色


    signal indexChange
    signal activate

    Text {
        text: tag
//        font.pixelSize: 16
        font.pointSize: 12*dShowRatio_Min
        font.family: localFont.name
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignRight
        color: textColor
        width: text_width
        height: parent.height
    }

    ComboBox {
        id: cbox
        x: text_width+5*dShowRatio_W
        width: parent.width-x//cbox_width-x
        height: parent.height
        background: Rectangle{color: "lightgray"; border.color:textColor}

        font.pointSize: 10.5
        font.family: localFont.name
        model: cbox_model

        indicator: Image {
            x: cbox.width - width - cbox.rightPadding
            y: cbox.topPadding + (cbox.availableHeight - height) / 2
            width: 16*dShowRatio_W
            height: 16*dShowRatio_H
            source: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/manage_bar/down.png"
        }
        delegate: ItemDelegate {
                    x:2
                    y:2
                    width: cbox_width-20*dShowRatio_W
//                    height: cbox.height
                    background: Rectangle{
                                //radius: control.radius
                                color: (cbox.highlightedIndex === index)
                                       ? tcontrol.itemHighlightColor
                                       : tcontrol.itemNormalColor
                                Rectangle{
                                    height: 1
                                    width: parent.width
                                    anchors.bottom: parent.bottom
                                    color: Qt.lighter(itemNormalColor)
                                }
                            }
                    contentItem: Text {
                        text: modelData
                        color: cbox.highlightedIndex === index? "white":"#787878"
                        font: cbox.font
                        verticalAlignment: Text.AlignVCenter
//                        horizontalAlignment: Text.AlignRight
                        elide: Text.ElideRight

                        JColor_Icon { //删除
                            x:parent.width-30*dShowRatio_W
                            y:-12*dShowRatio_H
                            width: 35*dShowRatio_W
                            height: 40*dShowRatio_H
                            icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/design/delete.png"
                            icon_normal_color: "#9ac6ff"
                            tips: qsTr("删除")
                            tips_pos: 2
                            onClick: {
                                cpp_para.set_para("m_strCurDelMaterial",modelData)
                                add_qml("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/TechLibrary/DeleteMaterial.qml",m_front)
                                cbox.popup.close()
                            }
                        }
                        JColor_Icon { //修改
                            x:parent.width-70*dShowRatio_W
                            y:-12*dShowRatio_H
                            width: 35*dShowRatio_W
                            height: 40*dShowRatio_H
                            icon_src: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/design/pen.png"
                            icon_normal_color: "#9ac6ff"
                            tips: qsTr("修改")
                            tips_pos: 1
                            onClick: {
                                //cpp_para.set_para("m_strCurModifyMaterial",modelData)
                                param_mge.set_local_para("m_strMaterialName",modelData)

                                cpp_para.set_para("textureName",modelData)

                                add_qml("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/TechLibrary/ModifyTexture.qml",m_front)
                                cbox.popup.close()

                            }
                        }



                    }
                    highlighted: cbox.highlightedIndex === index

                }
        popup: Popup {
                    id:tpopup
                    x:-text_width
                    y:cbox.height
                    width: cbox_width
                    //implicitHeight: contentItem.implicitHeight + 20
                    height: cbox.height*10+4*dShowRatio_H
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
//                        ScrollIndicator.vertical: ScrollIndicator {

//                            width: 20
//                            //active:mouseArea.pressed
//                        }
                        ScrollBar.vertical:ScrollBar {
                            width:20*dShowRatio_W
                            policy: ScrollBar.AlwaysOn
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
                        if(i===0){
                            cbox_width = cbox.displayText.length*14.5*dShowRatio_W+80*dShowRatio_W
                        }else{
                            var newWidth = cbox.displayText.length*14.5*dShowRatio_W+80*dShowRatio_W
                            cbox_width = cbox_width>newWidth? cbox_width:newWidth
                        }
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
//        function onUpdate_para(tname, tvalue){
//            if(tname===m_index && tvalue !== cbox.currentIndex){
//                //cbox.currentIndex = tech_tool.get_tech_para(m_index)
//            }
//            else if(tname===m_model && tvalue !== cbox.model){
//                //cbox_model = tech_tool.get_tech_para(m_model)
//            }
//        }
        onUpdate_paralist:{
            onUpdate_all_para()
        }
    }
}

/*##^##
Designer {
    D{i:0;autoSize:true;height:480;width:640}
}
##^##*/
