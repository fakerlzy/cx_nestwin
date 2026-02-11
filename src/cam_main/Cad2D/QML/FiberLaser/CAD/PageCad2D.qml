import QtQuick 2.8
import QtQuick.Controls 2.2
import YS.Cad2D 1.0

Page{
    id: page
    property var name: "default"

    YSCad2D {
        id: cad2d
        name: page.name
        anchors.fill: parent
        fillColor: "black"

        property var index: 0

        Component.onCompleted: {
            console.log("qml Cad Name:", name)
            init(name)
        }

        onWidthChanged: {
            cpp_tool.send_cmd("cad_2d","Qml##change_cad_size##"+width+"##"+height)
        }
        onHeightChanged: {
            cpp_tool.send_cmd("cad_2d","Qml##change_cad_size##"+width+"##"+height)
        }

    }
}
