import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Page {
    property string appendfix: "0"
    property var viewwidth: 0
    width: 500*dShowRatio_W
    height: parent.height

    property bool show_roller_para: 1===parseInt(cpp_para.try_get_para("m_nUseAxisW","0"))


    Text {
        x:30
        y:30
        width: 100
        height: 30
        font.pointSize: 12
        font.family: localFont.name
        font.bold:true
        color: "#96c8ff"
        text: qsTr("排序参数")

    }
    JCheckBox {
        x: 10
        y: 70
        width: 212
        height: 25
        tag: qsTr("排序使能图层顺序")
        para_name: "m_nEnableLayerPieceSort"

    }

    JCheckBox {
        x: 10
        y: 110
        width: 232
        height: 25
        tag: qsTr("非加工图层禁止参与排序")
        para_name: "m_nUnprocessedDisableSort"

    }


    JCheckBox {
        x: 10
        y: 150
        width: 252
        height: 25
        tag: qsTr("排序后把群组和零件打散成曲线")
        para_name: "m_nEnableSortExtract"

    }

}
