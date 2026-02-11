import QtQuick 2.8
import QtQuick.Controls 2.2
import JHQML 1.0
import "."
JWidget {
    id: rect
    title_text: qsTr("新增材质")
    width: 400*dShowRatio_W
    height: 150*dShowRatio_H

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

            var nEnableCreatNewCad =parseInt(cpp_para.try_get_para("m_nEnableCreatNewCad","0"))
            if(nEnableCreatNewCad===1){
                var strName =""
                m_para.cad_creat_index += 1
                m_para.cad_max_num+=1
                strName = textInput.text
                add_cad(strName)

            }
            else{
                var nFinishSaveFile = parseInt(cpp_para.try_get_para("m_nFinishSaveFile","0"))
                if(nFinishSaveFile===1){//如果文件已保存直接创建新页面
                    cpp_tool.send_cmd("ProcessCad2D","Qml##creat_new_page##cancle##"+textInput.text)
                }
                else{//如果文件未保存，弹框确认是否保存
                    add_qml("qrc:/MaxLaserCam/HMI/Cad/FiberLaser/CAD/CreatNewFile.qml", m_front, { "textureName": textInput.text })
                }
            }

            rect.destroy()
        }
    }



    function add_cad(pageName){

        m_para.mainwin.add_cad_with_name(pageName)


    }


}
