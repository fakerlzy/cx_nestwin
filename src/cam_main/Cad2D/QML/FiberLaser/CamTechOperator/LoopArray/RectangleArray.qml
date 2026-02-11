import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0

JWidget {
    id: rect
    title_text: qsTr("矩形阵列")
    width: 600
    height: 650



    Text {

        x:42
        y:31
        width: 405
        height: 30
        font.pointSize: 12
        font.family: localFont.name
        font.bold:true
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignLeft
        color: "black"
        text: qsTr("本功能根据给定的行数、列数和偏移量进行快速复制")

    }

    PSegLine {
        x:10
        y:80
        width: parent.width
        height: 10
        tag: qsTr("阵列数量")
    }


    JInput_Suffix {
        x: 10
        y: 100
        height: 40
        tag: qsTr("行数")
//        tfontsize: 23
        width: 289
        suffix: ""
        para_name: "m_nArrayRowNum"
    }

    JInput_Suffix {
        x: 300
        y: 100
        height: 40
//        tfontsize: 23
        width: 289
        tag: qsTr("列数")
        suffix: ""
        para_name: "m_nArrayColumnNum"
    }


    PSegLine {
        x:10
        y:150
        width: parent.width
        height: 10
        tag: qsTr("偏移量")
    }

    JRadioButton{
        x:52
        y:189
        width:247
        height:50
        cell_width: 100
        cell_height: 50
        tspace: 20
        text_size: 16
        bk_color: "#00000000"
        radio_border_color:"gray"
        radio_sel_color: "black"
        para_name: "m_nArraySpaceType"
        models: [("偏移"),("间距")]
        onClick: {
            var array_type = cpp_para.try_get_para("m_nArraySpaceType","0")
            array_type = parseInt(array_type)
            if(array_type===0){//偏移
                row_size.visible = false
                column_size.visible = false
                row_offset.visible = true
                column_offset.visible = true

            }
            else{
                row_size.visible = true
                column_size.visible = true
                row_offset.visible = false
                column_offset.visible = false

            }
        }
    }

    JInput_Suffix {
        id: row_size
        x: 12
        y: 259
        height: 40
        width: 289
        tag: qsTr("行间距")
        suffix: ""
        para_name: "m_dArrayRowSpace"
        Component.onCompleted: {
            var array_type = cpp_para.try_get_para("m_nArraySpaceType","0")
            array_type = parseInt(array_type)
            if(array_type===0){//偏移
                row_size.visible = false
            }
            else{
                row_size.visible = true
            }
        }

    }
    JInput_Suffix {
        id:column_size
        x: 302
        y: 262
        height: 40
        width: 289
        tag: qsTr("列间距")
        suffix: ""
        para_name: "m_dArrayColumnSpace"
        Component.onCompleted: {
            var array_type = cpp_para.try_get_para("m_nArraySpaceType","0")
            array_type = parseInt(array_type)
            if(array_type===0){//偏移
                column_size.visible = false
            }
            else{
                column_size.visible = true
            }
        }
    }

    JInput_Suffix {
        id: row_offset
        x: 12
        y: 259
        height: 40
        width: 289
        tag: qsTr("行间隙")
        suffix: ""
        para_name: "m_dArrayRowOffset"
        Component.onCompleted: {
            var array_type = cpp_para.try_get_para("m_nArraySpaceType","0")
            array_type = parseInt(array_type)
            if(array_type===0){//偏移
                row_offset.visible = true
            }
            else{
                row_offset.visible = false
            }
        }

    }
    JInput_Suffix {
        id:column_offset
        x: 302
        y: 262
        height: 40
        width: 289
        tag: qsTr("列间隙")
        suffix: ""
        para_name: "m_dArrayColumnOffset"
        Component.onCompleted: {
            var array_type = cpp_para.try_get_para("m_nArraySpaceType","0")
            array_type = parseInt(array_type)
            if(array_type===0){//偏移
                column_offset.visible = true
            }
            else{
                column_offset.visible = false
            }
        }
    }

    PSegLine {
        x:10
        y:333
        width: parent.width
        height: 10
        tag: qsTr("行方向")
    }
    JRadioButton{
        x:52
        y:393
        width:228
        height:59
        cell_width: 100
        cell_height: 50
        tspace: 20
        text_size: 16
        bk_color: "#00000000"
        radio_border_color:"gray"
        radio_sel_color: "black"
        para_name: "m_nArrayRowDir"
        models: [("向上"),("向下")]
    }

    PSegLine {
        x:3
        y:447
        width: parent.width
        height: 10
        tag: qsTr("列方向")
    }
    JRadioButton{
        x:52
        y:511
        width:218
        height:49
        cell_width: 100
        cell_height: 50
        tspace: 20
        text_size: 16
        bk_color: "#00000000"
        radio_border_color:"gray"
        radio_sel_color: "black"
        para_name: "m_nArrayColumnDir"
        models: [("向左"),("向右")]
    }



    JButton_Text {
        x:260
        y: 600
        width: 100
        height: 30
        radius: 2
        btn_text: qsTr("确认")
        font_pSize:16*dShowRatio_W
        onClick: {
            cpp_tool.send_cmd("CadMgr2D","Qml#make_array##rectangle")
            rect.destroy()

        }
    }

    JButton_Text {
        x:383
        y: 600
        width: 100
        height: 30
        radius: 2
        btn_text: qsTr("取消")
        font_pSize:16
        onClick: {
            rect.destroy()
        }
    }






}
