import QtQuick 2.8
import QtQuick.Controls 2.2
import JHQML 1.0
import "./Tool"

JWidget {
    id: rect
    title_text: qsTr("修改参数")
    width: 450*dShowRatio_W
    height: 730*dShowRatio_H

    property alias textInput: textInput

    property var m_nUseLayerSelfParam :""
    property var curtextureName
    Component.onCompleted: {

        m_nUseLayerSelfParam = param_mge.try_get_ini_para("m_nUseLayerSelfParam","0")
        if(m_nUseLayerSelfParam==="1"){//启用不同颜色可设置不同参数
            initLayerInfo()
        }
        curtextureName = input_para["textureName"]
        if(curtextureName!==""){
            title_text = qsTr("修改参数")
        }
    }


    Text {
        x:20*dShowRatio_W
        y:50*dShowRatio_H
        width: 90*dShowRatio_W
        height: 30*dShowRatio_H
        wrapMode: Text.WordWrap
        color: "black"
//        font.pixelSize: 16
        font.pointSize: 12*dShowRatio_Min
        font.family:localFont.name
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignRight
        text: qsTr("材质名称:")
    }
    Rectangle{
        x: 120*dShowRatio_W
        y:50*dShowRatio_H
        width: 200*dShowRatio_W
        height: 30*dShowRatio_H
        color: Qt.rgba(1.0,1.0,1.0,0.1)
        radius: 4*dShowRatio_Min
        border.color: "gray"
        border.width: 1

        TextInput{
            id: textInput
            clip: true
            anchors.fill: parent
            selectionColor: "#808000"
            selectByMouse: true
            color: "gray"
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
//            font.pixelSize: parent.height-12
            font.pointSize: (parent.height-14*dShowRatio_Min)*0.75
            font.family:localFont.name
            Component.onCompleted: {
                    //text = cpp_para.get_para("m_strCurModifyMaterial")
//               text = param_mge.get_local_para("m_strMaterialName")
                 text=cpp_para.get_para("textureName")
                    enabled = false
            }

        }
    }



    JButton_Text {
        x: 337*dShowRatio_W
        y: 48*dShowRatio_H
        width: 80*dShowRatio_W
        height: 30*dShowRatio_H
        radius: 0
        btn_text: qsTr("确认")
        font_pSize: 14*dShowRatio_Min
        onButtonUp:{
            if(curtextureName===""){//字符为空表示新增材质
                var strName =""
                strName = textInput.text + thicknum.text
                if(strName!==""){
//                    cpp_tool.send_cmd("TechLib","modify_texture#"+strName+"mm")
                    cpp_tool.send_cmd("param_mge","Qml##modify_texture##"+strName+" mm")
                }
            }
            else{//不为空表示修改材质参数
                var strModify =""
                strModify = textInput.text
                if(strModify!==""){
//                    cpp_tool.send_cmd("TechLib","modify_texture#"+strModify)
                    cpp_tool.send_cmd("param_mge","Qml##modify_texture##"+strModify)
                }
            }
            rect.destroy()
        }
    }

    Flow {
        id:tflow
        x:94*dShowRatio_W
        y:86*dShowRatio_H
        width: 300*dShowRatio_W
        height: 628*dShowRatio_H
        anchors.topMargin: 20*dShowRatio_H
        spacing: 0

        JTitleLine{
            title:qsTr("切割参数")
            width: parent.width
            height: 40*dShowRatio_H
        }

        // 功率
        JSlider_layer_modify {
            width: parent.width
            tag: qsTr("功率")
            para_name: "m_nCutLaserPower"
            max_value: Number(param_mge.try_get_ini_para("m_dCutMaxPower","100"))
            decimal:0
            tech_name:"LaserCut"
            //ctrlColor: "#ed99ff"
            //disablefresh:1
            default_value:curtextureName===""?20:-1
            onMove: {
                cpp_tool.send_cmd("CadMgr2D","write_layer_ini")
            }
        }

        // 速度
        JSlider_layer_modify {
            width: parent.width
            tag: qsTr("速度")
            para_name: "m_dCutSpeed"
            max_value: Number(param_mge.try_get_ini_para("m_dCutMaxSpeed","100"))
            tech_name:"LaserCut"
            decimal:0
            //ctrlColor: "#ed99ff"
            //disablefresh:1
            default_value:curtextureName===""?30:-1

            onMove: {
                cpp_tool.send_cmd("CadMgr2D","write_layer_ini")
            }
        }
        // 气量
        JSlider_layer_modify {
            width: parent.width
            tag: qsTr("气量")
            para_name: "m_nCutGasPower"
            max_value: Number(param_mge.try_get_ini_para("m_dCutMaxGas","100"))
            tech_name:"LaserCut"
            decimal:0
            //ctrlColor: "#ed99ff"
            //disablefresh:1
            default_value:curtextureName===""?100:-1
            onMove: {
                cpp_tool.send_cmd("CadMgr2D","write_layer_ini")
            }
        }

        JTitleLine{
            title:qsTr("雕刻参数")
            width: parent.width
            height: 40*dShowRatio_H
        }

        // 功率
        JSlider_layer_modify {
            width: parent.width
            tag: qsTr("功率")
            para_name: "m_nMaxLaserPower"
            max_value: Number(param_mge.try_get_ini_para("m_dEngMaxPower","100"))
            tech_name: "Engraving"
            decimal:0
            //ctrlColor: "#ffd299"
            //disablefresh:1
            default_value:curtextureName===""?30:-1
            onMove: {
                cpp_tool.send_cmd("CadMgr2D","write_layer_ini")
            }
        }

        // 速度
        JSlider_layer_modify {
            width: parent.width
            tag: qsTr("速度")
            para_name: "m_dEngSpeed"
            max_value: Number(param_mge.try_get_ini_para("m_dEngMaxSpeed","400"))
            tech_name:"Engraving"
            decimal:0
            //ctrlColor: "#ffd299"
            //disablefresh:1
            default_value:curtextureName===""?200:-1
            onMove: {
                cpp_tool.send_cmd("CadMgr2D","write_layer_ini")
            }
        }

        // 气量
        JSlider_layer_modify {
            width: parent.width
            tag: qsTr("气量")
            para_name: "m_nEngGasPower"
            max_value: Number(param_mge.try_get_ini_para("m_nEngMaxGas","100"))
            tech_name:"Engraving"
            decimal:0
            //ctrlColor: "#ffd299"
            //disablefresh:1
            default_value:curtextureName===""?100:-1
            onMove: {
                cpp_tool.send_cmd("CadMgr2D","write_layer_ini")
            }
        }

        // 精度
        JSlider_layer_modify {
            width: parent.width
            tag: qsTr("精度")
            para_name: "m_dEngPrecision"
            max_value: Number(param_mge.try_get_ini_para("m_dEngMaxRatio","1"))
            min_value: Number(param_mge.try_get_ini_para("m_dEngMinRatio","0.1"))
            tech_name:"Engraving"
            decimal:2
            //ctrlColor: "#ffd299"
            //disablefresh:1
            default_value:curtextureName===""?0.1:-1
            onMove: {
                cpp_tool.send_cmd("CadMgr2D","write_layer_ini")
            }
        }


    }


    // M 数据部分
    ListModel {
        id: layer_model
    }

    //代理界面部分
    Component {
        id: layer_delegate
        Rectangle {
            width: 50*dShowRatio_W
            height: 50*dShowRatio_H

            Rectangle {
                anchors.fill: parent
                anchors.margins: 5
                radius: 3
                color: layer_color
            }
            Text{
                anchors.centerIn: parent
                text: layer_num
                color: "#ffffff"
//                font.pixelSize: 16
                font.pointSize: 12*dShowRatio_Min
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
        x:8*dShowRatio_W
        y:114*dShowRatio_H
        width: 60*dShowRatio_W
        height: 600*dShowRatio_H
        model: layer_model
        delegate: layer_delegate
        cellWidth: 50*dShowRatio_Min
        cellHeight: 50*dShowRatio_Min
        focus: true
        visible: m_nUseLayerSelfParam === "1"? true : false
    }

    function initLayerInfo(){
        var nAllLayer = 8//12 cpp_para.get_para_by_name("软件参数_界面参数","图层数量","value")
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

        cpp_para.set_para("m_strSelColor",obj["layer_color"])
        cpp_para.set_para("m_strSelLayerIndex",index)
        param_mge.refresh_para()
        // 通知C++改变颜色
        //cpp_tool.send_cmd("CadMgr2D","pen"+obj["layer_color"]+"#"+index);
    }

}
