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
        text: qsTr("圆弧功能")

    }
    JInput_Suffix {
        x: 0
        y: 72
        height: 40
        width: 289
        tag: qsTr("弓高误差")
        suffix: "mm"
        para_name: "m_dTolArcSplitToPoints"

    }



}
