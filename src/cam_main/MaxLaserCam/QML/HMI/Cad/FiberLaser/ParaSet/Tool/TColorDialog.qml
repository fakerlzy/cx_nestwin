import QtQuick 2.9
import QtQuick.Controls 2.2
import QtQuick.Dialogs 1.2
import JHQML 1.0

Rectangle{
    id:rect
    color: "white"
    border.color: "black"
    border.width: 0
    property var rect_title: contentText.text
    property var tColor:"#00000000"

    signal colorChange()
    function open(){
        colorDialog.initColor = tColor
        colorDialog.open()

        visible = true

    }
    function hide(){
        colorDialog.hide()
        visible = false

    }

    ColorPicker{
        id:colorDialog
        title: rect_title
        onColorChanged: {
            tColor = initColor
            colorChange()
        }
    }
}




