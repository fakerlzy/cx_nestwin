import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

JWidget
{
    id: popWindow

    implicitWidth: 360
    implicitHeight: 180
    x: (parent.width-width)*0.5
    y: (parent.height-height)*0.5
    visible: true
//    modal: true
//    closePolicy: Popup.NoAutoClose

    //property var    input_para        //传入的参数
    title_text: qsTr("波形设置")
    property var nCurValue: -1
    property var nCurIndex: 0

    Component.onCompleted: {
        nCurValue = input_para["nValue"]
        nCurIndex = input_para["nIndex"]
    }


    Text
    {
        id:textDescribe

        x:15
        y:50
        width: parent.width - 15*2
        height: 30

        font.pixelSize: 14
        font.family: localFont.name

        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignLeft

        color: "#000000"
        text: qsTr("该功能可以编辑选中的节点激光波形号")
    }

    CamSpaceLine
    {
        id: lineSpace
        anchors.left: textDescribe.left
        anchors.top: textDescribe.bottom
        width: parent.width - 15*2
        height: 2
    }

    JInput_Autoset
    {
        id: editLdcType

        anchors.left: lineSpace.left
        anchors.leftMargin: 15
        anchors.right: lineSpace.right
        anchors.rightMargin: 15
        anchors.top: lineSpace.bottom
        anchors.topMargin: 20
        height: 30
        para_name: ""
        textInput.text: nCurValue
        tag:  qsTr("波形号")
    }

    //确定取消区域
    CamButton_Normal
    {
        id: btnOk

        width: 54
        height: 36
        anchors.right: btnCancel.left
        anchors.rightMargin: 8
        anchors.top: btnCancel.top
        anchors.bottomMargin: 6

        strText: qsTr("确定")

        onBtnClicked:
        {
            var tValue = editLdcType.textInput.text
            cpp_tool.send_cmd("ProcessCad2D","Qml##edit_point##update_layer_ldc_value##"+tValue)
            popWindow.destroy()
        }
    }

    CamButton_Normal
    {
        id: btnCancel

        width: 54
        height: 36
        anchors.right: parent.right
        anchors.rightMargin: 6
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 6

        strText: qsTr("取消")

        onBtnClicked:
        {
            popWindow.destroy()
        }
    }

}
