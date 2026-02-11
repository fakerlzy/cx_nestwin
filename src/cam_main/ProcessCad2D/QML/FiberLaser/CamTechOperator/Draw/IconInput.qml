import QtQuick 2.9
import QtQuick.Controls 2.2
import QtGraphicalEffects 1.0

Item {
    implicitWidth: 87*dShowRatio_W
    implicitHeight: 28*dShowRatio_H
    property var icon_src: "qrc:/JHQML/Image/none.png"
    property alias input: textInput
    property var textheight: parent.height
    property var textfontsieze : 10.5*dShowRatio_Min

    property var enable_input_lmt:2  //0.不做任何限制  1.限制字符 2.只允许数字和小数点
    property var enable_value_lmt:0  //0.不做任何限制  1.限制数值范围
    property var max_value_lmt:99999  //
    property var min_value_lmt:0  //

    signal text_changed

    Image {
        id: image
        height: parent.height
        width: height
        source: icon_src
        fillMode: Image.PreserveAspectFit
    }
    ColorOverlay {
        id: mask
        anchors.fill:       image
        source:             image
        color:     "white"
    }

    Rectangle {
        x: parent.height
        width: parent.width-parent.height
        height: textheight
        color: "#00000000"
        border.width: 1
        border.color: "white"

        TextInput {
            id: textInput
            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignHCenter
            anchors.fill: parent
            wrapMode: TextInput.NoWrap
            inputMethodHints: Qt.ImhDigitsOnly

//            font.pixelSize: 14
            font.pointSize: textfontsieze
            font.family: localFont.name
            selectByMouse: true
            clip: true
            color: "white"

            onEditingFinished: {
                // 在失去焦点时进行值范围限制
                if(enable_value_lmt!=0){
                    var tmpValue = parseFloat(textInput.text)
                    if(isNaN(tmpValue)){
                        tmpValue = min_value_lmt
                    }
                    if(tmpValue>max_value_lmt){
                        tmpValue=max_value_lmt
                    }else if(tmpValue<min_value_lmt){
                        tmpValue = min_value_lmt
                    }
                    textInput.text = tmpValue
                }
            }

            onTextChanged: {//实现鼠标焦点不需要消失，直接能保存修改的参数，

                if(enable_input_lmt!=0){
                    //限制输入数值必须是数字、小数点、负号
                    var tmpText = textInput.text
                    var tlength = tmpText.length
                    var destValue=""
                    for(var i=0;i<tlength;i++){
                        if(tlength===2){
                            if(i===0 && tmpText[0]==='0' && tmpText[1]!=='.'){
                                continue
                            }
                        }

                        if(i===0&&tmpText[i]==='.'){
                            continue
                        }
                        if(i!==0 && tmpText[i]==='-'){
                            continue
                        }
                        if(tmpText[i]>='0' && tmpText[i]<='9'){
                            destValue+=(tmpText[i])
                        }
                        if(tmpText[i]==='-' && enable_input_lmt==1){
                            destValue+=(tmpText[i])
                        }
                        if(tmpText[i]==='.'){
                            destValue+=(tmpText[i])
                        }
                    }

                    textInput.text = destValue
                    if(tlength===2){
                        if(tmpText[0]==='0' && tmpText[1]!=='.'){
                            textInput.text = "0"
                        }
                    }

                    // 值范围限制已移至 onEditingFinished，输入过程中不限制

                }

                text_changed()
            }

        }
    }
}
