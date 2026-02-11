import QtQuick 2.8
import QtQuick.Controls 2.2
import YS.ProcessCad2D 1.0

Page{
    id: page
    property var name: "default"

    YSProcessCad2D {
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
            cpp_tool.send_cmd("ProcessCad2D","Qml##reload_cad_size##"+width+"##"+height)
        }
        onHeightChanged: {
            cpp_tool.send_cmd("ProcessCad2D","Qml##reload_cad_size##"+width+"##"+height)
        }

    }
    DropArea {
        anchors.fill: parent
        onDropped: (drop)=>{
                       console.log(drop.text)
                       cpp_tool.send_cmd("ProcessCad2D","Qml##openfile##"+drop.text)
                   }
    }
}
