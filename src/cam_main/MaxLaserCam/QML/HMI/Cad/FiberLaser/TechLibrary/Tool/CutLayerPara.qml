import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

JDialog {
    id: root
    //clip: true

    property var item_width: 365*dShowRatio_W
    property var item_height: 35*dShowRatio_H
    property var techIndex :0
    property var para_tech:"LaserCut"//qsTr("切割") //工艺

    Input_layer{
        x:8*dShowRatio_W
        y:8*dShowRatio_H
        width: item_width
        height: item_height
        para_name: "m_dCutSpeed"
        tag: qsTr("切割速度")
        suffix: "mm/s²"
        nlayer: techIndex
        input_tech: para_tech
        tfontsize:16*dShowRatio_Min
    }
//    Input_layer{
//        x:8
//        y:60
//        width: item_width
//        height: item_height
//        para_name: "m_dCutJumpSpeed"
//        tag: qsTr("切割空走速度")
//        suffix: "mm/s²"
//        nlayer: techIndex
//        input_tech: para_tech
//    }
    Input_layer{
        x:8*dShowRatio_W
        y:61*dShowRatio_H
        width: item_width
        height: item_height
        para_name: "m_nCutLaserPower"
        tag: qsTr("切割功率")
        suffix: "%"
        nlayer: techIndex
        input_tech: para_tech
        tfontsize:16*dShowRatio_Min
    }
    Input_layer{
        x:8*dShowRatio_W
        y:114*dShowRatio_H
        width: item_width
        height: item_height
        para_name: "m_nCutGasPower"
        tag: qsTr("气量")
        suffix: "%"
        nlayer: techIndex
        input_tech: para_tech
        tfontsize:16*dShowRatio_Min
    }
//    Input_layer{
//        x:8
//        y:192
//        width: item_width
//        height: item_height
//        para_name: "m_nGlueDelay"
//        tag: qsTr("开胶延时")
//        suffix: "ms"
//        nlayer: techIndex
//    }




}
