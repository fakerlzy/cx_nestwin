import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0
//import "../../Tools" as Tool

Rectangle {
    width: parent.width
    height: 40*dShowRatio_H
    visible: false

    // M 数据部分
    ListModel {
        id: layer_model
    }

    //代理界面部分
    Component {
        id: layer_delegate
        Rectangle {
            width: 35*dShowRatio_Min
            height: 35*dShowRatio_Min

            Rectangle {
                anchors.fill: parent
                anchors.margins: 5*dShowRatio_H
                radius: 3*dShowRatio_H
                color: layer_color
            }
            Text{
                anchors.centerIn: parent
//                anchors.fill: parent
//                anchors.margins: 5
//                anchors.horizontalCenter: parent.horizontalCenter
//                anchors.verticalCenter: parent.verticalCenter
                text: layer_num
                color: "#ffffff"
//                font.pixelSize: 16
                font.pointSize: 12
                font.family: localFont.name
            }

            MouseArea {
                anchors.fill: parent
                hoverEnabled: true
                onEntered: parent.color = "#9ac6ff"
                onExited: parent.color = "white"
                onClicked: select_color(index)
            }
        }
    }

    //总控件部分
    GridView {
        id: gridView
        anchors.fill: parent
        anchors.leftMargin: 10*dShowRatio_Min
        anchors.topMargin: 5*dShowRatio_Min
        model: layer_model
        delegate: layer_delegate
        cellWidth: 35*dShowRatio_Min
        cellHeight: 35*dShowRatio_Min
        focus: true
        visible: false
    }



//    Tool.LedState {
//        id:cardStd
//        x:567
//        y:7
//        width: 156
//        height: 30
//        tag: qsTr("终端")
//        isOpen: false
//        Component.onCompleted: {

//            var mstd = cpp_para.try_get_para("m_nConnectStd","0")

//            isOpen = mstd==="1"
//            if(isOpen){
//                tag = qsTr("终端已连接")
//                //reconnect.visible= false

//            }else{
//                tag = qsTr("终端未连接")
//                //reconnect.visible= true

//            }
//            //cpp_tool.send_cmd("JmcManage","OpenCard")
//        }
//    }

    JButton_Text{
        id:reconnect
        x:462
        y:7
        height: 30
        width: 102
        radius: 2
        btn_text: qsTr("联机")
        onClick: {
            cpp_tool.send_cmd("ComTcpClient","Qml##connect")
        }
    }

//    Tool.LedState {
//        id:cameraStd
//        x:729
//        y:7
//        width: 158
//        height: 30
//        tag: qsTr("相机")
//        isOpen: false
//        Component.onCompleted: {
//            var mstd = cpp_para.try_get_para("m_nCameraConnectStd","0")
//            isOpen = mstd==="1"
//            if(isOpen){
//                tag = qsTr("相机已连接")
//            }else{
//                tag = qsTr("相机未连接")
//            }
//            //询问相机是否连接，实际上是发送一条拍照指令
//            //cpp_tool.send_cmd("VisionFunc","cameraImage")
//        }

//    }

    JButton_Text {
        id:tPhoto
        x: 900
        y: 7
        width: 105
        height: 30
        btn_text: qsTr("拍照")
        radius:2
        onClick: {
            cpp_tool.send_cmd("VisionFunc","Qml#takephoto")
            cpp_tool.send_cmd("craftexpress","Qml##start_takephoto_progress##0##0.9##1")
            tPhoto.enabled = false
            tPhoto.bkcolor = "#cccccc"

        }

    }
    JButton_Text {
        id:tgetedge
        x: 900
        y: 5
        width: 85
        height: 30
        btn_text: qsTr("提边")
        radius:2
        visible: false
        onClick: {
            cpp_tool.send_cmd("VisionFunc","HalconDKJ#OpenGetEdgeWnd")
        }
    }

    JCheckBox{
        id:showcamera
        x:1000
        y:6
        width: 120
        height: 25
        tag: qsTr("显示背景")
        para_name: "m_nShowBkPhoto"

        onClick: {
            if(checked===true){
                cpp_tool.send_cmd("CadMgr2D","showtakephoto#1")
            }else{
                cpp_tool.send_cmd("CadMgr2D","showtakephoto#0")
            }
        }
        visible: false
    }

    JSlider_3 {
        id:transparency
        width: 163
        anchors.bottomMargin: -2
        anchors.topMargin: 3
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.left:tgetedge.right
        anchors.leftMargin: 37
        anchors.rightMargin: 50
        tag_width: 150
        tag: qsTr("背景透明度")
        para_name: "m_nImageTransparent"
        max_value: 255
        min_value: 0
        decimal:0
        ctrlColor: "#99c5ff"
        default_value:-1
        onMove: {
            cpp_tool.send_cmd("CadMgr2D","Qml#setTransparent##"+cur_value)
        }
    }

    JProgressBar{
        id:paraProgress
        x: 1460
        y:8
        height: 28
        anchors.leftMargin: 177
        anchors.left: transparency.right
       // anchors.right: mousepos.left
        anchors.rightMargin: 50
        width: 182
        value_color: "#0000dd"
        text_visible: true
        Connections {
            target: cpp_signal
            onUpdate_takephoto_trans_progress:{
                paraProgress.progress_value = value
                if(value===1.0){
                    tPhoto.enabled = true
                    tPhoto.bkcolor = "#99c5ff"
                }
                if(value>0.5){
                    paraProgress.text_color = "white"
                }
                else{
                    paraProgress.text_color = "black"
                }

            }
        }
    }


    Label {
        id: mousepos
        anchors.left: paraProgress.right
        //anchors.right: parent.right
        //anchors.rightMargin: 280
        width: 200
        height: 16
        text: "000.000,000.000"
        visible: false
        anchors.leftMargin: 34
        anchors.rightMargin: 0
        anchors.verticalCenterOffset: 3
        x:1720
        anchors.verticalCenter: parent.verticalCenter
//        font.pixelSize: 16
        font.pointSize: 12
    }


    Connections {
        target: cpp_signal
        onUpdata_cameraOpen_state:{//(isChecked)

            cameraStd.isOpen = bOpenStd
            if(cameraStd.isOpen){
                cameraStd.tag = qsTr("相机已连接")
            }else{
                cameraStd.tag = qsTr("相机未连接")
            }

        }
        onUpdata_cardOpen_state:{//(bOpenStd)
            cardStd.isOpen = bOpenStd
            if(cardStd.isOpen){
                cardStd.tag = qsTr("终端已连接")
                //reconnect.visible= false
            }else{
                cardStd.tag = qsTr("未连接")
                //reconnect.visible = true
            }
        }

    }
    Connections{
        target: cpp_main
        onShow_mousePoistion:{//(tlistPos)
            var pos
            pos = (tlistPos[0]/DATA_UNIT).toFixed(3)+","+(tlistPos[1]/DATA_UNIT).toFixed(3)
            mousepos.text = pos
        }
    }



    function initLayerInfo(){
        var nAllLayer = 12//cpp_para.get_para_by_name("软件参数_界面参数","图层数量","value")
        for(var i=0;i<nAllLayer;i++){
            var tindex = ""
            tindex += i
            var obj = {
                "layer_color": cpp_para.try_get_para("Color_"+tindex,"#000000"),
                "layer_num": i
            }
            layer_model.append(obj)
        }
    }


    function select_color(index){
        // 将父类的图标颜色变换一下
        var obj = layer_model.get(index)

        m_para.pen_color = obj["layer_color"]
        // 通知C++改变颜色
        cpp_tool.send_cmd("CadMgr2D","pen"+obj["layer_color"]+"#"+index);
    }

    Component.onCompleted: {
        initLayerInfo()
    }
}

/*##^##
Designer {
    D{i:0;formeditorZoom:1.25}
}
##^##*/
