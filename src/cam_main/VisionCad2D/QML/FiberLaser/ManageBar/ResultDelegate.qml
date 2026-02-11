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
        width: parent.width
        height: 90
        color: bSelect ? "lightsteelblue" : bkColor
        property var techIndex:0
        property var delegateIndex:0
        property var drawIndex:nResultIndex

        Component.onCompleted: {
            delegateIndex = index
        }

        MouseArea {
            anchors.fill: parent
            onPressed: {
                list_view.currentIndex = index
                drawIndex = index
                if(isCtrlKey){

                }
                else if(isShiftKey){


                }
                else {//只选单个

                }

            }

            onDoubleClicked: {
                cpp_tool.send_cmd("NestCad2D","Qml##nest_result##show##"+index)
            }
        }

        Rectangle{
            x: 16
            y: 10
            width: 40
            height: 20
            color: parent.color
            radius: 2
            border.color: parent.color
            border.width: 1
            Text {

                anchors.fill: parent
                text: nResultIndex
                anchors.rightMargin: 8
                anchors.bottomMargin: 0
                anchors.leftMargin: 0
                anchors.topMargin: 0
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                //selectByMouse: true
                color: "white"


//                font.pixelSize: 18
                font.pointSize: 13.5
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
            y:6
            width: 10
            height: 80
            source: "qrc:/NestCad2D/FiberLaser/Image/manage_bar/layer_icon.png"
        }
        ColorOverlay {
            anchors.fill: color_pic
            source:       color_pic
            color:        "white"
            anchors.bottomMargin: 0
        }
        Image {
            id: l_pic
            x: 62
//            y: 5
            anchors.verticalCenter: parent.verticalCenter
            width: 60
            height: 60
            anchors.verticalCenterOffset: -12
            fillMode: Image.PreserveAspectFit
            Component.onCompleted: {
                var obj = m_para.result_items.get(index)
                source = "image://nestcad_nest_img/"+"result_lib##"+index +"##"+ Math.random()
                //source = "image://cppimg/none"
            }
        }


        CamButton_Check
        {
            id:btnSel
            x: 20
            y: 36
            width: 20
            height: 20
            bChecked: bSelect?1:0
            strText: ""
            colorNormal: bSelect ? "lightsteelblue" : bkColor
            nContainsMouse: 0
            onBtnClicked: {
                var obj = m_para.result_items.get(index)
                if(obj["bSelect"]){
                    obj["bSelect"] = false
                }
                else{
                    obj["bSelect"] = true
                }
                var nValue = obj["bSelect"]?1:0
                cpp_tool.send_cmd("NestCad2D","Qml##nesting##set_result_select_std##"+nResultIndex+"##"+nValue)
            }
        }



        CamEdit_NumLine
        {
            id:edit_name
            x:128
            y:1
            width: 115
            height: 22
            tfontsize: 10
            colorNormal: bSelect ? "lightsteelblue" : bkColor
            tag_width: 35
            enable_input_lmt: 0
            strDescribe: qsTr("名称")
            Component.onCompleted: {
                var obj = m_para.result_items.get(index)
                var strName = obj["strResultName"]
                edit_name.input.text = strName
            }
            onEdit_finished: {
                var nValue = edit_name.input.text
                var obj = m_para.result_items.get(index)
                obj["strResultName"] = nValue
                cpp_tool.send_cmd("NestCad2D","Qml##nesting##set_result_name##"+nResultIndex+"##"+nValue)
            }

        }
        CamEdit_NumLine
        {
            id:edit_total
            x:128
            y:25
            width: 115
            height: 22
            tfontsize: 10
            tag_width: 35
            colorNormal: bSelect ? "lightsteelblue" : bkColor
            enable_input_lmt: 0
            strDescribe: qsTr("次数")
            Component.onCompleted: {
                var obj = m_para.result_items.get(index)
                var nValue = obj["nNestExportTimes"]
                edit_total.input.text = nValue
            }
            onEdit_finished: {
                var nValue = parseInt(edit_total.input.text)
                var obj = m_para.result_items.get(index)
                obj["nNestExportTimes"] = nValue
                cpp_tool.send_cmd("NestCad2D","Qml##nesting##set_result_export_times##"+nResultIndex+"##"+nValue)
            }
        }
        CamEdit_NumLine
        {
            id:edit_remain
            x:128
            y:49
            width: 115
            height: 22
            tfontsize: 10
            tag_width: 35
            colorNormal: bSelect ? "lightsteelblue" : bkColor
            enable_input_lmt: 0
            strDescribe: qsTr("余量")
            visible: false
            Component.onCompleted: {
                var obj = m_para.result_items.get(index)
                var nValue = obj["nNestRemainNum"]
                edit_remain.input.text = nValue
            }
            onEdit_finished: {
                var obj = m_para.result_items.get(index)
                var nTotalValue = parseInt(obj["nNestTotalNum"])
                var nRemainValue = parseInt(edit_remain.input.text)
                if(nRemainValue>nTotalValue){
                    nRemainValue = nTotalValue
                    edit_remain.input.text = nRemainValue
                    obj["nNestRemainNum"] = nRemainValue
                }

                cpp_tool.send_cmd("NestCad2D","Qml##nesting##set_result_remain_num##"+nResultIndex+"##"+nRemainValue)

            }
        }

        Text {
            x:16
            y:66
            width: 84
            height: 24
            font.pointSize: 10
            font.family: localFont.name
            color: "white"
            Component.onCompleted: {
                var obj = m_para.result_items.get(index)
                text = obj["strSize"] + " mm"
            }
        }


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


