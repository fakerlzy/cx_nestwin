import QtQuick 2.8
import QtQuick.Controls 2.0
import QtGraphicalEffects 1.0

//import QtQuick 2.8
//import QtQuick.Controls 2.2
import "../Tool/"
//import JHQML 1.0

Item
{
    id:rect
    property var icon_src: "qrc:/JHQML/Image/none.png"
    property var icon_checked_src: "qrc:/JHQML/Image/none.png"
    property var icon_normal_color:  "white"
    property var icon_checked_color: "white"
    property var colorText_disable: "gray"
    property var colorImg_disable: "gray"

    property var iBorderWidth: 2

    property var strText: "B"
    property var colorText: "#FFFFFF"

    property var colorNormal: "#373737"
    property var colorPressed: "#234726"
    property var colorHover: "#55638866"
    property var colorBorderNormal: "#00FF00"
    property var colorBorderPress: "#00DD00"

    property bool bChoosed: false
    property bool bPressed: false
    property bool bComboContainClose: false

    property bool bAllowChoose: false

    property int iComboIndex: 0
    property int iComboHeight: 0
    property int iComboCount: 0

    property var arrBtn: []
    property var arrBtnIcon: []

    property var para_name: ""
    property var border_width: 0
    property var border_color: colorNormal
    property int offset: 3
    property int button_width:10
    property bool comboPopVisible: false
    property bool seglineVisible: false
    signal currentSelectChange(var iSelectIndex)
    signal click
    Rectangle
    {
        id: comboButton
        anchors.fill: parent

        border.width: border_width
        border.color: border_width===0 ? "#00000000":border_color
        color: colorNormal


        Component.onCompleted: {
            if(button_width!=0){
                button_width = width*0.75
            }
        }
        onWidthChanged: {
            if(button_width!=0){
                button_width = width*0.75
            }
        }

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
            color:              rect.enabled?((bAllowChoose&&bChoosed) ? icon_checked_color : icon_normal_color) : colorImg_disable
        }

        Text
        {
            text: qsTr(strText)

            anchors.fill: parent
            anchors.left: image.right
            anchors.leftMargin: 5
            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignHCenter

            font.pixelSize: 13
            font.family: "黑体"
//            font.family: "微软雅黑"

            color: rect.enabled?(bChoosed ? colorBorderNormal : colorText):colorText_disable
        }
        Rectangle{
            id:tsegline
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.margins: 2
            anchors.left: mouseArealeft.right
            width: 2
            color: "#aaaaaa"
            visible: seglineVisible && iComboCount>=1
        }

        MouseArea
        {
            id: mouseArealeft
            hoverEnabled: true

            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            width: button_width

            onPressed:
            {
                bPressed = true
                bChoosed = true
                parent.color = colorPressed
                if(comboPop.visible)
                {
                    //bChoosed = false
                    comboPop.visible = false
                }
                click()
            }

            onReleased:
            {
                bPressed = false
                parent.color = colorNormal


            }

            onEntered:
            {
                canvsTriangle.visible = false
                if(button_width!==0){
                    seglineVisible = true
                }
                if(bPressed)
                {
                    parent.color = colorPressed
                    parent.border.color = colorBorderPress
                    parent.border.width = 1
                }
                else
                {
                    parent.color = colorHover
                    parent.border.color = colorBorderNormal
                    parent.border.width = 1
                }
            }

            onExited:
            {
                if(iComboCount>=1){
                    canvsTriangle.visible = true
                }
                seglineVisible = false
                if(bPressed)
                {
                    parent.color = colorPressed
                    parent.border.color = colorBorderPress
                    parent.border.width = 1
                }
                else
                {
                    if(bChoosed)
                    {
                        parent.color = colorNormal
                        parent.border.color = colorBorderNormal
                        parent.border.width = 1
                    }
                    else
                    {
                        parent.color = colorNormal
                        parent.border.width = 0
                    }
                }
            }
        }


        MouseArea
        {
            id: mouseArea
            hoverEnabled: true

            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.right: parent.right
            anchors.left: mouseArealeft.right

            onPressed:
            {
                bPressed = true
                if(bComboContainClose)
                {
                    bChoosed = false
                    parent.color = colorHover
                    parent.border.color = colorBorderNormal
                    parent.border.width = iBorderWidth
                    if(iComboCount>=1){
                        canvsTriangle.requestPaint()
                    }
                    return
                }

                if(!comboPopVisible)
                {
                    bChoosed = true
                    comboPopVisible = true
                    comboPop.visible = comboPopVisible;

                    parent.color = colorPressed
                    parent.border.color = colorBorderPress
                    parent.border.width = iBorderWidth
                }
                else
                {
                    bChoosed = false
                    comboPopVisible = false
                    comboPop.visible = comboPopVisible
                }
                if(iComboCount>=1){
                    canvsTriangle.requestPaint()
                }
            }

            onReleased:
            {
                bPressed = false
                if(bComboContainClose)
                {
                    bComboContainClose = false
                    return
                }

                if(containsMouse)
                {
                    parent.color = colorHover
                    parent.border.color = colorBorderNormal
                    parent.border.width = iBorderWidth
                }
                else
                {
                    parent.color = colorNormal
                    parent.border.color = colorBorderNormal
                    parent.border.width = 0

                    bChoosed = false
                    comboPopVisible = false
                    comboPop.visible = comboPopVisible;
                }
                if(iComboCount>=1){
                    canvsTriangle.requestPaint()
                }
            }

            onEntered:
            {
                if(iComboCount>=1){
                    canvsTriangle.requestPaint()
                }
                if(button_width!==0 && iComboCount>=1){
                    seglineVisible = true
                }
                if(bPressed)
                {
                    parent.color = colorPressed
                    parent.border.color = colorBorderPress
                    parent.border.width = iBorderWidth
                }
                else
                {
                    parent.color = colorHover
                    parent.border.color = colorBorderNormal
                    parent.border.width = iBorderWidth
                }
            }

            onExited:
            {
                seglineVisible = false
                if(bPressed)
                {
                    parent.color = colorPressed
                    parent.border.color = colorBorderPress
                    parent.border.width = iBorderWidth
                }
                else
                {
                    if(bChoosed)
                    {
                        parent.color = colorNormal
                        parent.border.color = colorBorderNormal
                        parent.border.width = iBorderWidth
                    }
                    else
                    {
                        parent.color = colorNormal
                        parent.border.width = 0
                    }
                }
            }
        }

        Canvas
        {
            id: canvsTriangle

            width: parent.width
            height: parent.height
            visible: iComboCount>=1
            onPaint:
            {
                var ctx = getContext("2d");
                ctx.clearRect(0, 0, width, height);
                ctx.lineWidth = 0;

                ctx.beginPath();
                if(!bChoosed)
                {
                    ctx.fillStyle = colorText;
                    ctx.strokeStyle = colorText;
                    ctx.moveTo(width - 12, height / 2 + 4);
                    ctx.lineTo(width - 6, height / 2);
                    ctx.lineTo(width - 12, height / 2 - 4);
                }
                else
                {
                    ctx.fillStyle = colorBorderNormal;
                    ctx.strokeStyle = colorBorderNormal;
                    ctx.moveTo(width - 14, height / 2 - 3);
                    ctx.lineTo(width - 6, height / 2 - 3);
                    ctx.lineTo(width - 10, height / 2 + 3);
                }
                ctx.closePath();

                ctx.fill();
                ctx.stroke();
            }
        }

        Popup
        {
            id: comboPop
            visible: false

            x: parent.x
            y: parent.y + parent.height
            width: parent.width
            height: parent.parent.iComboCount * 40 + 4

            contentItem: Rectangle
            {
                id: comboPanel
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
//                    resetComboStyle()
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

    function insertItem(strName, bAllow)
    {
        var iTop = 2 + iComboCount * 40
        var iComboIndex = iComboCount
        var curBtn = Qt.createQmlObject("import JHQML 1.0
                                         CamButton_Normal
                                         {
                                            iIndex: " + iComboIndex.toString() + ";
                                            width: parent.width - 4;
                                            height: 40;
                                            x: 2;
                                            y: " + iTop.toString() + ";
                                            bAllowChoose:" + bAllow.toString() + ";
                                            strText: \'" + strName + "\';
                                            onBtnClicked:
                                            {
                                                comboPanel.parent.visible = false
                                                comboButton.parent.iComboIndex = iIndex
                                                currentSelectChange(iIndex)
                                            }
                                         }", comboPanel)

        iComboCount += 1
        arrBtn.push(curBtn)
        iComboIndex = 0
    }
    function insertItem_with_name(strName, bAllow,para_name)
    {
        var iTop = 2 + iComboCount * 40
        var iComboIndex = iComboCount
        var curBtn = Qt.createQmlObject("import JHQML 1.0
                                         CamButton_Normal
                                         {
                                            iIndex: " + iComboIndex.toString() + ";
                                            width: parent.width - 4;
                                            height: 40;
                                            x: 2;
                                            y: " + iTop.toString() + ";
                                            bAllowChoose:" + bAllow.toString() + ";
                                            strText: \'" + strName + "\';
                                            onBtnClicked:
                                            {
                                                comboPanel.parent.visible = false
                                                comboButton.parent.iComboIndex = iIndex
                                                currentSelectChange(iIndex)
                                            }
                                         }", comboPanel)

        curBtn.para_name = para_name
        curBtn.update_std()
        iComboCount += 1
        arrBtn.push(curBtn)
        iComboIndex = 0
    }

    function loadParam()
    {
        if(para_name !== "")
        {
            iComboIndex = cpp_para.try_get_para(para_name, "0")
            strText = arrBtn[iComboIndex].strText
        }
    }

    function updateCombo()
    {
        strText = arrBtn[iComboIndex].strText
        if(comboButton.parent.para_name !== "")
            cpp_para.set_para(comboButton.parent.para_name, iComboIndex) //进行参数永久化存储
    }

    function resetComboStyle()
    {
        bChoosed = false
        bComboContainClose = false
        comboPopVisible = false
        comboPop.visible = comboPopVisible
        comboButton.color = colorNormal
        comboButton.border.color = colorBorderNormal
        comboButton.border.width = 0
        if(iComboCount>=1){
            canvsTriangle.visible = true
            canvsTriangle.requestPaint()
        }
    }

}

/*##^##
Designer {
    D{i:0;autoSize:true;height:480;width:640}
}
##^##*/
