import QtQuick 2.9
import QtQuick.Controls 2.2
import JHQML 1.0


Rectangle {
    id: item_root
    property var colorR: 55
    property var colorG: 55
    property var colorB: 55
    property var bkColor: Qt.rgba(colorR/255, colorG/255, colorB/255, 1)
    color: bkColor
    border.color: "gray"
    border.width: 0
    property var cellHeight: 70
    property var cellWidth: 60
    property var font_size: 15
    Flow {
        y: 10
        x:10
        width: 60
        spacing: 8
        anchors.horizontalCenter: parent.horizontalCenter
        JButton_Icon3 {
            id: save_btn
            width: cellWidth
            height: cellHeight
            checkable:false
            font_pSize: font_size
            icon_src: "qrc:/VisionCad2D/FiberLaser/Image/nest/save.png"
            icon_src_checked: "qrc:/VisionCad2D/FiberLaser/Image/nest/save.png"
            image_size:32
            show_bk:false
            tag_normal_color: "white"
            tag_checked_color: "white"
            tag: qsTr("修改生效")
            onClick: {
                cpp_tool.send_cmd("VisionCad2D","Qml##template##save_edit");
            }
        }
        JButton_Icon3 {
            id:export_btn
            width: cellWidth
            height: cellHeight
            checkable:false
            font_pSize: font_size
            icon_src: "qrc:/VisionCad2D/FiberLaser/Image/nest/export.png"
            icon_src_checked: "qrc:/VisionCad2D/FiberLaser/Image/nest/export.png"
            image_size:32
            show_bk:false
            tag_normal_color: "white"
            tag_checked_color: "white"
            tag: qsTr("导出图形")
            onClick: {
                cpp_tool.send_cmd("VisionCad2D","Qml##template##send_data_process")
                popWindow.close()
            }
        }
        JButton_Icon3 {
            id: exit_btn
            width: cellWidth
            height: cellHeight
            font_pSize: font_size
            icon_src: "qrc:/VisionCad2D/FiberLaser/Image/nest/exit.png"
            image_size:32*dShowRatio_Min
            show_bk:false
            tag_normal_color: "white"
            tag_checked_color: "white"
            tag: qsTr("退出编辑")
            onClick: {
                cpp_tool.send_cmd("VisionCad2D","Qml##template##exit_edit");
            }
        }
        JButton_Icon3 {
            id: close_btn
            width: cellWidth
            height: cellHeight
            font_pSize: font_size
            icon_src: "qrc:/VisionCad2D/FiberLaser/Image/nest/close.png"
            image_size:32*dShowRatio_Min
            show_bk:false
            tag_normal_color: "white"
            tag_checked_color: "white"
            tag: qsTr("关闭页面")
            onClick: {

                cpp_tool.send_cmd("VisionCad2D","Qml##template##close_nest");
                popWindow.close()

            }
        }


    }


}
