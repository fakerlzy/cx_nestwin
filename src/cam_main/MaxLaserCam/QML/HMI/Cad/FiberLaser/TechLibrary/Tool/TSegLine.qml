import QtQuick 2.0

Item {
    implicitWidth:  440
    implicitHeight: 24

    property string para_name: ""  //参数名
    property string tag: ""

    // 私有变量,外界不要配置
    property string m_tag:   para_name+"_tag"

    Text {
        id: title
        anchors.bottom: parent.bottom
        font.pixelSize: 16
        verticalAlignment: Text.AlignBottom
        text: tag
    }

    Rectangle {
        x: title.width+5
        width: parent.width-x
        height: 1
        color: "#99c5ff"
        anchors.verticalCenter: title.verticalCenter
    }

    Component.onCompleted: {
        if(para_name !== ""){
            // 获取tag文字
            tag = tech_tool.get_tech_para(m_tag)
        }
    }
}
