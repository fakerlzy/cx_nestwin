import QtQuick 2.8
import QtQuick.Controls 2.2
import JHQML 1.0
JWidget {
    id: rect
    title_text: qsTr("新增材质")
    width: 400*dShowRatio_W
    height: 800*dShowRatio_H

    property alias textInput: textInput

    property var curtextureName

    Component.onCompleted: {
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
        width: 130*dShowRatio_W
        height: 30*dShowRatio_H
        color: Qt.rgba(1.0,1.0,1.0,0.1)
        radius: 4*dShowRatio_W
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
//            font.pixelSize: parent.height-14
            font.pointSize: (parent.height-14)*0.75*dShowRatio_W
            font.family:localFont.name


        }
    }

    Text {
        x:20*dShowRatio_W
        y:90*dShowRatio_H
        width: 90*dShowRatio_W
        height: 30*dShowRatio_H
        wrapMode: Text.WordWrap
        color: "black"
//        font.pixelSize: 16
        font.pointSize: 12*dShowRatio_Min
        font.family:localFont.name
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignRight
        text: qsTr("材质厚度:")
        visible: curtextureName===""
    }


    Rectangle{
        x: 120*dShowRatio_W
        y:90*dShowRatio_H
        width: 70*dShowRatio_W
        height: 30*dShowRatio_H
        color: Qt.rgba(1.0,1.0,1.0,0.1)
        radius: 4*dShowRatio_Min
        border.color: "gray"
        border.width: 1
        visible: curtextureName===""

        TextInput{
            id: thicknum
            clip: true
            anchors.fill: parent
            selectionColor: "#808000"
            selectByMouse: true
            color: "gray"
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
//            font.pixelSize: parent.height-12
            font.pointSize: (parent.height-14)*0.75*dShowRatio_Min
            font.family:localFont.name


        }
    }

    Text {
        x:203*dShowRatio_W
        y:90*dShowRatio_H
        width: 22*dShowRatio_W
        height: 30*dShowRatio_H
        wrapMode: Text.WordWrap
        color: "black"
//        font.pixelSize: 16
        font.pointSize: 12*dShowRatio_Min
        font.family:localFont.name
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignRight
        text: "mm"
        visible: curtextureName===""
    }

    JButton_Text {
        x: 265*dShowRatio_W
        y: 90*dShowRatio_H
        width: 80*dShowRatio_W
        height: 30*dShowRatio_H
        radius: 0
        btn_text: qsTr("确认")
        font_pSize: 14*dShowRatio_Min
        onButtonUp:{
            var strName =""
            strName = textInput.text + " " +thicknum.text
            if(strName!==" "){
                cpp_tool.send_cmd("param_mge","Qml##new_texture##"+strName+" mm")
            }
            rect.destroy()
        }
    }

    JButton_Text {
        x: 265*dShowRatio_W
        y: 49*dShowRatio_H
        width: 80*dShowRatio_W
        height: 30*dShowRatio_H
        radius: 0
        btn_text: qsTr("删除材质")
        font_pSize: 14*dShowRatio_Min
        visible: curtextureName!==""
        onButtonUp:{
            if(curtextureName===""){//字符为空表示新增材质

            }
            else{//不为空表示修改材质参数
                var strName =""
                strName = textInput.text
                if(strName!==""){
//                    cpp_tool.send_cmd("TechLib","delete_texture#"+strName)
                }
            }

            rect.destroy()
        }
    }

    Flow {
        x:40*dShowRatio_W
        y:135*dShowRatio_H
        width: 300*dShowRatio_W
        height: 507*dShowRatio_H
        anchors.topMargin: 20*dShowRatio_H
        spacing: 0

        JTitleLine{
            title:qsTr("切割参数")
            width: parent.width
            height: 40*dShowRatio_W
        }

        // 功率
        JSlider_2 {
            width: parent.width
            tag: qsTr("功率")
            para_name: "m_nNewCutLaserPower"
            max_value: Number(param_mge.try_get_ini_para("m_dCutMaxPower","100"))
            decimal:0
            ctrlColor: "#ed99ff"
            disablefresh:1
            default_value:curtextureName===""?20:-1
        }

        // 速度
        JSlider_2 {
            width: parent.width
            tag: qsTr("速度")
            para_name: "m_dNewCutSpeed"
            max_value: Number(param_mge.try_get_ini_para("m_dCutMaxSpeed","100"))
            decimal:0
            ctrlColor: "#ed99ff"
            disablefresh:1
            default_value:curtextureName===""?30:-1

        }
        // 气量
        JSlider_2 {
            width: parent.width
            tag: qsTr("气量")
            para_name: "m_nNewCutGasPower"
            max_value: Number(param_mge.try_get_ini_para("m_dCutMaxGas","100"))
            decimal:0
            ctrlColor: "#ed99ff"
            disablefresh:1
            default_value:curtextureName===""?100:-1
        }

        JTitleLine{
            title:qsTr("雕刻参数")
            width: parent.width
            height: 40*dShowRatio_H
        }

        // 功率
        JSlider_2 {
            width: parent.width
            tag: qsTr("功率")
            para_name: "m_nNewMaxLaserPower"
            max_value: Number(param_mge.try_get_ini_para("m_dEngMaxPower","100"))
            decimal:0
            ctrlColor: "#ffd299"
            disablefresh:1
            default_value:curtextureName===""?30:-1
        }

        // 速度
        JSlider_2 {
            width: parent.width
            tag: qsTr("速度")
            para_name: "m_dNewEngSpeed"
            max_value: Number(param_mge.try_get_ini_para("m_dEngMaxSpeed","400"))
            decimal:0
            ctrlColor: "#ffd299"
            disablefresh:1
            default_value:curtextureName===""?200:-1
        }

        // 气量
        JSlider_2 {
            width: parent.width
            tag: qsTr("气量")
            para_name: "m_nNewEngGasPower"
            max_value: Number(param_mge.try_get_ini_para("m_nEngMaxGas","100"))
            decimal:0
            ctrlColor: "#ffd299"
            disablefresh:1
            default_value:curtextureName===""?100:-1
        }

        // 精度
        JSlider_2 {
            width: parent.width
            tag: qsTr("精度")
            para_name: "m_dNewEngPrecision"
            max_value: Number(param_mge.try_get_ini_para("m_dEngMaxRatio","1"))
            min_value: Number(param_mge.try_get_ini_para("m_dEngMinRatio","0.1"))
            decimal:2
            ctrlColor: "#ffd299"
            disablefresh:1
            default_value:curtextureName===""?0.1:-1
        }


    }

}
