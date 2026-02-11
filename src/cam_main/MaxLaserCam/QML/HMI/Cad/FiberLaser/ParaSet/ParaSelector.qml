import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

Rectangle {
    id: rect
    border.width: 1
    implicitWidth: 180*dShowRatio_W
    implicitHeight: 600*dShowRatio_H

    property string paratile: ""            //一级参数标题
    //property var para_index: [0, 0, 0, 0]   //记录默认的索引

    // Model部分
    property var paraitems: []

    // Ctrl部分
    Component {
        id: para_delegate
        Text {
            width: list_view.width
            height: 24*dShowRatio_H
//            font.pixelSize: 16
            font.pointSize: 12*dShowRatio_Min
            font.family: localFont.name
            verticalAlignment: Text.AlignVCenter
            text: paraitems[index]
            MouseArea {
                anchors.fill: parent
                onClicked: update_paras(index)
            }
        }
    }

    // View部分
    ListView {
        id: list_view
        anchors.fill: parent
        anchors.margins: 5
        highlightMoveDuration: 0
        focus: true
        clip: true
        model: paraitems
        delegate: para_delegate
        highlight: Rectangle{ color: "lightsteelblue" }
    }


    // 实现刷新
    function update_paras(index){
//        var src = cpp_para.get_para(paraitems[index], paratile, 'qmlsrc', 'child_para')
//        if(src === ""){ //从数据库加载参数界面
//            fresh_parashow(paratile+"_"+paraitems[index])
//        }
//        else { //从QML加载参数界面
//            paraShow.show_qml(src)
//        }
        fresh_parashow(param_mge.get_foldernum(paratile)+"_"+param_mge.get_foldernum(paraitems[index]))
        list_view.currentIndex = index

    }
    function update_selector(){
        paraitems = param_mge.get_para_selector(paratile)

    }
}
