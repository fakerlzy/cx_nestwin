import QtQuick 2.0

Rectangle{//Item {
    id: bar
    implicitWidth: 200
    implicitHeight: 30

    property int currentIndex: 0
    signal selectObj(var obj)

    onCurrentIndexChanged: {
        check(currentIndex)
    }

    Component.onCompleted: {
        for (var i=0; i<bar.children.length; i++) {
            bar.children[i].index = i
        }
        // 切换到当前
        check(currentIndex)
    }

    function check(index){
        for (var i=0; i<bar.children.length; i++) {
            bar.children[i].checked = false
        }
        currentIndex = index
        bar.children[currentIndex].checked = true
        // 发送信号
        selectObj(bar.children[currentIndex])
    }
}
