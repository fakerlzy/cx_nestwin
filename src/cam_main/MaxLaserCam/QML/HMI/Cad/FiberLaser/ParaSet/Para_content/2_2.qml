import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Page {
    property string appendfix: "0"
    property var viewwidth: 0
    width: parent.width
    height: parent.height

//    JCheckBox {
//        x: 153
//        y: 220
//        width: 150
//        tag: "自动曝光"
//        para_name: "m_nEnableAutoExposure"
//    }
    // 曝光
    JSlider {
        x: 32*dShowRatio_W
        y: 30*dShowRatio_H
        width: 300*dShowRatio_W
        height: 50*dShowRatio_H
        tag: qsTr("曝光")
        para_name: "m_nExposure"
        max_value: 1000
        min_value: 0
        offset_value: 0
        decimal:0
        //ctrlColor: "#ed99ff"
        disablefresh:0
        default_value:-1
    }


    // 对比度
    JSlider {
        x: 32*dShowRatio_W
        y: 120*dShowRatio_H
        width: 300*dShowRatio_W
        height: 50*dShowRatio_H
        tag: qsTr("对比度")
        para_name: "m_nContrast"
        max_value: 100
        min_value: 0

        decimal:0
        //ctrlColor: "#ed99ff"
        disablefresh:0
        default_value:-1
    }

    // 亮度
    JSlider {
        x: 32*dShowRatio_W
        y: 210*dShowRatio_H
        width: 300*dShowRatio_W
        tag: qsTr("亮度")
        para_name: "m_nBrightness"
        max_value: 100
        min_value: 0
        offset_value: -50
        decimal:0
        //ctrlColor: "#ed99ff"
        disablefresh:0
        default_value:-1
    }
    JSlider{
        id:visionoffsetx
        width: 300*dShowRatio_W
        height: 50*dShowRatio_H
        x:32*dShowRatio_W
        y:300*dShowRatio_H
        fontsize:12*dShowRatio_Min
        tag: qsTr("视觉横向偏移mm")
        para_name: "m_dVisionOffsetX"
        max_value: 4.0
        min_value: 0.0
        offset_value: -2.0
        decimal:1
        onMove: {
            cpp_tool.send_cmd("CadMgr2D","update")
        }
    }

    JSlider{
        id:visionoffsety
        width: 300*dShowRatio_W
        height: 50*dShowRatio_H
        x:32*dShowRatio_W
        y:390*dShowRatio_H
        fontsize:12*dShowRatio_Min
        tag: qsTr("视觉纵向偏移mm")
        para_name: "m_dVisionOffsetY"
        max_value: 4.0
        min_value: 0.0
        offset_value: -2.0
        decimal:1
        onMove: {
            cpp_tool.send_cmd("CadMgr2D","update")
//            cpp_tool.send_cmd("param_mge","Qml##VisionOffsetY##"+cur_value)
        }
    }

}

