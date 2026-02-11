import QtQuick 2.8
import QtQuick.Controls 2.2
import YS.Cad2D 1.0


YSCad2D {
    id: cad2d
    anchors.fill: parent
    fillColor: "lightgray"

    property var index: 0

    Component.onCompleted: {
        console.log("Cad Name:", name)
        init()
    }
}

