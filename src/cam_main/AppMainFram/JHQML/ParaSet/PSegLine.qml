import QtQuick 2.9
import QtQuick.Controls 2.2

Item {
    id: root
    // 通用属性
    property var ptype: "PSegLine"
    property var pid: -1
    property var tag: ""

    // 个性属性
    property var tag_color: "#1E90FF"
    property var line_color: "#1296db"

    Text {
        id: title
        //anchors.bottom: parent.bottom
//        font.pixelSize: 16
        font.pointSize: 12
        verticalAlignment: Text.AlignBottom
        text:  tag
        color: tag_color
    }

    Rectangle {
        x: title.width+5
        width: parent.width-x
        height: 1
        color: line_color
        anchors.verticalCenter: title.verticalCenter
    }

//    Connections {
//        target: cpp_para

//    }

    Component.onCompleted: {
        // 如果没绑定数据库则放弃
        if(pid === -1)
            return;
        // 获取参数
        var paras = cpp_para.get_para_by_id(ptype, pid)
        // 设置参数
        tag = paras[1]
        tag_color = paras[2]
        line_color = paras[3]
    }
}
