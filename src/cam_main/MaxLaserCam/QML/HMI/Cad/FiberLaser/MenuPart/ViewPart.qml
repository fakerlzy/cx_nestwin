import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

BasePart {
    width: 180*dShowRatio_W
    height: 320*dShowRatio_H
    color: "#ffffff"
    border.color: "lightgray"
    border.width: 1
    Component.onCompleted: {
        tcoorX = input_para["tcoorX"]
        tcoorY = input_para["tcoorY"]
        parentDir =input_para["parentDir"]
        x = tcoorX
        y = tcoorY
    }

    Flow {
        anchors.fill: parent
        anchors.margins: 1
        clip: true

        IconTextItem {
            tag: qsTr("显示起点")
            icon_src: "qrc:/Image/manage_bar/disp_showstart.png"
            para_name: "user_showstart"
            cmd_name:  "showstart"
        }
        IconTextItem{
            tag: qsTr("显示节点")
            icon_src: "qrc:/Image/manage_bar/disp_shownode.png"
            para_name: "user_shownode"
            cmd_name:  "shownode"
        }
        IconTextItem{
            tag: qsTr("显示序号")
            icon_src: "qrc:/Image/manage_bar/disp_shownum.png"
            para_name: "user_shownum"
            cmd_name:  "shownum"
        }
        IconTextItem{
            tag: qsTr("显示路径")
            icon_src: "qrc:/Image/manage_bar/disp_curvepath.png"
            para_name: "user_curvepath"
            cmd_name:  "curvepath"
        }
        IconTextItem{
            tag: qsTr("显示空走")
            icon_src: "qrc:/Image/manage_bar/disp_showjumppath.png"
            para_name: "user_showjumppath"
            cmd_name:  "showjumppath"
        }
        IconTextItem{
            tag: qsTr("显示边框")
            icon_src: "qrc:/Image/manage_bar/disp_showrect.png"
            para_name: "user_showrect"
            cmd_name:  "showrect"
        }
        IconTextItem{
            tag: qsTr("显示非闭合")
            icon_src: "qrc:/Image/manage_bar/disp_showUnclosed.png"
            para_name: "user_showUnclosed"
            cmd_name:  "showUnclosed"
        }
        IconTextItem{
            tag: qsTr("显示裁片")
            icon_src: "qrc:/Image/manage_bar/disp_showGroup.png"
            para_name: "user_showgroup"
            cmd_name:  "showGroup"
        }
    }
}

