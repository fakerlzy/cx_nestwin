import QtQuick 2.9
import QtQuick.Controls 2.2

Item {
    // 软件配置参数
    property var  software_width: 1280
    property var  software_height: 800
    property var  software_title: SOFTWARE+"程序"
    property var  software_version: "1.38.1014"  //第一段大版本底层框架改动  第二段增加新功能  第三段修bug
    property var  qml_src: "qrc:/"+SOFTWARE+"/Module/MainFrame.qml"
    property bool isShowDebugWindow: false
    property bool isShowMax: false

    property var mainwin: ""
    property var import_file_type: 3 //标记当前预览窗口的作用  0.导入零件 1.导入板材 2.导入矢量模板 3.导入Process图形
    property var file_mge_open_std: 0 //记录文件导入界面打开的状态
    //4.导入NestCad2D  5.导入VisionCad2D  6.processCad页面的打开功能
    // CAD控件需要使用到的东西
    property var pen_color: cpp_main.get_ini_para("Color_0")  //CAD控件的默认画笔颜色
    property var pen_color_index
    property int cad_creat_index: 0
    property int cad_max_num: 0
    property var cur_name_text: ""
    property var user_name: ""

    property bool property_enabled: false
    property var  property_items:   [false, true, false, false, false,false,false,false]

    /*************************** 层管理器里面内容 *******************************/
    property alias layer_items: layer_items //图元的数据
    property alias template_items: template_items //视觉模板
    property alias part_items : part_items //零件库
    property alias board_items : board_items //板材件库
    property alias result_items : result_items //排样结果
    property var layernum: 24

    ListModel {
        id: layer_items
    }
    ListModel {
        id: element_items
    }
    ListModel{
        id: template_items
    }
    ListModel{
        id: part_items
    }
    ListModel{
        id: board_items
    }
    ListModel{
        id: result_items
    }

    Connections {
        target: cpp_signal
        // 进行图元的增删改
        onCurve_clearall: {
            element_items.clear()
        }
        onCurve_add: { //ttype, nlayer, tcolor, strTechName, nSort,nFillStd, tindex
            var obj = {
                "mtype":  ttype,
                "mlayer": nlayer,
                "mcolor": tcolor,
                "mtechname":strTechName,
                "mdrawIndex":nSort,
                "mfillstd":nFillStd,
                "drawtype": nDrawType,
                "techIndex":nTechIndex,
                "isSelect": false
                //"timage":"image://cppimg/"+nSort
            }
            if(tindex === -1){
                element_items.append(obj)
            }
            else {
                element_items.set(tindex, obj)
            }
        }
        onCurve_delete: { // tindex
            element_items.remove(tindex)
        }

        onLayer_clearall:{
            layer_items.clear()
        }

        onLayer_add:{
            var obj = {
                "mlayer": nlayer,
                "mcolor": tcolor,
                "mtechname": strTechName,
                "techIndex":nTechIndex,
                "mdrawIndex": nSort,
                "isSelect": bSelect,
                "isVisible": nVisible
            }
            if(tindex === -1){
                layer_items.append(obj)
            }
            else {
                layer_items.set(nSort, obj)
            }
        }
        onLayer_delete:{
            layer_items.remove(tindex)
        }
        onTemplate_clearall:{
            template_items.clear()
        }
        onTemplate_add:{//nEnableAllMirror,nChangeShape,strPieceName,nPieceIndex,nLimitAngle,bSelect,tindex
            var obj = {
              "nEnableProcess": nEnableProcess,
              "nEnableAllMirror": nEnableAllMirror,//左右脚
              "nMustMirror": nMustMirror,//强制镜像
              "nChangeShape": nChangeShape,//启用微变形
              "strTemplateName": strTemplateName,//裁片名称
              "nTemplateIndex":nTemplateIndex,//裁片编号
              "nLimitAngle": nLimitAngle,//启用匹配角度限制
              "bSelect": bSelect,//是否选中，用于判断是否用于生成模版
              "timage":"image://process_template_img/template_lib##"+nTemplateIndex
          }
          if(tindex === -1){
              template_items.append(obj)
          }
          else {
              template_items.set(nTemplateIndex, obj)
          }
        }
        onTemplate_delete:{
            template_items.remove(tindex)
        }

        onPart_clearall:{
            part_items.clear()
        }
        onPart_add:{//int nNestTotalNum, int nNestRemainNum, int nPartIndex, QString strPartName, bool bSelect, int tindex)
            var obj = {
                "nNestTotalNum":nNestTotalNum,
                "nNestRemainNum":nNestRemainNum,
                "nPartIndex":nPartIndex,
                "strPartName":strPartName,
                "strSize":strSize,
                "bSelect":bSelect,
                "timage":"image://nestcad_nest_img/part_lib##"+nPartIndex
            }
            if(tindex === -1){
                part_items.append(obj)
            }
            else {
                part_items.set(nPartIndex, obj)
            }

        }
        onPart_delete:{
            part_items.remove(tindex)
        }



        onBoard_clearall:{
            board_items.clear()
        }
        onBoard_add:{//int nNestTotalNum, int nNestRemainNum, int nBoardIndex, QString strBoardName, bool bSelect, int tindex)
            var obj = {
                "nNestTotalNum":nNestTotalNum,
                "nNestRemainNum":nNestRemainNum,
                "nBoardIndex":nBoardIndex,
                "strBoardName":strBoardName,
                "strSize":strSize,
                "bSelect":bSelect,
                "timage":"image://nestcad_nest_img/board_lib##"+nBoardIndex
            }
            if(tindex === -1){
                board_items.append(obj)
            }
            else {
                board_items.set(nBoardIndex, obj)
            }

        }
        onBoard_delete:{
            board_items.remove(tindex)
        }


        onResult_clearall:{
            result_items.clear()
        }
        onResult_add:{//int nNestTotalNum, int nNestRemainNum, int nResultIndex, QString strResultName, bool bSelect, int tindex)
            var obj = {
                "nNestExportTimes":nNestExportTimes,
                "nNestRemainNum":nNestRemainNum,
                "nResultIndex":nResultIndex,
                "strResultName":strResultName,
                "strSize":strSize,
                "bSelect":bSelect,
                "timage":"image://nestcad_nest_img/result_lib##"+nResultIndex
            }
            if(tindex === -1){
                result_items.append(obj)
            }
            else {
                result_items.set(nResultIndex, obj)
            }

        }
        onResult_delete:{
            result_items.remove(tindex)
        }

        // 进行属性栏的改动
        onProperty_type: { // ttype
            if(ttype === "null"){
                //0.文字编辑 1.曲线变换 2.快捷变换 3.位图 4.视觉 5.曲线工艺 6.对齐 7.显示
                property_items = [ false, true, false, false, false,false,false,false]
                m_para.property_enabled = false
            }
            else {
                if(ttype === "vector"){
                    property_items = [ false, true,true,  false, false, true,true,true]
                }
                else if(ttype === "text"){
                    property_items = [ true, false,false, false, false, true,true,true]
                }
                else if(ttype === "bitmap"){
                    property_items = [ false, true, true, true,false, false,true,false]
                }
                else if(ttype==="vision"){
                    property_items = [ false, true, false, false, true,false,false,false]
                }

                m_para.property_enabled = true
            }
        }
    }

    /*************************** 输入键盘 ***************************/
    //    property var isShowKeyBoard: false
    //    property var targetInput: ""
    //    function close_keyboard(){
    //        isShowKeyBoard = false
    //        targetInput = ""
    //    }
    property var isShowKeyBoard: false
    property var isShowMoveKeyBoard: false
    property var enableShowKeyBoard: true
    property var isShowFuncKeyBoard: false
    property var funcKeyBoardName: ""
    property var funcKeyBoardValue: ""
    property var targetInput: ""
    property var targetName: ""
    property var targetIsPasswd: false
    property var keyboard_left: 0
    property var keyboard_top: 0
    property var keyboard_width: 400
    property var keyboard_height: 400
    function close_keyboard(){
        isShowKeyBoard = false
        isShowMoveKeyBoard = false
        targetInput = ""
        targetInput.focus = false
        targetName = ""
        targetIsPasswd = false
    }

    function open_keyboard(){//参数输入弹出位置,输入框位置和尺寸

        isShowMoveKeyBoard = true
    }

}
