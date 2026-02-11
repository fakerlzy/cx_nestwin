import QtQuick 2.8

Text {
    id: ttext
    width: 80
    height: 30
    verticalAlignment: Text.AlignVCenter
    font.pixelSize: 14

    property var para_name: ""

    Component.onCompleted: fresh_ui()

    Connections {
        target: tech_tool
        function onUpdate_para(tname, tvalue){
            if(tname === para_name){
                fresh_ui()
            }
        }
        function onUpdate_all_para(){
            fresh_ui()
        }
    }

    function fresh_ui(){
        if(para_name != ""){
            ttext.text = tech_tool.get_tech_para(para_name)
        }
    }
}
