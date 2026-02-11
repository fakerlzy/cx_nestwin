import QtQuick 2.0
import QtQuick.Controls 2.0

Item
{
    property var pathIconUnSelected: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/CheckBox_Unsel.png"
    property var pathIconSelected: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/CheckBox_Sel.png"

    property var colorText: "#FFFFFF"
    property var colorNormal: "#373737"

    property int bChecked: 0

    property int iIndex: 0
    property var strText: "RadioButton"
    property int nContainsMouse :1
    property var para_name: ""
//    property var alignText: 1   //0左,1中

    signal btnClicked

    Rectangle
    {
//        id: rectDraw
        anchors.fill: parent

        border.width: 0

        color: colorNormal

        Image
        {
            id: btnIcon

            anchors.left: parent.left
            anchors.leftMargin: 4
            anchors.top: parent.top
            anchors.topMargin: 1
            width: parent.height
            height: parent.height - 2

            smooth: true
            antialiasing: true
            fillMode: Image.PreserveAspectFit

            source: bChecked !== 0 ? pathIconSelected : pathIconUnSelected
        }

        Text
        {
            text: qsTr(strText)

            anchors.left: btnIcon.right
            anchors.top: btnIcon.top
            anchors.right: parent.right
            anchors.bottom: parent.bottom

            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignLeft

            font.pixelSize: 13
            font.family: "黑体"
            color: colorText
        }

        MouseArea
        {
            hoverEnabled: true

            anchors.fill: parent

            onReleased:
            {
                if(nContainsMouse===1)
                {
                    if(bChecked === 0)
                        bChecked = 1
                    else
                        bChecked = 0
                    if(para_name!=""){
                        cpp_para.set_para(para_name, bChecked) //进行参数永久化存储
                    }
                }
                else
                {

                }
                btnClicked()

            }

        }

        Component.onCompleted:
        {
            if(para_name!=""){
                bChecked = parseInt(cpp_para.try_get_para(para_name, "0"))
            }
        }
    }

    function resetButtonStyle(bState)
    {
        bChecked = bState
    }

    function setEnable(bEnable)
    {
        enabled = bEnable
    }
}

/*##^##
Designer {
    D{i:0;autoSize:true;height:480;width:640}
}
##^##*/
