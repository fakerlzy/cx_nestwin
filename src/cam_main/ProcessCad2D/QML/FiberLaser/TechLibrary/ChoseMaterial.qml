import QtQuick 2.8
import QtQuick.Controls 2.2
import JHQML 1.0
import "../Tools"

JWidget {
    id: rect
    title_text: qsTr("识别材质异常")
    width: 600*dShowRatio_W  //500
    height: 270*dShowRatio_H  //250


    Text{
        id:tInfo
        x:35*dShowRatio_W
        y:45*dShowRatio_H
        width: 550*dShowRatio_W
        height: 90*dShowRatio_H
//        font.pixelSize: 20
        font.pointSize: 13*dShowRatio_Min
        font.family: localFont.name
        wrapMode: Text.WordWrap
        verticalAlignment: Text.AlignVCenter
        text: qsTr("未正确识别当前材质\r\n请手动选择材质、或者自定义新材质")
    }

    TComboBox {
        id:texturesel
        x: 10*dShowRatio_W
        y: 140*dShowRatio_H

        width: 400*dShowRatio_W
        height: 30*dShowRatio_H
        //anchors.verticalCenterOffset: 25
        text_width: 200*dShowRatio_Min
        //anchors.verticalCenter: parent.verticalCenter

        tag: qsTr("选择材质")
        para_name: "m_strMaterialName"
        onActivate:{   
            cpp_tool.send_cmd("param_mge","Qml##material_change##"+texturesel.cbox.displayText)
            m_para.current_mematerial_thick = texturesel.cbox.displayText
            param_mge.refresh_para()

        }

    }

    JButton_Text {
        id:tconfirm
        anchors.left: texturesel.right
        anchors.leftMargin: 20*dShowRatio_W
        anchors.top: texturesel.top
//        x:340*dShowRatio_W
//        y:140*dShowRatio_H
        width: 150*dShowRatio_W
        height: 30*dShowRatio_H
        radius: 0
        btn_text: qsTr("确定")
        font_pSize: 14*dShowRatio_Min
        onButtonUp:{
            rect.destroy()
        }
    }

    JButton_Text {
        anchors.left: tconfirm.left
        anchors.top: tconfirm.bottom
        anchors.topMargin: 30*dShowRatio_H
//        x:340*dShowRatio_W
//        y:250*dShowRatio_H
        width: 150*dShowRatio_W
        height: 30*dShowRatio_H
        radius: 0
        btn_text: qsTr("新增材质")
        font_pSize: 14*dShowRatio_Min
        onButtonUp:{
            var textureName =""
            add_qml("qrc:/GlassLaser_linux/TechLibrary/AddNewTexture.qml",m_front,{"textureName":textureName})
            //rect.destroy()

        }
    }

    Connections {
        target: cpp_signal
        onUpdate_texturename:{
            texturesel.cbox_model = param_mge.get_curTextureValue()
            texturesel.cbox.displayText = strName

            cpp_tool.send_cmd("param_mge","Qml##material_change##"+texturesel.cbox.displayText)
            m_para.current_mematerial_thick = texturesel.cbox.displayText
            //texturesel.cbox.currentIndex = tech_tool.get_curTextureIndex()
        }

    }

}
