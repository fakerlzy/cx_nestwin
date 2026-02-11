import QtQuick 2.0
import QtQuick.Controls 2.0

//import QtQuick 2.8
//import QtQuick.Controls 2.2
import "../Tool/"
//import JHQML 1.0

Item
{
    id:combo_radio
    property var pathIcon: "qrc:/JHQML/Image/none.png"
    property var pathIconFoucs: "qrc:/JHQML/Image/none.png"

    property var iBorderWidth: 2

    property var strText: "B"
    property var colorText: "#FFFFFF"

    property var colorNormal: "#373737"
    property var colorPressed: "#234726"
    property var colorHover: "#537756"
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

    signal currentSelectChange(var iSelectIndex)

    Rectangle
    {
        id: comboButton
        anchors.fill: parent

        border.width: border_width
        border.color: border_width===0 ? "#00000000":colorBorderNormal
        color: colorNormal

        Text
        {
            text: qsTr(strText)

            anchors.fill: parent
            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignHCenter

            font.pixelSize: 13
            font.family: "黑体"
//            font.family: "微软雅黑"

            color: bChoosed ? colorBorderNormal : colorText
        }

        MouseArea
        {
            id: mouseArea
            hoverEnabled: true

            anchors.fill: parent

            onPressed:
            {
                bPressed = true
                if(bComboContainClose)
                {
                    bChoosed = false
                    parent.color = colorHover
                    parent.border.color = colorBorderNormal
                    parent.border.width = iBorderWidth
                    canvsTriangle.requestPaint()
                    return
                }

                if(!comboPop.visible)
                {
                    bChoosed = true
                    comboPop.visible = true;

                    parent.color = colorPressed
                    parent.border.color = colorBorderPress
                    parent.border.width = iBorderWidth
                }
                else
                {
                    bChoosed = false
                    comboPop.visible = false
                }
                canvsTriangle.requestPaint()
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
                    comboPop.visible = false;
                }
                canvsTriangle.requestPaint()
            }

            onEntered:
            {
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
                if(mouseArea.containsMouse)
                {
                    bComboContainClose = true
                }
                else
                {
                    bChoosed = false
                    parent.color = colorNormal
                    parent.border.color = colorBorderNormal
                    parent.border.width = 0
                    canvsTriangle.requestPaint()
                }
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
    function update_com_text(tindex){
        combo_radio.strText = arrBtn[tindex].strText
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
        comboPop.visible = false
        comboButton.color = colorNormal
        comboButton.border.color = colorBorderNormal
        comboButton.border.width = border_width
        canvsTriangle.requestPaint()
    }

}

/*##^##
Designer {
    D{i:0;autoSize:true;height:480;width:640}
}
##^##*/
