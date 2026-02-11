import QtQuick 2.9
import QtQuick.Controls 2.2
import QtGraphicalEffects 1.0

Item {
    implicitWidth: 87*dShowRatio_W
    implicitHeight: 28*dShowRatio_H
    property var icon_src: "qrc:/JHQML/Image/none.png"
    property alias input: input
    property var textheight: parent.height
    property var textfontsieze : 10.5*dShowRatio_Min

    Image {
        id: image
        height: parent.height
        width: height
        source: icon_src
        fillMode: Image.PreserveAspectFit
    }
    ColorOverlay {
        id: mask
        anchors.fill:       image
        source:             image
        color:     "white"
    }

    Rectangle {
        x: parent.height
        width: parent.width-parent.height
        height: textheight
        color: "#00000000"
        border.width: 1
        border.color: "white"

        TextInput {
            id: input
            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignHCenter
            anchors.fill: parent
            wrapMode: TextInput.NoWrap
            inputMethodHints: Qt.ImhDigitsOnly

//            font.pixelSize: 14
            font.pointSize: textfontsieze
            font.family: localFont.name
            selectByMouse: true
            clip: true
            color: "white"
        }
    }
}
