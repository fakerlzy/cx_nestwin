import QtQuick 2.0
import QtQuick.Controls 2.0

Rectangle
{
    property var pathIcon: "qrc:/JHQML/Image/none.png"
    property var pathIconFoucs: "qrc:/JHQML/Image/none.png"

    property var colorText: "#FFFFFF"
    property var colorNormal: "#373737"
    property var colorHover: "#537756"
    property var colorBorder: "#00FF00"
    property var borderWidth: 0

    property bool bExpaned: false
    property bool bAllowChoose: false
    property bool bNeedShow: false

    property var strText: "B"
    property var alignText: 1   //0左,1中

    property var iMenuCount: 0
    property var subMenu:[20]

    property var menuParent
    property  var m_menuTop
    property  var m_strId

    signal menuClicked(var menuObject)


    Rectangle
    {
        id: rectDraw
        anchors.fill: parent
        border.width: borderWidth
        border.color: colorBorder

        color: colorNormal

        Text
        {
            text: qsTr(strText)

            anchors.fill: parent
            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: alignText ? Text.AlignHCenter : Text.AlignLeft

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
                if(iMenuCount > 0)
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
        }

        MouseArea
        {
            id: menuMouseArea

            hoverEnabled: true

            anchors.fill: parent

            onReleased:
            {
                if(containsMouse)
                {
                    if(iMenuCount <= 0)
                    {
                        m_menuTop.topMenuBtnClicked(m_strId)
//                        menuParent.bNeedShow = false
//                        menuParent.timerStart(false)
//                        timerEnter.start()
//                        menuParent.menuBtnClicked()
                    }
                }
                if(iMenuCount>0){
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
            }

            onEntered:
            {
                parent.color = colorHover
                borderWidth = 2

                menuParent.bNeedShow = true
                menuParent.timerStart(true)
                if(iMenuCount > 0)
                {
                    timerStart(true)
                }

            }

            onExited:
            {
                parent.color = colorNormal
                borderWidth = 0

                if(!menuParent.mouseInParent() && !popMouseArea.containsMouse){
                    menuParent.bNeedShow = false
                    menuParent.timerStart(false)
                }
                if(iMenuCount>0){
                    timerStart(false)

                }
            }
        }

        Popup
        {
            id: menuPop

            x: parent.x + parent.width
            y: parent.y
            width: parent.width
            height: parent.parent.iMenuCount * 28 + 4

            //visible: bNeedShow

            MouseArea
            {
                id: popMouseArea
                hoverEnabled: true
                anchors.fill: parent
            }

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
            }
            else{
                menuPop.visible = true
            }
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
        menuParent.timerStart(bEnter)

//        if(menuParent !== 0)
//        {
//            if(bEnter)
//            {
//                menuParent.bNeedShow = true
//            }
//            else
//            {
//                if(!menuParent.mouseInParent() && !popMouseArea.containsMouse)
//                    menuParent.bNeedShow = false
//            }
//            menuParent.timerStart(bEnter)
//        }
    }

    function mouseInParent()
    {
        return menuMouseArea.containsMouse
    }

    function menuBtnClicked(strId)
    {
        menuParent.bNeedShow = false
        menuParent.timerStart(false)
        timerEnter.start()
    }

    function insertMenuButton(menuTop, strId, strName, bAllow, bIsBtn,twidth,theight)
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
//        Qt.createComponent("qrc:/JHQML/Tool/CamButton_Menu.qml").createObject(menuPanel, {width: twidth,height:theight,bAllowChoose:bAllow,strText:strName}) //, {}
        curMenu.m_strId = strId
        subMenu[iMenuCount]= curMenu
        iMenuCount += 1
        //curMenu.menuParent = this
        //m_menuTop = parent

        return curMenu
    }
}
