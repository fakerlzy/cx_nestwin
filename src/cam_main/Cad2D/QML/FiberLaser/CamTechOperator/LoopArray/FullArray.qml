import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

JWidget {
    id: rect
    title_text: qsTr("布满阵列")
    width: 600
    height: 460



    Text {

        x:42
        y:31
        width: 405
        height: 30
        font.pointSize: 12
        font.family: localFont.name
        font.bold:true
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignLeft
        color: "black"
        text: qsTr("本功能按照给定的零件和板材进行快速布满")

    }

    PSegLine {
        x:10
        y:80
        width: parent.width
        height: 10
        tag: qsTr("板材大小")
    }


    JInput_Suffix {
        x: 10
        y: 100
        height: 40
        tag: qsTr("板材宽度：")
//        tfontsize: 23
        width: 289
        suffix: ""
        para_name: "m_dPanelWidth"
    }

    JInput_Suffix {
        x: 300
        y: 100
        height: 40
//        tfontsize: 23
        width: 289
        tag: qsTr("板材长度：")
        suffix: ""
        para_name: "m_dPanelHeight"
    }


    PSegLine {
        x:10
        y:150
        width: parent.width
        height: 10
        tag: qsTr("排样参数")
    }



    JInput_Suffix {
        id: row_size
        x: 12
        y: 194
        height: 40
        width: 289
        tag: qsTr("零件间距")
        suffix: ""
        para_name: "m_dPieceSpace"

    }
    JInput_Suffix {
        id:column_size
        x: 300
        y: 198
        height: 40
        width: 289
        tag: qsTr("板材留边")
        suffix: ""
        para_name: "m_dPanelEdgeSize"
    }


    JCheckBox {
        x: 11
        y: 262
        width: 200
        height: 30
        tag: qsTr("自动组合")
        para_name: "m_nArrayAutoGroup"

    }

    JCheckBox {
        x: 311
        y: 263
        width: 200
        height: 30
        tag: qsTr("禁止旋转")
        para_name: "m_nArrayDisableRotate"

    }


    JCheckBox {
        x: 11
        y: 347
        width: 200
        height: 30
        tag: qsTr("完成后删除原图")
        para_name: "m_nArrayDelSrcCurve"

    }


    JButton_Text {
        x:182
        y: 413
        width: 100
        height: 30
        radius: 2
        btn_text: qsTr("确认")
        font_pSize:16*dShowRatio_W
        onClick: {
            cpp_tool.send_cmd("CadMgr2D","Qml#make_array##full")
            rect.destroy()

        }
    }

    JButton_Text {
        x:292
        y: 413
        width: 100
        height: 30
        radius: 2
        btn_text: qsTr("取消")
        font_pSize:16
        onClick: {
            rect.destroy()

        }
    }






}
