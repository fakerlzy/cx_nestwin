import QtQuick 2.8
import QtQuick.Controls 2.2
import JHQML 1.0
import QtGraphicalEffects 1.0
import "./Tool"
//import "../../Tools"

JWidget {
    id: rect
    title_text: qsTr("工艺处理")
    width: 700*dShowRatio_W
    height: 600*dShowRatio_H

    property var curve_index    //记录传入层的序号
    property var curve_color:"white"    //记录传入图元的颜色
    property var tech_index //对应的工艺类型索引
    property var layer_colors :["#00000000","#00000000","#00000000","#00000000","#00000000","#00000000",
                                "#00000000","#00000000","#00000000","#00000000","#00000000","#00000000"]
    property var tab_btn_width: 40*dShowRatio_W
    property var tab_btn_space: 5*dShowRatio_H
    property var pack:"激光宝盒" //材质
    property var material:"复印纸0mm" //材质
    property var tech:"Engraving" //工艺

    Component.onCompleted: {
        pack = param_mge.try_get_local_para("m_strPackName","")
        material = param_mge.try_get_local_para("m_strMaterialName","")

    }

    /****************** 工艺包操作部分 *******************/
    YComboBox {
        id: pack_cbox
        x: 8*dShowRatio_W
        y: 34*dShowRatio_H
        width: 250*dShowRatio_W
        height: 30*dShowRatio_H
        text_width: 56*dShowRatio_W
        tag: qsTr("工艺库")
        para_name: "m_strPackName"

        onActivate: {
            texture_cbox.cbox.currentIndex = 0
            pack = param_mge.try_get_local_para("m_strPackName","")
            param_mge.set_local_para("m_strMaterialName", "")
            texture_cbox.onUpdate_all_para()

        }
    }

//    JText{
//        x: 8
//        y: 34
//        width: 250
//        height: 30
//        tag: qsTr("工艺包名称")
//        para_name: "m_strPackName"
//        value: "屹顺工艺库"
//        tfontsize:20
//    }

    JButton_Text {
        x: 302*dShowRatio_W
        y: 34*dShowRatio_H
        width: 80*dShowRatio_W
        height: 30*dShowRatio_H
        btn_text: qsTr("导入工艺包")
        font_pSize: 14*dShowRatio_W
        radius: 0
        onClick: {
            param_mge.importTechFile()
        }
    }

    JButton_Text {
        x: 403*dShowRatio_W
        y: 34*dShowRatio_H
        width: 80*dShowRatio_W
        height: 30*dShowRatio_H
        btn_text: qsTr("导出工艺包")
        font_pSize: 14*dShowRatio_W
        radius: 0
        onClick: {
            param_mge.exportTechFile()
        }
    }

    JButton_Text {
        x: 503*dShowRatio_W
        y: 34*dShowRatio_H
        width: 80*dShowRatio_W
        height: 30*dShowRatio_H
        btn_text: qsTr("从终端读取")
        font_pSize: 14*dShowRatio_W
        radius: 0
        onClick: {
            param_mge.getTechFileFromArm()
        }
    }
    JButton_Text {
        x: 603*dShowRatio_W
        y: 34*dShowRatio_H
        width: 80*dShowRatio_W
        height: 30*dShowRatio_H
        btn_text: qsTr("下载到终端")
        font_pSize: 14*dShowRatio_W
        radius: 0
        onClick: {
            param_mge.tranTechFileToArm()
        }
    }
    /****************** 选择材质和工艺类型部分 *******************/
    YComboBox {
        id: texture_cbox
        x: 8*dShowRatio_W
        y: 68*dShowRatio_H
        width: 250*dShowRatio_W
        height: 30*dShowRatio_H
        text_width: 56*dShowRatio_W
        tag: qsTr("材质名称")
        para_name: "m_strMaterialName"
        onActivate:{
            material = param_mge.try_get_local_para("m_strMaterialName","")

            param_mge.set_local_para("m_strTechName", "")
            techtype_cbox.onUpdate_all_para()
            techtype_cbox.cbox.currentIndex = 0
            tech = techtype_cbox.cbox_model[0]
            param_mge.set_local_para("m_strTechName", tech)

        }

    }

//    TComboBox {
//        id: techtype_cbox
//        x: 370
//        y: 68
//        width: 250
//        height: 30
//        text_width: 56
//        tag: qsTr("工艺类型")
//        para_name: "tech"
//        onIndexChange: cpp_tool.send_cmd("TechLib", "update_tech")
//    }
    YComboBox {
        id: techtype_cbox
        x: 302*dShowRatio_W
        y: 68*dShowRatio_H
        width: 191*dShowRatio_W
        height: 30*dShowRatio_H
        text_width: 56*dShowRatio_W
        tag: qsTr("工艺类型")
        para_name: "m_strTechName"
        onActivate: {
            tech = cbox.displayText
            param_mge.set_local_para("m_strTechName", tech)
            if(cbox.displayText==="Engraving"){//qsTr("Engraving")
                engTechChoose.visible = true
                cutTechChoose.visible = false
                knifeTechChoose.visible = false

            }
            else if(cbox.displayText==="LaserCut"){//qsTr("切割")
                engTechChoose.visible = false
                cutTechChoose.visible = true
                knifeTechChoose.visible = false
            }
            else if(cbox.displayText==="KnifeCut"){//qsTr("刀切")
                engTechChoose.visible = false
                cutTechChoose.visible = false
                knifeTechChoose.visible = true
            }
            param_mge.refresh_para()
        }
        Component.onCompleted: {
            onUpdate_all_para()
        }
    }
    JProgressBar{
        id:paraProgress
        x: 503*dShowRatio_W
        y: 67*dShowRatio_H
        width: 176*dShowRatio_W
        height: 30*dShowRatio_H
        value_color: "#0000dd"

        Connections {
            target: cpp_signal
            onUpdate_tech_para_trans_progress:{
                paraProgress.progress_value = value
                if(value===1.0){
                    cpp_para.set_para("m_strMsgTitle",qsTr("图层参数"))
                    cpp_para.set_para("m_strMsgInfo",qsTr("图层参数传输完成"))
                    add_qml("qrc:/Module/myMessageBox.qml",m_dialog)
                }
            }
        }
    }

    /****************** 图层选择与显示部分 *******************/
    Text {
        x: 8*dShowRatio_W
        y: 104*dShowRatio_H
        width: 57*dShowRatio_W
        height: 30*dShowRatio_H
        text: qsTr("选中图层")
//        font.pixelSize: 14
        font.pointSize: 10.5*dShowRatio_Min
        font.family: localFont.name
        verticalAlignment: Text.AlignVCenter
        visible: false
    }

    Rectangle {
        id: sel_layer  //选中图层对应的颜色显示
        x: 68*dShowRatio_W
        y: 104*dShowRatio_H
        width: 80*dShowRatio_W
        height: 30*dShowRatio_H
        border.color: "lightgray"
        border.width: 1
        color: "red"
        visible: false
    }

    JButton_Text {
        x: 161*dShowRatio_W
        y: 104*dShowRatio_H
        width: 80*dShowRatio_W
        height: 30*dShowRatio_H
        radius: 0
        btn_text: qsTr("设为当前")
        font_pSize: 14*dShowRatio_Min
        visible: false
        onClick: {
            // 改变当前界面的颜色显示
            curve_color = sel_layer.color
            // 改变真实数据中的颜色显示
            cpp_tool.send_cmd("CadMgr2D","pen"+curve_color+"#"+curve_index);
        }
    }

    Text {
        x: 370*dShowRatio_W
        y: 104*dShowRatio_H
        width: 57*dShowRatio_W
        height: 30*dShowRatio_H
        text: qsTr("当前图层")
//        font.pixelSize: 14
        font.pointSize: 10.5*dShowRatio_Min
        font.family: localFont.name
        visible: false
        verticalAlignment: Text.AlignVCenter
    }

    Rectangle {
        id: cur_layer  //当前图层对应颜色显示
        x: 429*dShowRatio_W
        y: 104*dShowRatio_H
        width: 80*dShowRatio_W
        height: 30*dShowRatio_H
        //color: curve_color
        border.color: "lightgray"
        border.width: 1
        visible: false
    }

    CheckBox {
        id: checkBox
        x: 515*dShowRatio_W
        y: 104*dShowRatio_H
        width: 108*dShowRatio_W
        height: 30*dShowRatio_H
        text: qsTr("是否输出")
//        font.pixelSize: 14
        font.pointSize: 10.5*dShowRatio_Min
        font.family: localFont.name
        visible: false
    }

    Rectangle {
        x: 627*dShowRatio_W
        y: 69*dShowRatio_H
        width: 65*dShowRatio_W
        height: 65*dShowRatio_H
        border.width: 1
        color: cur_layer.color
        visible: false

        Image {
            id: small_image  //缩略图
            anchors.fill: parent
            fillMode: Image.PreserveAspectFit
            source: ""//"image://cppimg/"+curve_index
        }
        ColorOverlay {
            anchors.fill: small_image
            source:       small_image
            color:        curve_color
        }
    }


    CutLayerParaPage{
        id: cutTechChoose
        x: 3*dShowRatio_W
        y: 104*dShowRatio_H
        width: 695*dShowRatio_W
        height: 490*dShowRatio_H
        page_tech: "LaserCut"
        visible: false

    }
    EngLayerParaPage{
        id: engTechChoose
        x: 3*dShowRatio_W
        y: 104*dShowRatio_H
        width: 695*dShowRatio_W
        height: 490*dShowRatio_H
        page_tech: "Engraving"
        visible: false
    }
    KnifeLayerParaPage{
        id: knifeTechChoose
        x: 3*dShowRatio_W
        y: 104*dShowRatio_H
        width: 695*dShowRatio_W
        height: 490*dShowRatio_H
        page_tech: qsTr("刀切")
        visible: false
    }

    /****************** 笔号选择部分 *******************/



    /****************** 参数显示部分 *******************/
//    ParaShow {
//        id: para_show
//        x: 134
//        y: 104
//        width: 558
//        height: 437
//    }

    /****************** 底部备注部分 *******************/
    Text {
        x: 8*dShowRatio_W
        y: 551*dShowRatio_H
        width: 40*dShowRatio_W
        height: 35*dShowRatio_H
        text: qsTr("备注\r\n信息")
//        font.pixelSize: 16
        font.pointSize: 12*dShowRatio_Min
        verticalAlignment: Text.AlignVCenter
        visible: false
    }

    TextField {
        id: notes
        x: 54*dShowRatio_W
        y: 545*dShowRatio_H
        width: 451*dShowRatio_W
        height: 46*dShowRatio_H
//        font.pixelSize: 14
        font.pointSize: 10.5*dShowRatio_Min
        selectByMouse: true
        wrapMode: Text.WordWrap
        onEditingFinished: {
            notes.focus = false
            tech_tool.set_tech_para("notes", notes.text)
        }
        Component.onCompleted:{
//        notes.text += tech_tool.get_tech_para("notes")
        }
//        Connections {
//            target: cpp_signal
//            onUpdate_para:{//(tname, tvalue)
//                if(tname === "notes"){
//                    notes.text = tech_tool.get_tech_para("notes")
//                }
//            }
//        }
        visible: false
    }

    JButton_Text {
        x: 521*dShowRatio_W
        y: 556*dShowRatio_H
        width: 80*dShowRatio_W
        height: 30*dShowRatio_H
        radius: 0
        btn_text: qsTr("取消")
        font_pSize: 14*dShowRatio_Min
        onClick: {//cpp_tool.send_cmd("TechLib", "techlist#cancel")
            rect.destroy()
        }
        visible: false

    }

    JButton_Text {
        x: 612*dShowRatio_W
        y: 556*dShowRatio_H
        width: 80*dShowRatio_W
        height: 30*dShowRatio_H
        radius: 0
        btn_text: qsTr("确认")
        font_pSize: 14*dShowRatio_Min
        onButtonUp:{//cpp_tool.send_cmd("TechLib", "techlist#save")
            rect.destroy()
        }
        visible: false
    }

}
