import QtQuick 2.8
import QtQuick.Controls 2.2
import JHQML 1.0
import "."
JWidget {
    id: rect
    title_text: qsTr("新增材质")
    width: 400*dShowRatio_W
    height: 200*dShowRatio_H

    property alias textInput: textInput

    property var curtextureName

    Component.onCompleted: {
        curtextureName = input_para["textureName"]
        if(curtextureName!==""){
            title_text = qsTr("新建页面")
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
        text: qsTr("页面名称:")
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

            Component.onCompleted: {
                var curIndex = m_para.cad_creat_index + 1
                textInput.text = "CAM"+curIndex
            }
        }
    }


    JButton_Text {
        x: 265*dShowRatio_W
        y: 50*dShowRatio_H
        width: 80*dShowRatio_W
        height: 30*dShowRatio_H
        radius: 0
        btn_text: qsTr("确认")
        font_pSize: 14*dShowRatio_Min
        onButtonUp:{
            var strName =""
            m_para.cad_creat_index += 1
            m_para.cad_max_num+=1
            strName = textInput.text
            add_cad(strName)
            rect.destroy()
        }
    }



    function add_cad(pageName){

        m_para.mainwin.add_cad_with_name(pageName)


    }


}
