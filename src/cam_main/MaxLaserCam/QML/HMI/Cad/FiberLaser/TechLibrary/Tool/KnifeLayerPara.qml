import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

JDialog {
    id: root
    //clip: true

    property var item_width: 265
    property var item_height: 30
    property var techIndex :0
    property var para_tech:"KnifeCut"//"刀切割" //工艺

    Input_layer{
        x:8
        y:8
        width: item_width
        height: item_height
        para_name: "m_dCutSpeed"
        tag: qsTr("切割速度")
        suffix: "mm/s²"
        nlayer: techIndex
        input_tech: para_tech
    }
    Input_layer{
        x:8
        y:50
        width: item_width
        height: item_height
        para_name: "m_nLaserPower"
        tag: qsTr("切割功率")
        suffix: "%"
        nlayer: techIndex
        input_tech: para_tech
    }
    Input_layer{
        x:8
        y:92
        width: item_width
        height: item_height
        para_name: "m_nGasPower"
        tag: qsTr("气压")
        suffix: "%"
        nlayer: techIndex
        input_tech: para_tech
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
