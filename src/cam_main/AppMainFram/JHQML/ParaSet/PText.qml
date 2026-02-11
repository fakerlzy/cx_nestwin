import QtQuick 2.8
import QtQuick.Controls 2.2

Item {
    id: root
    // 通用属性
    property var ptype: "PText"
    property var pid: -1
    property var tag: ""

    // 个性属性
    property var tag_color: "black"
    property var tag_width: 100*dShowRatio_W
    property var value_width: 100*dShowRatio_W
    property var value_margin: 0
    property var value: ""
    property var value_color: "black"
    property var tag_bk_color: "#00000000"
    property var value_bk_color: "#00000000"
    property var align_type: 0
    // 默认属性
    property int fontsize: 16*dShowRatio_Min

    Rectangle{
        color:tag_bk_color
        width: tag_width
        height: parent.height
    }

    Text { //左侧文字
        id: l_tag
        text: tag
        font.pixelSize: fontsize
        color: tag_color
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: align_type===0? Text.AlignRight : Text.AlignHCenter
        width: tag_width
        height: parent.height
    }

    Rectangle{
        color:value_bk_color
        height: parent.height
        width: value_width
        anchors.left: l_tag.right
        anchors.leftMargin: value_margin
    }
    Text { //右侧文字
        id: r_tag
        text: value
        font.pixelSize: fontsize
        color: value_color
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: align_type===0? Text.AlignLeft : Text.AlignHCenter
        height: parent.height
        width: value_width
        anchors.left: l_tag.right
        anchors.leftMargin: value_margin
    }

}
