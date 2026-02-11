import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Page {
    property string appendfix: "0"
    property var viewwidth: 0
    width: parent.width
    height: parent.height


    JTitleLine{
        x:10*dShowRatio_W
        y:0
        width: 474*dShowRatio_W
        height: 30*dShowRatio_H
        title: qsTr("激光参数")
    }

    JInput_Suffix {
        x: 10*dShowRatio_W
        y: 45*dShowRatio_H
        height: 30*dShowRatio_H
        width: 450*dShowRatio_W
        //tfontsize: 23
        tag: qsTr("激光频率")
        suffix: "KHz"
        para_name: "m_dLaserFreq"

    }
    JInput_Suffix {
        x: 10*dShowRatio_W
        y: 83*dShowRatio_H
        height: 30*dShowRatio_H
        width: 450*dShowRatio_W

        tag: qsTr("激光点射功率")
        suffix: "%"
        para_name: "m_dManualLsDuty"

    }
    JInput_Suffix {
        x: 10*dShowRatio_W
        y: 121*dShowRatio_H
        height: 30*dShowRatio_H
        width: 450*dShowRatio_W

        tag: qsTr("激光点射时长")
        suffix: "ms"
        para_name: "m_nManualLsOnTime"

    }
    JCheckBox {
        x:10*dShowRatio_W
        y:166*dShowRatio_H
        width: 540*dShowRatio_W
        height: 30*dShowRatio_H
        tag: qsTr("不启用激光点射时间")
        para_name: "m_nNoUseManualLsOnTime"
        onClick: {

        }
    }
    JTitleLine{
        x:10*dShowRatio_W
        y:196*dShowRatio_H
        width: 474*dShowRatio_W
        height: 30*dShowRatio_H
        title: qsTr("切割工艺参数")
    }

    JInput_Suffix {
        x: 10*dShowRatio_W
        y: 238*dShowRatio_H
        height: 30*dShowRatio_H
        width: 450*dShowRatio_W

        tag: qsTr("切割最大速度")
        suffix: "mm/s"
        para_name: "m_dCutMaxSpeed"

    }
    JInput_Suffix {
        x: 10*dShowRatio_W
        y: 276*dShowRatio_H
        height: 30*dShowRatio_H
        width: 450*dShowRatio_W
        tag: qsTr("切割最大功率")
        suffix: "%"
        para_name: "m_dCutMaxPower"

    }
    JInput_Suffix {
        x: 10*dShowRatio_W
        y: 314*dShowRatio_H
        height: 30*dShowRatio_H
        width: 450*dShowRatio_W
        tag: qsTr("切割最大气量")
        suffix: "%"
        para_name: "m_dCutMaxGas"

    }


    JTitleLine{
        x:10*dShowRatio_W
        y:354*dShowRatio_H
        width: 474*dShowRatio_W
        height: 30*dShowRatio_H
        title: qsTr("雕刻工艺参数")
    }


    JInput_Suffix {
        x: 10*dShowRatio_W
        y: 399*dShowRatio_H
        height: 30*dShowRatio_H
        width: 450*dShowRatio_W
//        tfontsize: 23
        tag: qsTr("雕刻最大速度")
        suffix: "mm/s"
        para_name: "m_dEngMaxSpeed"

    }
    JInput_Suffix {
        x: 10*dShowRatio_W
        y: 438*dShowRatio_H
        height: 30*dShowRatio_H
//        tfontsize: 23
        width: 450*dShowRatio_W
        tag: qsTr("雕刻最大功率")
        suffix: "%"
        para_name: "m_dEngMaxPower"

    }
    JInput_Suffix {
        x: 10*dShowRatio_W
        y: 477*dShowRatio_H
        height: 30*dShowRatio_H
        width: 450*dShowRatio_W
        tag: qsTr("雕刻最大气量")
//        tfontsize: 23
        suffix: "%"
        para_name: "m_dEngMaxGas"

    }

    JInput_Suffix {
        x: 10*dShowRatio_W
        y: 517*dShowRatio_H
        height: 30*dShowRatio_H
        width: 450*dShowRatio_W
        tag: qsTr("雕刻精度下限")
//        tfontsize: 23
        suffix: "mm"
        para_name: "m_dEngMinRatio"

    }
    JInput_Suffix {
        x: 10*dShowRatio_W
        y: 557*dShowRatio_H
        height: 30*dShowRatio_H
        width: 450*dShowRatio_W
        tag: qsTr("雕刻精度上限")
//        tfontsize: 23
        suffix: "mm"
        para_name: "m_dEngMaxRatio"

    }

}
