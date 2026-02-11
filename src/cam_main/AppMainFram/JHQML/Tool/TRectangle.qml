import QtQuick 2.8

Rectangle {
    id: root_rect
    implicitWidth: 200
    implicitHeight: 200
    color: "#00000000"
    border.color: "green"
    border.width: 0

    MouseArea {
        anchors.fill: parent
        onClicked: root_rect.parent.selected(root_rect.parent)
    }

    function select() {
        border.width = 2
    }

    function unselect() {
        border.width = 0
    }
}
