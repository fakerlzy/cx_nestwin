import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Page {
    property string appendfix: "0"
    property var viewwidth: 0
    property var xlen: 10
    width: parent.width
    height: parent.height


    JText{
        id: labelVersion
        x:10
        y:10
        width: 150
        height: 30
        value_align:"left"
        tag_color: "black"
        value_color: "black"
        tag_width: 80
        text_size: 12
        tag: qsTr("版本号:")
        value: m_para.software_version
    }


}
