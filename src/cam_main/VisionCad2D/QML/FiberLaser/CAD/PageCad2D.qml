import QtQuick 2.8
import QtQuick.Controls 2.2
import YS.VisionCad2D 1.0

Page{
    id: page
    property var name: "default"

    YSVisionCad2D {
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
            cpp_tool.send_cmd("VisionCad2D","Qml##reload_cad_size##"+width+"##"+height)
        }
        onHeightChanged: {
            cpp_tool.send_cmd("VisionCad2D","Qml##reload_cad_size##"+width+"##"+height)
        }

    }
}
