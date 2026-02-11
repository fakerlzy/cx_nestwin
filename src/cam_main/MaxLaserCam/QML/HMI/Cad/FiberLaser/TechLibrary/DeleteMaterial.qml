import QtQuick 2.8
import QtQuick.Controls 2.2
import JHQML 1.0

JWidget {
    id: rect
    title_text: qsTr("删除材质")
    width: 500*dShowRatio_W
    height: 200*dShowRatio_H
    //rotation:90

    Text {
        id:tInfo
        x: 62*dShowRatio_W
        y: 42*dShowRatio_H
        width: 376*dShowRatio_W
        height: 43*dShowRatio_H
//        font.pixelSize: 18
        font.pointSize: 13.5
        font.family: localFont.name
        text: qsTr("确认是否删除材质：")
        horizontalAlignment: Text.AlignLeft
        verticalAlignment: Text.AlignVCenter
        wrapMode: Text.WordWrap
    }
    Text {
        id:tmaterial
        x: 62*dShowRatio_W
        y: 81*dShowRatio_H
        width: 376*dShowRatio_W
        height: 53*dShowRatio_H
//        font.pixelSize: 18
        font.pointSize: 13.5
        font.family: localFont.name
        text: cpp_para.try_get_para("m_strCurDelMaterial","")
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        wrapMode: Text.WordWrap
    }

//    JText{
//        id:tInfo
//        anchors.centerIn: parent
//        width: 364
//        height: 76
//        textr.wrapMode: Text.WordWrap
//        anchors.verticalCenterOffset: -16
//        anchors.horizontalCenterOffset: -7
//        text_size:22
//        tag_width: 200
//        tag: qsTr("确认是否删除材质：")
//        value: cpp_para.try_get_para("m_strCurDelMaterial","")
//    }

    JButton_Text {

        x:288*dShowRatio_W
        y:141*dShowRatio_H
        width: 120*dShowRatio_W
        height: 30*dShowRatio_H
        radius: 0
        btn_text: qsTr("确定")
        font_pSize: 14*dShowRatio_Min
        onButtonUp:{
            var tMaterial = cpp_para.try_get_para("m_strCurDelMaterial","")
            var nMachType = parseInt(cpp_para.try_get_para("m_nMachType","0"))
            if(nMachType===3){
               cpp_tool.send_cmd("param_mge","delete_material##YSGlue1080##"+tMaterial)
            }else{
               cpp_tool.send_cmd("param_mge","delete_material##UP530##"+tMaterial)
            }
            rect.destroy()
        }
    }
    JButton_Text {

        x:79*dShowRatio_W
        y:142*dShowRatio_H
        width: 120*dShowRatio_W
        height: 30*dShowRatio_H
        radius: 0
        btn_text: qsTr("取消")
        font_pSize: 14*dShowRatio_Min
        onButtonUp:{

            rect.destroy()
        }
    }

}
