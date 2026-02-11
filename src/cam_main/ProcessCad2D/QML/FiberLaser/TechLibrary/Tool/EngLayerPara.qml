import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

JDialog {
    id: root
    //clip: true

    property var item_width: 365*dShowRatio_Min
    property var item_height: 35*dShowRatio_Min
    property var techIndex :0
    property var para_tech:"Engraving"//qsTr("雕刻") //工艺

    Input_layer{
        x:8*dShowRatio_W
        y:8*dShowRatio_H
        width: item_width
        height: item_height
        para_name: "m_dEngSpeed"
        tag: qsTr("雕刻速度")
        suffix: "mm/s"
        nlayer: techIndex
        input_tech: para_tech

    }
//    Input_layer{
//        x:8
//        y:60
//        width: item_width
//        height: item_height
//        para_name: "m_dEngJumpSpeed"
//        tag: qsTr("雕刻空走速度")
//        suffix: "mm/s"
//        nlayer: techIndex
//        input_tech: para_tech
//    }
    Input_layer{
        x:8*dShowRatio_W
        y:62*dShowRatio_H
        width: item_width
        height: item_height
        para_name: "m_nMinLaserPower"
        tag: qsTr("最小雕刻功率")
        suffix: "%"
        nlayer: techIndex
        input_tech: para_tech

    }
    Input_layer{
        x:8*dShowRatio_W
        y:114*dShowRatio_H
        width: item_width
        height: item_height
        para_name: "m_nMaxLaserPower"
        tag: qsTr("最大雕刻功率")
        suffix: "%"
        nlayer: techIndex
        input_tech: para_tech

   }

    Input_layer{
        x:8*dShowRatio_W
        y:166*dShowRatio_H
        width: item_width
        height: item_height
        para_name: "m_nEngGasPower"
        tag: qsTr("气量")
        suffix: "%"
        nlayer: techIndex
        input_tech: para_tech

    }

    Input_layer{
        x:8*dShowRatio_W
        y:220*dShowRatio_H
        width: item_width
        height: item_height
        para_name: "m_dEngPrecision"
        tag: qsTr("雕刻精度")
        suffix: "mm"
        nlayer: techIndex
        input_tech: para_tech

    }


    Input_layer{
        x:8*dShowRatio_W
        y:272*dShowRatio_H
        width: item_width
        height: item_height
        para_name: "m_dBlankSize"
        tag: qsTr("留白尺寸")
        suffix: "mm"
        nlayer: techIndex
        input_tech: para_tech

    }

    CheckBox_Layer{
        x:343*dShowRatio_W
        y:272*dShowRatio_H
        width: 280*dShowRatio_W
        height: 30*dShowRatio_W//item_height
        para_name: "m_nEnableBlank"
        tag: qsTr("使能留白")
        nlayer: techIndex
        input_tech: para_tech

    }

    CheckBox_Layer{
        x:135*dShowRatio_W
        y:327*dShowRatio_H
        width: 300*dShowRatio_W
        height: 30*dShowRatio_W//item_height
        para_name: "m_nEnableFram"
        tag: qsTr("使能轮廓")
        nlayer: techIndex
        input_tech: para_tech
    }


}
