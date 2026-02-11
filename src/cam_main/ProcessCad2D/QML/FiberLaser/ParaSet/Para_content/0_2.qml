import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Page {
    property string appendfix: "0"
    property var viewwidth: 0
    width: parent.width
    height: parent.height


    JCheckBox {
        x: 10*dShowRatio_W
        y: 10*dShowRatio_H
        width: 540*dShowRatio_W//parent.width-x
        height: 30*dShowRatio_H
        tag: qsTr("导入图清空CAD")
        para_name: "m_nImportClear"

    }


    JCheckBox {
        x: 10*dShowRatio_W
        y: 50*dShowRatio_H
        width: 540*dShowRatio_W//parent.width-x
        height: 30*dShowRatio_H
        tag: qsTr("导入图进行裁片归类")
        para_name: "m_nGetPiece"

    }


    JCheckBox {
        x: 10*dShowRatio_W
        y: 90*dShowRatio_H
        width: 540*dShowRatio_W//parent.width-x
        height: 30*dShowRatio_H
        tag: qsTr("导入图进行合并相连线")
        para_name: "m_nCheckCombine"
        visible:false
    }


    JCheckBox {
        x: 10*dShowRatio_W
        y: 130*dShowRatio_H
        width: 540*dShowRatio_W//parent.width-x
        height: 30*dShowRatio_H
        tag: qsTr("导入图进行删除微小图形")
        para_name: "m_nCheckHanNode"
        visible:false
    }

    JCheckBox {
        x: 10*dShowRatio_W
        y: 170*dShowRatio_H
        width: 540*dShowRatio_W//parent.width-x
        height: 30*dShowRatio_H
        tag: qsTr("导入图进行闭合检查")
        para_name: "m_nCheckClose"
        visible:false
    }




}
