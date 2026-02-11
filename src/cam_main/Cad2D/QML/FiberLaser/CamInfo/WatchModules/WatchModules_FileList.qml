import QtQuick 2.12
import QtQuick.Controls 2.2
import Qt.labs.folderlistmodel 2.1
import JHQML 1.0
import YS.Cad2D 1.0

Popup {
    id: popWindow

    property var iSearchHeight: 20

    property var iPressedX: 0
    property var iPressedY: 0

    implicitWidth: 1024
    implicitHeight: 600
    x: (parent.width-width)*0.5
    y: (parent.height-height)*0.5
    visible: true
    modal: true
    closePolicy: Popup.NoAutoClose

    //anchors.centerIn: parent

    background: Rectangle//背景层
    {
        anchors.fill: parent
        color: "#373737"
        border.color: "#808080"
        border.width: 1

        //标题栏
        Rectangle
        {
            id: title
            x: 1
            y: 1
            width: parent.width - 2
            height: 35
            color: "#272727"

            MouseArea
            {
                //hoverEnabled: true
                focus: true
                anchors.fill: parent
                property point clickPos: "0,0"

                onPressed:
                {
                    //                bPressed = true
                    iPressedX = mouse.x
                    iPressedY = mouse.y
                    console.log(iPressedX)
                    console.log(iPressedY)

                    clickPos  = Qt.point(mouse.x,mouse.y)
                    popWindow.forceActiveFocus()

                }
                onPositionChanged: {
                    // 计算新位置
                    var delta = Qt.point(mouse.x-clickPos.x, mouse.y-clickPos.y)
                    popWindow.x += delta.x
                    popWindow.y += delta.y

                }

                onReleased:
                {
                    //                bPressed = false
                }
            }
        }
        //按钮栏
        CamButton_Normal
        {
            id: btnBack
            width: 36
            height: 36
            anchors.left: title.left
            anchors.leftMargin: 6
            anchors.top: title.bottom
            anchors.topMargin: 6

            strText: "←"
        }

        CamButton_Normal
        {
            id: btnForward
            width: 36
            height: 36
            anchors.left: btnBack.right
            anchors.leftMargin: 4
            anchors.top: btnBack.top

            strText: "→"
        }

        CamButton_Normal
        {
            id: btnSearch
            width: 36
            height: 36
            anchors.left: btnForward.right
            anchors.leftMargin: 4
            anchors.top: btnForward.top

            strText: "🔍"

            onBtnClicked:
            {
                if(searchBack.visible)
                {
                    searchBack.visible = false
                    watchBack.anchors.top = pathBack.bottom
                }
                else
                {
                    searchBack.visible = true
                    watchBack.anchors.top = searchBack.bottom
                }
            }
        }

        //路径栏
        Rectangle
        {
            id: pathBack
            anchors.left: btnBack.left
            anchors.top: btnBack.bottom
            anchors.topMargin: 6
            width: parent.width - 12
            height: 20

            color: "#373737"
            border.color: "#A3A3A3"

            Text
            {
                id: textPath
                anchors.fill: parent
                anchors.leftMargin: 5
                verticalAlignment: Text.AlignVCenter

                font.pixelSize: 14
                font.family: "黑体"
                color: "#FFFFFF"
                text: "F:\\Folder1\\Folder2\\Folder3\\"
            }
        }

        //搜索栏
        Rectangle
        {
            id: searchBack
            anchors.left: pathBack.left
            anchors.top: pathBack.bottom
            anchors.topMargin: 6
            width: parent.width - 12
            height: iSearchHeight

            visible: false

            color: "#373737"
            border.color: "#A3A3A3"

            TextEdit
            {
                id: editSearch
                anchors.fill: parent
                anchors.leftMargin: 5
                verticalAlignment: Text.AlignVCenter
                selectByMouse: true

                font.pixelSize: 14
                font.family: "黑体"
                color: "#FFFFFF"
                text: "test.dxf"
            }
        }

        //文件列表 + 预览
        Rectangle
        {
            id: watchBack

            anchors.left: pathBack.left
            anchors.top: pathBack.bottom
            anchors.topMargin: 6
            anchors.bottom: btnOk.anchors.top
            anchors.bottomMargin: 6
//            x: pathBack.left
//            y: pathBack.bottom + 6
//            height: parent.height - 36 - 36 - 12
            width: title.width - 12

            Rectangle
            {
                id: fileList
                anchors.left: parent.left
                anchors.top: parent.top
                width: parent.width / 3
                height: parent.height

                color: "#373737"
                border.color: "#808080"
                border.width: 1

                ListView
                {
                    id: fileListView

                    anchors.fill: parent
                    anchors.margins: 1
                    clip: true

                    property var iItemMouseX: 0
                    property var iItemMouseY: 0

                    model: FolderListModel
                    {
                        id: folderModel
                        folder: "file:///C:/Windows/"
                        nameFilters: ["*"]
                        showDirs: true
                        showDirsFirst: true
                    }

                    property var iLastIndex: currentIndex

                    delegate: CamButton_Normal
                    {
                        height: 16
                        width: parent.width
                        bAllowChoose: true

                        alignText: 0
                        colorBorderNormal: "#537756"

                        strText: fileName

                        onBtnClicked:
                        {
                            if(fileListView.currentIndex !== -1)
                            {
                                var lastBtn = fileListView.currentItem
                                lastBtn.resetButtonStyle(false)
                            }
                            fileListView.currentIndex = index
                        }
                    }
                }
            }

            YSCad2D
            {
                id:twatch_cad
                name: "watch"

                anchors.left: fileList.right
                anchors.top: fileList.top
                width: parent.width - parent.width / 3
                height: parent.height

                fillColor: "lightgray"

                property var index: 1

                Component.onCompleted:
                {
                    console.log(width)
                    console.log("qml Cad Name:", name)
                    init(name)

                    m_para.cur_name_text = name
                    cpp_main.send_cmd("cad_2d","Qml##import_file_cad_name##"+name+"##item")
                }
            }
        }
        //确定取消区域

        CamButton_Normal
        {
            id: btnOk

            width: 54
            height: 36
            anchors.right: btnCancel.left
            anchors.rightMargin: 8
            anchors.top: btnCancel.top
            anchors.bottomMargin: 6

            strText: "确定"

            onBtnClicked:
            {
                //加载文件

                //加载文件后
                cpp_tool.send_cmd("cad_2d","Qml##remove_cad##"+twatch_cad.name)
                popWindow.close()

            }
        }

        CamButton_Normal
        {
            id: btnCancel

            width: 54
            height: 36
            anchors.right: parent.right
            anchors.rightMargin: 6
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 6

            strText: "取消"

            onBtnClicked:
            {
                cpp_tool.send_cmd("cad_2d","Qml##remove_cad##"+twatch_cad.name)
                popWindow.close()
            }
        }
    }

    function setCurrentSelectFile(iIndex)
    {
        fileListView.currentIndex = iIndex
        var lastBtn = fileListView.currentItem
        lastBtn.resetButtonStyle(true)
    }
//    // 本地和U盘切换
//    JTabBar {
//        id: tabbar
//        x: 1; y: 1;
//        width: (parent.width-2)*dShowRatio_W
//        height: 45*dShowRatio_H

//        JTabButton{
//            width: (tabbar.width-45)*dShowRatio_W
//            height: 45*dShowRatio_H
//            btn_text: qsTr("文件名列表")
//        }


////        JTabButton{
////            width: tabbar.width*0.5
////            height: 45
////            x: tabbar.width*0.5+1
////            btn_text: qsTr("U盘")
////        }
//    }
//    JColor_Icon{ //导入文件
//        anchors.right: parent.right

//        width: 45*dShowRatio_Min
//        height: 45*dShowRatio_Min
//        icon_src: "qrc:/Image/FilePage/lastdir.png"
//        icon_normal_color: "#9ac6ff"
//        tips: qsTr("上一级")
//        tips_pos: 1
//        onClick: {
//            cpp_tool.send_cmd("CadMgr2D","show_lastdir")
//        }
//    }
//    SwipeView {
//        id: swipeView
//        y: 50*dShowRatio_H
//        x: 1*dShowRatio_W
//        width: parent.width-2*dShowRatio_W
//        height: parent.height-51*dShowRatio_H
//        clip: true

//        currentIndex: tabbar.currentIndex
//        onCurrentIndexChanged: tabbar.check(currentIndex)

//        LocalFilePage { id: localFile }
//        //UDiskFilePage { id: udiskFile }

//    }

//    Timer {
//        id: load_timer
//        interval: 1
//        running: false
//        repeat: false
//        onTriggered: {
//            if(curfile.indexOf(".dxf")!==-1){
//                cpp_tool.send_cmd("CadMgr2D","Qml#piece_readfile##"+curfile)
//                console.log("读dxf文件", curfile)

//            }
//            else if(curfile.indexOf(".ai")!==-1){
//                cpp_tool.send_cmd("CadMgr2D","Qml#piece_readfile##"+curfile)
//                console.log("读ai文件", curfile)

//            }
//            else if(curfile.indexOf(".yzt")!==-1){
//                cpp_tool.send_cmd("CadMgr2D","readUdisk#"+curfile)
//                console.log("读yzt文件", curfile)
//            }
//            else if(curfile.indexOf(".plt")!==-1){
//                cpp_tool.send_cmd("CadMgr2D","dxf_thumbnali#"+curfile)
//                console.log("读plt文件", curfile)
//            }
//            else if(curfile.indexOf(".jpg")!==-1){
//                cpp_tool.send_cmd("CadMgr2D","dxf_thumbnali#"+curfile)
//                console.log("读jpg文件", curfile)
//            }
//            else if(curfile.indexOf(".bmp")!==-1){
//                cpp_tool.send_cmd("CadMgr2D","dxf_thumbnali#"+curfile)
//                console.log("读bmp文件", curfile)
//            }
//            else if(curfile.indexOf(".png")!==-1){
//                cpp_tool.send_cmd("CadMgr2D","dxf_thumbnali#"+curfile)
//                console.log("读png文件", curfile)
//            }
//        }
//    }


//    function fresh_files(){
//        localFile.fresh_file()
//        //udiskFile.fresh_file()
//    }

//    // 加载某个具体文件
//    function set_curfile(filename){
//        console.log("设置当前文件", filename)
//        curfile = filename
////        m_para.currentName = filename
////        var title = m_para.software_name+("  -  ")
////        m_para.software_title = title + m_para.currentName

//        // 显示导图界面
//        waitpage.visible = true
//        // 加载预览图
//        load_timer.start()
//    }
//    function set_curfloder(filename){
//        curfile = filename
//        cpp_tool.send_cmd("CadMgr2D","changedir#"+curfile)

//    }

//    function set_curname(filename){
//        console.log("设置当前文件", filename)
//        m_para.currentName = filename
//        var title = m_para.software_name+("  -  ")
//        m_para.software_title = title + m_para.currentName

//    }

//    function load_file() {
//        console.log("需要导入文件:", curfile)
//        var base_path = cpp_para.try_get_para("m_strImportPath","D:/")

////        cpp_tool.send_cmd("CadMgr2D","input_thumbnali#"+base_path+"/"+m_para.currentName+"#"+m_para.currentName)
//        cpp_tool.send_cmd("CadMgr2D","input_thumbnali#"+base_path+m_para.currentName+"#"+m_para.currentName)
////        sender.triggle_click() //模拟按钮被点击
////        sender.resetImage()
//        //FilePage.close_filepage()
//        rect.destroy()
//    }

//    function delete_file() {
//        cpp_tool.delete_file(curfile)
//        filePreView.clear_img()
//        fresh_files()
//    }

//    function udisk_to_local(){
//        cpp_tool.copy_file(curfile, localFile.base_path)
//        fresh_files()
//    }

//    function local_to_udisk(){
//        cpp_tool.copy_file(curfile, udiskFile.base_path)
//        fresh_files()
//    }
//    Connections {
//        target: cpp_signal
//        onQml_fresh_parameter:{
//            fresh_files()
//        }
//    }

}
