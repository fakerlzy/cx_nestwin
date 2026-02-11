import QtQuick 2.8
import QtQuick.Controls 2.2
import JHQML 1.0

JWidget {
    id: rect
    title_text: qsTr("文件保存")
    width: 250*dShowRatio_W
    height: 200*dShowRatio_H


    property var curtextureName

    Component.onCompleted: {
        curtextureName = input_para["textureName"]
        if(curtextureName!==""){
            title_text = curtextureName
        }
    }


    Text {
        x:20
        y:100
        width: 230
        height: 30
        wrapMode: Text.WordWrap
        color: "black"
        font.pointSize: 12
        font.family:localFont.name
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignRight
        text: qsTr("当前文件未保存，是否先保存再创建，否则将会覆盖")
    }


    JButton_Text {
        x: 65
        y: 150
        width: 80
        height: 30
        radius: 0
        btn_text: qsTr("确认")
        font_pSize: 14*dShowRatio_Min
        onButtonUp:{

            cpp_tool.send_cmd("ProcessCad2D","Qml##creat_new_page##ok##"+curtextureName)

            rect.destroy()
        }
    }
    JButton_Text {
        x: 165
        y: 150
        width: 80
        height: 30
        radius: 0
        btn_text: qsTr("取消")
        font_pSize: 14*dShowRatio_Min
        onButtonUp:{

            cpp_tool.send_cmd("ProcessCad2D","Qml##creat_new_page##cancle##"+curtextureName)

            rect.destroy()
        }
    }


}
