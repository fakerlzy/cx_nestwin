import QtQuick 2.8
import QtQuick.Controls 2.0
import QtGraphicalEffects 1.0

Rectangle
{
    property var icon_src: "qrc:/JHQML/Image/none.png"
    property var icon_checked_src: "qrc:/JHQML/Image/none.png"
    property var icon_normal_color:  "white"
    property var icon_checked_color: "white"
    property int offset: 3
    property bool bAllowChoose: false
    property bool bChoosed: false

    property var colorText: "#FFFFFF"
    property var colorNormal: "#373737"
    property var colorHover: "#537756"
    property var colorBorder: "#00FF00"
    property var borderWidth: 0

    property bool bExpaned: false
    property bool bNeedShow: false

    property var strText: "B"
    property var alignText: 1   //0左,1中

    property var iMenuCount: 0

    signal signalMenuSelected(var strMenuId)
    signal btnclick(var strId)
    Rectangle
    {
        id: rectDraw
        anchors.fill: parent
        border.width: borderWidth
        border.color: colorBorder

        color: colorNormal

        Image {
            id:                 image
            //anchors.centerIn:   parent
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: parent.width/2-1.5*offset-parent.height/2
            width:              parent.height-offset
            height:             parent.height-offset
            source:             (bAllowChoose&&bChoosed) ? icon_checked_src : icon_src
            fillMode:           Image.PreserveAspectFit; //按比列填充，不会变形
            mipmap:             true
            smooth:             true
            antialiasing:       true
        }

        ColorOverlay {
            id: mask
            anchors.fill:       image
            source:             image
            color:               (bAllowChoose&&bChoosed) ? icon_checked_color : icon_normal_color
        }

        Text
        {
            text: qsTr(strText)

//            anchors.fill: parent
//            verticalAlignment: Text.AlignVCenter
//            horizontalAlignment: alignText ? Text.AlignHCenter : Text.AlignLeft
            anchors.fill: parent
            anchors.left: image.right
            anchors.leftMargin: 10
            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignHCenter

            font.pixelSize: 13
            font.family: "黑体"
            color: colorText
        }

        Canvas
        {
            id: canvsTriangle

            width: parent.width
            height: parent.height

            onPaint:
            {
                var ctx = getContext("2d");
                ctx.clearRect(0, 0, width, height);
                ctx.lineWidth = 0;

                ctx.beginPath();
                ctx.fillStyle = colorText;
                ctx.strokeStyle = colorText;
                if(!bExpaned)
                {
                    ctx.moveTo(width - 12, height / 2 + 4);
                    ctx.lineTo(width - 6, height / 2);
                    ctx.lineTo(width - 12, height / 2 - 4);
                }
                else
                {
                    ctx.moveTo(width - 14, height / 2 - 3);
                    ctx.lineTo(width - 6, height / 2 - 3);
                    ctx.lineTo(width - 10, height / 2 + 3);
                }
                ctx.closePath();

                ctx.fill();
                ctx.stroke();
            }
        }

        MouseArea
        {
            hoverEnabled: true

            anchors.fill: parent

            onReleased:
            {
                if(containsMouse)
                {
                    if(bExpaned)
                    {
                        bExpaned = false
                        menuPop.visible = false
                    }
                    else
                    {
                        bExpaned = true
                        menuPop.visible = true
                    }
                    canvsTriangle.requestPaint()
                }
            }

            onEntered:
            {
                parent.color = colorHover
                borderWidth = 2
//                if(containsMouse)
//                {
//                    if(bExpaned)
//                    {
//                        bExpaned = false
//                    }
//                    else
//                    {
//                        bExpaned = true
//                    }
//                    canvsTriangle.requestPaint()
//                    menuPop.visible = true
//                }

            }

            onExited:
            {
                parent.color = colorNormal
                borderWidth = 0
            }
        }

        Popup
        {
            id: menuPop
            visible: false

            x: parent.x
            y: parent.y + parent.height
            width: parent.width
            height: parent.parent.iMenuCount * 28 + 4

            contentItem: Rectangle
            {
                id: menuPanel
                x: 0
                y: 0

                anchors.fill: parent
                border.color: "#00FF00"
                border.width: 2
            }

            onClosed:
            {
//                if(mouseArea.containsMouse)
//                {
//                    bComboContainClose = true
//                }
//                else
//                {
//                    bChoosed = false
//                    parent.color = colorNormal
//                    parent.border.color = colorBorderNormal
//                    parent.border.width = 0
//                    canvsTriangle.requestPaint()
//                }
            }
        }
    }

    Timer
    {
        id: timerEnter
        interval: 100 //ms
        repeat: false

        onTriggered:
        {
            if(!bNeedShow){
                menuPop.visible = false
                bExpaned = false

            }
            else{
                menuPop.visible = true
                bExpaned = true
            }
            canvsTriangle.requestPaint()
        }
    }

    function setEnable(bEnable)
    {
        enabled = bEnable
    }

    function timerStart(bEnter)
    {
        bNeedShow = bEnter
        timerEnter.start()
    }

    function mouseInParent()
    {

    }

    function menuBtnClicked(strId)
    {
        btnclick(strId)
    }
    function topMenuBtnClicked(strId){
        btnclick(strId)
    }

    function insertMenuButton(strId, strName, bAllow, bIsBtn)
    {
        var iTop = 2 + iMenuCount * 28
        var curMenu = Qt.createQmlObject("import JHQML 1.0
                                          CamButton_Menu
                                          {
                                            id:\'" + strId + "\';
                                            width: parent.width - 4;
                                            height: 28;
                                            x: 2;
                                            y: " + iTop.toString() + ";
                                            bAllowChoose:" + bAllow.toString() + ";
                                            strText: \'" + strName + "\';
                                          }", menuPanel)
        iMenuCount += 1

        curMenu.menuParent = this
        curMenu.m_strId = strId


        return curMenu
    }
}
