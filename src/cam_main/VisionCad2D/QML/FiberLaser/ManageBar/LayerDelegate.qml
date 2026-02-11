import QtQuick 2.8
import QtGraphicalEffects 1.0
import QtQuick.Controls 2.2
import JHQML 1.0

Component {
    id: layerDelegate

    Rectangle {
        property var colorR: 55
        property var colorG: 55
        property var colorB: 55
        property var bkColor: Qt.rgba(colorR/255, colorG/255, colorB/255, 1)
        width: 220*dShowRatio_W
        height: 70*dShowRatio_H
        color: isSelect ? "lightsteelblue" : bkColor
        property var techIndex:0
        property var delegateIndex:0
        property var drawIndex:mdrawIndex

        Component.onCompleted: {
            delegateIndex = index
        }

        MouseArea {
            anchors.fill: parent
            onPressed: {
                list_view.currentIndex = index
                drawIndex = index
                if(isCtrlKey){
                    var obj = m_para.layer_items.get(index)
                    obj["isSelect"] = !obj["isSelect"]
                    // 通知CPP选中结构
                    show_select()
                }
                else if(isShiftKey){
                    for(var i=index; i>=0; i--) {
                        if(m_para.layer_items.get(i)["isSelect"]){
                            break;
                        }
                        m_para.layer_items.get(i)["isSelect"] = true
                    }
                    // 通知CPP选中结构
                    show_select()

                }
                else {//只选单个
                    unselect_all()
                    m_para.layer_items.get(index)["isSelect"] = true
                    //cad_tool.layer_select_by_qml([index])
                    cpp_tool.send_cmd("VisionCad2D","Qml##layer_select_by_qml##"+index)
                }

            }

            onDoubleClicked: {
                if(true){
//                    //写全局配置参数，设置当前工艺类型
//                    drawIndex = index
//                    cpp_tool.send_cmd("TechLib","setcurTech#"+techIndex)
//                    cpp_tool.send_cmd("CadMgr2D","sendLayerInfoToQml")

                    // 弹出工艺设置弹窗
                    add_qml("qrc:/TechLibrary/TechLibrary.qml", m_front, {"cur_index": index})
                }
            }
        }

        // 序号
        Text {
            x: 72*dShowRatio_W
            y: 42*dShowRatio_H
            width: 50*dShowRatio_W
            height: 24*dShowRatio_H
//            font.pixelSize: 15
            font.pointSize: 11*dShowRatio_Min
            font.family: localFont.name
            Component.onCompleted: {
                text = qsTr("排序号")
            }
            visible: false
        }
        Rectangle{
            x: 11*dShowRatio_W
            y: 24*dShowRatio_H
            width: 40*dShowRatio_W
            height: 20*dShowRatio_H
            color: bkColor
            radius: 2*dShowRatio_W
            border.color: bkColor
            border.width: 1
            Text {

                anchors.fill: parent
                text: index
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                //selectByMouse: true
                color: "white"


//                font.pixelSize: 18
                font.pointSize: 13.5*dShowRatio_H
                font.family: localFont.name
                enabled: false
                onFocusChanged: {
                    if(focus){

                    }
                    else {

                    }
                }



            }
        }
        // 图片
        Image {
            id:color_pic
            x:0
            y:5*dShowRatio_H
            width: 10*dShowRatio_W
            height: 60*dShowRatio_H
            source: "qrc:/VisionCad2D/FiberLaser/Image/manage_bar/layer_icon.png"
        }
        ColorOverlay {
            anchors.fill: color_pic
            source:       color_pic
            color:        mcolor
        }
        Image {
            id: l_pic
            x: 52*dShowRatio_W
//            y: 5
            anchors.verticalCenter: parent.verticalCenter
            width: 50*dShowRatio_W
            height: 50*dShowRatio_H
            fillMode: Image.PreserveAspectFit
            Component.onCompleted: {
//                var obj = m_para.layer_items.get(index)
//                source = "image://cppimg/"+index +"#"+ Math.random()
                //source = "image://cppimg/none"
            }
            visible: false
        }
        ColorOverlay {
            anchors.fill: l_pic
            source:       l_pic
            color:        mcolor
            visible: false
        }
        Rectangle{
            x:52
            anchors.verticalCenter: parent.verticalCenter
            width: 50*dShowRatio_W
            height: 50*dShowRatio_H
            color: mcolor
        }

        // 文字（切割/雕刻）
        Item {
            id: element
            x: l_pic.x+l_pic.width+2
            y: 0
            width: 90*dShowRatio_W
            height: 35*dShowRatio_H
            visible: false
            //anchors.verticalCenter: parent.verticalCenter
            property var techName:[]
            property var curTech
            property int nIndex
            ComboBox {
                id:techCombo
                x: 2*dShowRatio_W
                y: 5*dShowRatio_H
                width: parent.width-x
                height: parent.height
                opacity: 1
//              font.pixelSize: 16
                font.pointSize: 12*dShowRatio_Min
                font.family: localFont.name
                displayText: "LaserCut"
                model: [qsTr("切割"), qsTr("雕刻")]
                background: Rectangle{color: "#00000000";border.width: 1;border.color: "#00000000"}
                //enabled: m_para.m_CadPageType==="设计"
                indicator: Image {
                    x: techCombo.width - width //- techCombo.rightPadding
                    y: techCombo.topPadding + (techCombo.availableHeight - height) / 2
                    width: 16*dShowRatio_W
                    height: 18*dShowRatio_H
                    source: "qrc:/VisionCad2D/FiberLaser/Image/manage_bar/down.png"
                }

                Component.onCompleted: {
                    var obj = m_para.layer_items.get(delegateIndex)
                    displayText = obj["mtechname"]
                    currentIndex = obj["techIndex"]
                    //设置选择工艺类型显示的内容
                    //var tName = tech_tool.get_tech_para("tech_value")
//                    for(var i=0;i<tName.length;i++){
//                        if(obj["mtechname"]===tName[i]){
//                            currentIndex=i
//                            displayText = tName[i]
//                            techIndex=i
//                        }
//                    }
                    if(displayText===""){
                        currentIndex = 0
                        displayText = "LaserCut"
                        techIndex =0
                    }
                    techIndex = currentIndex

//                    cpp_tool.send_cmd("CadMgr2D","settechname#"+(drawIndex)+"#"+displayText)
//                    cpp_tool.send_cmd("TechLib","setcurTech#"+(techIndex)+"#"+displayText)

                }
                onActivated:  {
                    unselect_all()
                    m_para.layer_items.get(delegateIndex)["isSelect"] = true
                    cad_tool.layer_select_by_qml([delegateIndex])

                    techIndex = currentIndex
                    var techValue = model[techIndex]
                    displayText = techValue
                    var tVisible=0
                    if(tlayer_visible.checked===false){//按钮未被按下 说明图层可见
                        tVisible=1
                    }

                    cad_tool.layer_setTechName(delegateIndex,techIndex,tVisible)

//                    cpp_tool.send_cmd("CadMgr2D","settechname#"+(drawIndex)+"#"+techValue)
//                    cpp_tool.send_cmd("TechLib","setcurTech#"+(techIndex)+"#"+displayText)
//                    cpp_tool.send_cmd("CadMgr2D","updateLayerDelegate")

                }
                Connections{
                    target: cpp_signal

                }
            }

//            Text {
//                id:curtechtext
//                x: 5
//                y: 0
//                width: 80
//                height: 30
//                //font.pixelSize: 16
//            font.pointSize: 12
//                //verticalAlignment: Text.AlignVCenter
//                //horizontalAlignment: Text.AlignHCenter
//                text: qsTr(curTech)
//            }

//            Image {
//                x: 80
//                width: 10
//                height: 10
//                source: "qrc:/Image/manage_bar/down.png"
//                anchors.verticalCenter: parent.verticalCenter
//            }

//            MouseArea {
//                anchors.fill: parent
//                onClicked: {
//                    nIndex = nIndex +1
//                    nIndex = nIndex%2

//                    curtechtext.text = techName[nIndex]
//                }
//            }
//            Component.onCompleted: {
//                techName = tech_tool.get_tech_para("tech_value")
//                nIndex= 0
//                curTech =techName[nIndex]
//                curtechtext.text = qsTr(curTech)
//            }

        }

        JCheckBox {
            id: fillck
            x: 110*dShowRatio_W
            y: 40*dShowRatio_H
            width: 75*dShowRatio_W
            height: 20*dShowRatio_H
            tag: qsTr("填充")
            enabled: true
            visible: false
            onClick: {

                list_view.currentIndex = index
                var obj = m_para.layer_items.get(index)
                drawIndex = index
                if(isCtrlKey){
                    obj["isSelect"] = !obj["isSelect"]
                    // 通知CPP选中结构
                    show_select()
                }
                else if(isShiftKey){
                    for(var i=index; i>=0; i--) {
                        if(m_para.layer_items.get(i)["isSelect"]){
                            break;
                        }
                        m_para.layer_items.get(i)["isSelect"] = true
                    }
                    // 通知CPP选中结构
                    show_select()
                }
                else {//只选单个
                    unselect_all()
                    m_para.layer_items.get(index)["isSelect"] = true
                    cad_tool.curve_select_by_qml([index])
                }



                var strTech = obj["mtechname"]
                if(check_box.checked&&(strTech==="Engraving")){
                    cpp_tool.send_cmd("CadMgr2D","setfillstd#1")
                }else{
                    cpp_tool.send_cmd("CadMgr2D","setfillstd#0")
                }
            }
            Component.onCompleted: {
                var obj = m_para.layer_items.get(index)
                var nFillstd = obj["mfillstd"]
                if(nFillstd===1){
                    check_box.checked = true
                }
                else{
                    check_box.checked = false
                }
                var strTech = obj["mtechname"]
                var strDrawType = obj["drawtype"]
                if(strTech==="Engraving" && (strDrawType === 3||strDrawType === 6||strDrawType === 4)){
                    visible = true
                }else{
                    visible = false
                }
            }

        }


        JColor_Icon {
            id:tlayer_visible
            x:120*dShowRatio_W
            y:38*dShowRatio_H
            width: 30*dShowRatio_W
            height: 24*dShowRatio_H
            checkable: true
            icon_src: "qrc:/VisionCad2D/FiberLaser/Image/manage_bar/eye.png"
            icon_checked_src: "qrc:/JHQML/Image/none.png"
            //icon_normal_color: "#000000"
            icon_checked_color: "gray"
            tips: qsTr("隐藏")
            offset: 0
            tips_pos: 0
            Component.onCompleted: {
                var obj = m_para.layer_items.get(index)
                icon_normal_color = obj["mcolor"]
                var tVisible = obj["isVisible"]
                if(tVisible===0){
                    tlayer_visible.checked = true
                }
                else{
                    tlayer_visible.checked = false
                }
            }
            onClick: {

                var tVisible = 1
                if(checked===true){
                    tVisible=0
                }

                //cad_tool.layer_setTechName(delegateIndex,techIndex,tVisible)
                cpp_main.send_cmd("VisionCad2D","Qml##set_tech_state##"+delegateIndex+"##"+techIndex+"##"+tVisible)
//                if(m_para.m_CadPageType==="加工"){
//                    cpp_main.send_cmd("preview_cad_2d","Qml##update")
//                }

            }
        }

        // 层的图标
        Text {
            x:5*dShowRatio_W
            y:70*dShowRatio_H
            width: 40*dShowRatio_W
            height: 24*dShowRatio_H
//            font.pixelSize: 13
            font.pointSize: 9.5*dShowRatio_Min
            font.family: localFont.name
            Component.onCompleted: {
                text = qsTr("图层号")
            }
            visible: false
        }
        Text {
            x:52*dShowRatio_W
            y:67*dShowRatio_H
            width: 30*dShowRatio_W
            height: 24*dShowRatio_H
//            font.pixelSize: 18
            font.pointSize: 13.5*dShowRatio_Min
            font.family: localFont.name
            Component.onCompleted: {
                var obj = m_para.layer_items.get(index)
                text = obj["mlayer"]
            }
            visible: false
        }
        Image {
            id:layer_pic
            x:47*dShowRatio_W
            y:62*dShowRatio_H
            width: 30*dShowRatio_W
            height: 24*dShowRatio_H
            source: "qrc:/VisionCad2D/FiberLaser/Image/manage_bar/layer.png"
            visible: false
        }
        ColorOverlay {
            anchors.fill: layer_pic
            source:       layer_pic
            color:        mcolor
            visible: false
        }

//        JColor_Icon {
//            x:148*dShowRatio_W
//            y:65*dShowRatio_H
//            width: 20*dShowRatio_W
//            height: 20*dShowRatio_H
//            icon_src: "qrc:/VisionCad2D/FiberLaser/Image/manage_bar/排序向上.png"
//            icon_normal_color: "#000000"
//            tips: qsTr("排序上移")
//            offset: 0
//            visible: false
//        }
//        JColor_Icon {
//            x:170*dShowRatio_W
//            y:65*dShowRatio_H
//            width: 20*dShowRatio_W
//            height: 20*dShowRatio_H
//            icon_src: "qrc:/VisionCad2D/FiberLaser/Image/manage_bar/排序向下.png"
//            icon_normal_color: "#000000"
//            tips: qsTr("排序下移")
//            offset: 0
//            visible: false
//        }

        // 底部分割线
        Rectangle {
            x: 5*dShowRatio_W
            width: parent.width-10*dShowRatio_W
            height: 1
            anchors.bottom: parent.bottom
            color: "gray"
        }
    }
}


/*##^##
Designer {
    D{i:10;anchors_x:2}
}
##^##*/
