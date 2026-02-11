import QtQuick 2.9
import QtQuick.Controls 2.2

Item
{
    property var pathIcon: "qrc:/JHQML/Image/none.png"

    property var colorText: "#FFFFFF"

    property var colorNormal: "#373737"
    property var colorHover: "#537756"
    property var colorChoosed: "#337736"

    property bool bChoosed: false
    property var strText: "FileItem"

    property bool bIsFolder: false
    property bool bOpened: false

    signal btnClicked

    Rectangle
    {
        id: rectItem

        anchors.fill: parent

        color: colorNormal

//        Canvas
//        {
//            id: canvsTriangle

//            width: parent.height
//            height: parent.height

//            onPaint:
//            {
//                if(!bIsFolder)
//                    return

//                var ctx = getContext("2d");
//                ctx.clearRect(0, 0, width, height);
//                ctx.lineWidth = 2;
//                ctx.strokeStyle = colorText;

//                ctx.beginPath();
//                if(!bOpened)
//                {
//                    ctx.moveTo(width / 2 - 3, height / 2 - 4);
//                    ctx.lineTo(width / 2 + 2, height / 2);
//                    ctx.lineTo(width / 2 - 3, height / 2 + 4);
//                }
//                else
//                {
//                    ctx.moveTo(width / 2 - 4, height / 2 - 3);
//                    ctx.lineTo(width / 2, height / 2 + 2);
//                    ctx.lineTo(width / 2 + 4, height / 2 - 3);
//                }
//                ctx.stroke();
//            }
//        }

        Image
        {
            id: itemIcon
            anchors.left: /*bIsFolder ? canvsTriangle.right : */parent.left
            anchors.leftMargin: 4
            anchors.top: parent.top
            anchors.topMargin: 1
            width: parent.height
            height: parent.height - 2
            mipmap:             true
            smooth:             true
            antialiasing:       true
            fillMode: Image.PreserveAspectFit
            source: pathIcon
        }

        Text
        {
            text: qsTr(strText)

            anchors.left: itemIcon.right
            anchors.top: itemIcon.top
            anchors.right: parent.right
            anchors.bottom: parent.bottom

            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignLeft

            font.pixelSize: 13
            font.family: "黑体"
//            font.family: "微软雅黑"

            color: colorText
        }

        MouseArea
        {
            hoverEnabled: true

            anchors.fill: parent

            onReleased:
            {
                if(bIsFolder)
                {
                    if(bOpened)
                        bOpened = false
                    else
                        bOpened = true
//                    canvsTriangle.requestPaint()
                    btnClicked()
                }
                else
                {
                    if(containsMouse)
                    {
                        parent.color = colorChoosed
                        bChoosed = true
                        btnClicked()
                    }
                    else
                    {
                        parent.color = colorNormal
                    }
                }
            }

            onEntered:
            {
                if(bIsFolder)
                {
                    parent.color = colorHover
                }
                else
                {
                    if(bChoosed)
                        parent.color = colorChoosed
                    else
                        parent.color = colorHover
                }
            }

            onExited:
            {
                if(bIsFolder)
                {
                    parent.color = colorNormal
                }
                else
                {
                    if(bChoosed)
                        parent.color = colorChoosed
                    else
                        parent.color = colorNormal
                }
            }
        }
    }

    function resetButtonStyle(bState)
    {
        bChoosed = bState
        if(!bChoosed)
        {
            rectItem.color = colorNormal
        }
        else
        {
            rectItem.color = colorChoosed
        }
    }
}

/*##^##
Designer {
    D{i:0;autoSize:true;height:480;width:640}
}
##^##*/
