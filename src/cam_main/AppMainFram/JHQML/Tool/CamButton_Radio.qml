import QtQuick 2.0
import QtQuick.Controls 2.0
import QtGraphicalEffects 1.0

Item
{
    property var pathIconChecked: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/RdBtn_Sel.png"
    property var pathIconUnChecked: "qrc:/MaxLaserCam/HMI/Cad/FiberLaser/Image/cam_btn/RdBtn_Unsel.png"

    property var colorText: "#FFFFFF"
    property var colorNormal: "#373737"

    property bool bChecked: false

    property int iIndex: 0
    property var strText: "CheckButton"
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

            source: bChecked ? pathIconChecked : pathIconUnChecked
        }
        ColorOverlay {
            id: mask
            anchors.fill:       btnIcon
            source:             btnIcon
            color:              colorText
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
                if(containsMouse)
                {
                    if(!bChecked)
                        bChecked = true
                    btnClicked()
                }
                else
                {

                }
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
    function setCheck(bCheck){
        bChecked = bCheck
        btnIcon.source= bChecked ? pathIconChecked : pathIconUnChecked

    }
}

/*##^##
Designer {
    D{i:0;autoSize:true;height:480;width:640}
}
##^##*/
