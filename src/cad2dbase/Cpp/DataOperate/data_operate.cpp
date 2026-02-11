#include "data_operate.h"

#include "DataBasic/BaseGeoUtil.h"
#include "DataBasic/BaseGeoUtil.h"
#include <DataBasic/ElementEllipse.h>
#include <DataBasic/ElementText.h>
#include <DataAlgorithm/PolygonBridgeAlgo.h>
#include <DataAlgorithm/BusinessUtility.h>
#include <DataAlgorithm/EllipseSplitor.h>

#include <qmath.h>
#include "enhanced_logging.h"

DataOperate::DataOperate(QString id, QString module_id)
{
    qDebug() << "DataOperate Construct" << _id;
    qRegisterMetaType<std::vector<CDraw*>>("std::vector<CDraw*>");
}

DataOperate::~DataOperate()
{
    qDebug() << "DataOperate Release" << _id;
}

void DataOperate::handle_cmd(QString cmd)
{

}

// ************************************ 键鼠操作 *************************************

/** 鼠标左键单击
         * @brief CadMgr2D::mousePressEvent
         * @param event
         */
void DataOperate::mousePressEvent(QMouseEvent* event) {
    //点击CAD空白处，检查是否有需要关闭的qml界面
    //emit m_trans->check_closeQml();
    if (event->button() == Qt::LeftButton) {
        // 选择模式
        if (m_ViewType == VIEWTYPE_SEL) {
            m_draw->isDrawSelectRect = true;
            OnLButtonDownSel(event);
        }
        // 拖动画布模式
        else if (m_ViewType == VIEWTYPE_VIEW) {
            OnLButtonDownView(event);
        }
        // 绘图模式
        else if (m_ViewType == VIEWTYPE_DRAW) {
            OnLButtonDownDraw(event);
            update();
        }
        //节点编辑
        else if (m_ViewType == VIEWTYPE_PTEDIT) {
            m_draw->isDrawSelectRect = true;
            OnLButtonDownEdit(event);
        }
        else if (m_ViewType == VIEWTYPE_ORDER) {
            OnLButtonDownSort(event);
        }
    }
    else if (event->button() == Qt::RightButton) {
        //        // 选择模式
        if (m_ViewType == VIEWTYPE_SEL) {
            //            OnRButtonDownSel(event);

            //            // 拖动画布模式
            //            m_ViewType_tmp = m_ViewType;

            //            m_ViewType=VIEWTYPE_VIEW;
            //            if(m_ViewType==VIEWTYPE_VIEW) {
            //                OnLButtonDownView(event);
            //            }
        }
        // 拖动画布模式
        else if (m_ViewType == VIEWTYPE_VIEW) {
            OnRButtonDownView(event);
        }
        // 绘图模式
        else if (m_ViewType == VIEWTYPE_DRAW) {
            OnRButtonDownDraw(event);
        }
        //节点编辑
        else if (m_ViewType == VIEWTYPE_PTEDIT) {
            m_draw->isDrawSelectRect = false;
            OnRButtonDownEdit(event);
        }
        else if (m_ViewType == VIEWTYPE_ORDER) {
            OnRButtonDownSort(event);
        }
    }
    else if (event->button() == Qt::MiddleButton) {
        // 选择模式
        if (m_ViewType == VIEWTYPE_SEL) {
            // 拖动画布模式
            m_ViewType_tmp = m_ViewType;

            m_ViewType = VIEWTYPE_VIEW;
            OnLButtonDownView(event);
        }
    }
    // 刷新界面的绘制
    //update();
}

/** 鼠标左键按下移动
         * @brief CadMgr2D::mouseMoveEvent
         * @param event
         */
void DataOperate::mouseMoveEvent(QMouseEvent* event) {
    // 选择模式
    if (m_ViewType == VIEWTYPE_SEL) {
        OnMouseMoveSel(event);
        update();
    }
    // 拖动画布模式
    else if (m_ViewType == VIEWTYPE_VIEW) {
        OnMouseMoveView(event);
        update();
    }
    // 绘图模式
    else if (m_ViewType == VIEWTYPE_DRAW) {
        OnMouseMoveDraw(event);
    }
    //节点编辑
    else if (m_ViewType == VIEWTYPE_PTEDIT) {
        OnMouseMoveEdit(event);
        update();
    }
    // 刷新界面的绘制
    //update();

    //界面显示鼠标坐标
    QVariantList tlist;
    tlist.append(m_source->m_KeySts.m_mouseMovePt.x());
    tlist.append(m_source->m_KeySts.m_mouseMovePt.y());
    //emit cad_tool->show_mousePoistion(tlist);
}

/** 鼠标左键双击
         * @brief CadMgr2D::mouseDoubleClickEvent
         * @param event
         */
void DataOperate::mouseDoubleClickEvent(QMouseEvent* event) {
    // 选择模式
    if (m_ViewType == VIEWTYPE_SEL) {
        OnDbLButtonDownSel(event);
    }
    // 拖动画布模式
    else if (m_ViewType == VIEWTYPE_VIEW) {
        OnDbLButtonDownView(event);
    }
    // 绘图模式
    else if (m_ViewType == VIEWTYPE_DRAW) {
        OnDbLButtonDownDraw(event);
    }
    //节点编辑
    else if (m_ViewType == VIEWTYPE_PTEDIT) {
        OnDbLButtonDownEdit(event);
    }
    else if (m_ViewType == VIEWTYPE_ORDER) {
        OnDbLButtonDownSort(event);
    }
    // 刷新界面的绘制
    update();
}
/** 鼠标左键抬起
         * @brief CadMgr2D::mouseReleaseEvent
         * @param event
         */
void DataOperate::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        // 选择模式
        if (m_ViewType == VIEWTYPE_SEL) {
            OnLButtonUpSel(event);
            if (m_ViewSubType != OP_VIEW_RECT) {
                m_draw->isDrawSelectRect = false;
                m_source->m_rect_x = 0;
                m_source->m_rect_y = 0;
                m_source->m_rect_h = 0;
                m_source->m_rect_w = 0;
            }
        }
        // 拖动画布模式
        else if (m_ViewType == VIEWTYPE_VIEW) {
            OnLButtonUpView(event);
        }
        // 绘图模式
        else if (m_ViewType == VIEWTYPE_DRAW) {
            OnLButtonUpDraw(event);
        }
        //节点编辑
        else if (m_ViewType == VIEWTYPE_PTEDIT) {
            OnLButtonUpEdit(event);
            m_draw->isDrawSelectRect = false;
            m_source->m_rect_x = 0;
            m_source->m_rect_y = 0;
            m_source->m_rect_h = 0;
            m_source->m_rect_w = 0;
        }
        else if (m_ViewType == VIEWTYPE_ORDER) {
            QMutexLocker locker(&m_source->_sourct_mutex);
            //m_source->source_lock("mouseReleaseEvent");//lxz
            OnLButtonUpSort(event);
            //m_source->source_unlock("mouseReleaseEvent");//lxz
        }
    }
    else if (event->button() == Qt::RightButton) {
        if (m_ViewType == VIEWTYPE_PTEDIT) {
            OnRButtonUpEdit(event);
        }
        else if (m_ViewType == VIEWTYPE_VIEW) {// 拖动画布模式
            //            OnLButtonUpView(event);
            //            m_ViewType = m_ViewType_tmp;
        }
    }
    else if (event->button() == Qt::MiddleButton) {
        OnLButtonUpView(event);
        m_ViewType = m_ViewType_tmp;
    }
    // 刷新界面的绘制
    //    update();
}
/** 鼠标左右键不按，移动鼠标
         * @brief CadMgr2D::hoverMoveEvent
         * @param event
         */
void DataOperate::hoverMoveEvent(QHoverEvent* event) {
    //    qDebug()<<"捕捉鼠标:"<<event->pos();

    if (m_ViewType == VIEWTYPE_DRAW) {
        //m_source->source_lock("OnHoverMoveDraw");
        OnHoverMoveDraw(event);
        //m_source->source_unlock("OnHoverMoveDraw");
    }
    else if (m_ViewType == VIEWTYPE_SEL) {
        //OnHoverMoveSel(event);
    }
    //节点编辑
    else if (m_ViewType == VIEWTYPE_PTEDIT) {
        OnHoverMoveEdit(event);
    }
    else if (m_ViewType == VIEWTYPE_ORDER) {
        OnHoverMoveSort(event);
    }
    if (/*m_source->m_nMouseHoverEnable || */m_ClipList.size() != 0)
        update();
    else {
        //计算当前点的刷新区域
//        QPoint devPt = QPoint(m_draw->_width, m_draw->_height);
//        QRect devRect = QRect(devPt.x() - 150, devPt.y() - 50, 150, 50);
//        QRegion devRegion = QRegion(devRect);
//        m_source->update_region(devRegion);
    }
    //界面显示鼠标坐标
//    QVariantList tlist;
//    tlist.append(m_source->m_KeySts.m_mouseMovePt.x());
//    tlist.append(m_source->m_KeySts.m_mouseMovePt.y());
    //emit cad_tool->show_mousePoistion(tlist);
}

void DataOperate::hoverEnterEvent(QHoverEvent* event)
{
}

void DataOperate::hoverLeaveEvent(QHoverEvent* event)
{
}
/** 鼠标滚轮消息
         * @brief CadMgr2D::wheelEvent
         * @param event
         */
void DataOperate::wheelEvent(QWheelEvent* event) {
    // 响应鼠标操作
    CadPaintPara* paint_para = m_source->paint_para;
    if (true) {
        // 计算比例参数
        qreal ratio = 1.5;
        qreal s = ratio;
        if (event->delta() < 0) {
            s = 1.0 / ratio;
            if (paint_para->m_scale / ratio < 5 / (100 * DATA_UNIT)) {
                return;
            }
            paint_para->m_scale /= ratio;
        }
        else {
            if (paint_para->m_scale * ratio > 1.5 * (DATA_UNIT / 5000)) {
                return;
            }
            paint_para->m_scale *= ratio;
        }
        // 进行矩阵变换
        QPoint pos1 = paint_para->m_transform.inverted().map(event->pos());//变化前 pos1 对应 pos
        paint_para->m_transform.scale(s, s);
        QPoint pos2 = paint_para->m_transform.inverted().map(event->pos());
        QPoint p = (pos2 - pos1);
        paint_para->m_transform.translate(p.x(), p.y());
        // 设置画笔宽度
        paint_para->m_pen.setWidthF(1 / paint_para->m_scale);
        if (m_source->m_nEnableCatchGridPt == 1) {
            m_source->m_nEnableCreatGridPt = 1;//设置运行创建新的网格节点
        }
    }

    update();
}

void DataOperate::keyPressEvent(QKeyEvent* event)
{
    if (event->modifiers() == Qt::ControlModifier) {
        ElementBase::SetKeyboardCtrl(1);
    }
    if (event->key() == Qt::Key_Escape) {
        //cpp_tool.set_cursor("default")
        //send_cmd("CadMgr2D", "key#ESC");
    }
    else if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_A) {
        //send_cmd("CadMgr2D", "key#CA");
    }
    else if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_C) {
        //send_cmd("CadMgr2D", "key#CC");
    }
    else if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_V) {
        //send_cmd("CadMgr2D", "key#CV");
    }
    else if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_Z) {
        //send_cmd("CadMgr2D", "key#CZ");
    }
    else if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_X) {
        //send_cmd("CadMgr2D", "key#CX");
    }
    else if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_Y) {
        //send_cmd("CadMgr2D", "key#CY");
    }
    else if (event->key() == Qt::Key_Delete) {
        //send_cmd("CadMgr2D", "key#DEL");
    }
    else if (event->key() == Qt::Key_Space) {
        //send_cmd("CadMgr2D", "key#SPACE");
    }
    else if (event->key() == Qt::Key_Left) {
        //send_cmd("CadMgr2D", "key#LEFT");
    }
    else if (event->key() == Qt::Key_Right) {
        //send_cmd("CadMgr2D", "key#RIGHT");
    }
    else if (event->key() == Qt::Key_Up) {
        //send_cmd("CadMgr2D", "key#UP");
    }
    else if (event->key() == Qt::Key_Down) {
        //send_cmd("CadMgr2D", "key#DOWN");
    }
}

void DataOperate::keyReleaseEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape) {
        m_source->m_bManualLeaderLine = false;
        m_source->m_KeySts.nLButtonTimes = 0;
    }

    return;
}

// 触摸操作
/** 单指按下的时候触发，只触发一次
         * @brief CadMgr2D::touch_pressed
         * @param x 触发时，屏幕对应的X坐标（CAD空间像素X）
         * @param y 触发时，屏幕对应的Y坐标（CAD空间像素Y）
         */
void DataOperate::touch_pressed(double x, double y)
{
    qDebug() << "CAD 单指按下 X:" << x << "Y:" << y;
    QPointF localPos(x, y);
    Qt::MouseButtons buttons;
    Qt::KeyboardModifiers modifiers;
    QMouseEvent tevent(QEvent::MouseButtonPress, localPos, Qt::LeftButton, buttons, modifiers);
    mousePressEvent(&tevent);
}

/** 单指按下抬起
         * @brief CadMgr2D::touch_release
         * @param x
         * @param y
         */
void DataOperate::touch_release(double x, double y)
{
    qDebug() << "CAD 触摸松开 X:" << x << "Y:" << y;
    QPointF localPos(x, y);
    Qt::MouseButtons buttons;
    Qt::KeyboardModifiers modifiers;
    QMouseEvent tevent(QEvent::MouseButtonPress, localPos, Qt::LeftButton, buttons, modifiers);
    mouseReleaseEvent(&tevent);
}

/** 双指按下时触发，一直按下一直触发
         * @brief CadMgr2D::touch_double_pressed
         */
void DataOperate::touch_double_pressed()
{
    qDebug() << "CAD 双指按下";
    QPointF localPos(0, 0);
    Qt::MouseButtons buttons;
    Qt::KeyboardModifiers modifiers;
    QMouseEvent tevent(QEvent::MouseButtonPress, localPos, Qt::RightButton, buttons, modifiers);
    mousePressEvent(&tevent);
}

/** 单指不离开屏幕时滑动
         * @brief CadMgr2D::touch_move
         * @param x  单指当前所触摸区域的屏幕X坐标
         * @param y  单指当前所触摸区域的屏幕Y坐标
         */
void DataOperate::touch_move(double x, double y)
{
    qDebug() << "CAD 单指当前移动到达位置 X:" << x << "Y:" << y;
    QPointF localPos(x, y);
    Qt::MouseButtons buttons;
    Qt::KeyboardModifiers modifiers;
    QMouseEvent tevent(QEvent::MouseButtonPress, localPos, Qt::LeftButton, buttons, modifiers);
    mouseMoveEvent(&tevent);
}

/** 双指不离开屏幕时滑动（双指之间间距恒定）
         * @brief CadMgr2D::touch_double_move
         * @param x  双指当前所触摸区域中心点的屏幕X坐标
         * @param y  双指当前所触摸区域中心点的屏幕Y坐标
         */
void DataOperate::touch_double_move(double x, double y)
{
    qDebug() << "CAD 双指当前移动到达位置 X:" << x << "Y:" << y;
    QPointF localPos(x, y);
    Qt::MouseButtons buttons;
    Qt::KeyboardModifiers modifiers;
    QMouseEvent tevent(QEvent::MouseButtonPress, localPos, Qt::LeftButton, buttons, modifiers);
    //画布移动
    OnLButtonDownView(&tevent);
}

/** 双指缩放（双指之间间距在变化，变大distance为正，变小distance为负）
         * @brief CadMgr2D::touch_scale
         * @param distance 双指缩放长度（屏幕的像素个数）
         * @param x  双指当前所触摸区域中心点的屏幕X坐标
         * @param y  双指当前所触摸区域中心点的屏幕Y坐标
         */
void DataOperate::touch_scale(double distance, double x, double y)
{
    if (true) {
        m_nScaleFreq++;
        if (m_nScaleFreq <= 2) {
            return;
        }
        m_nScaleFreq = 0;
        qDebug() << "CAD 双指缩放 距离:" << distance << "缩放中心X:" << x << "缩放中心Y:" << y;
        QPointF pos(x, y);
        int delta = int(distance);
        Qt::MouseButtons buttons;
        Qt::KeyboardModifiers modifiers;

        QWheelEvent tevent(pos, delta, buttons, modifiers);
        wheelEvent(&tevent);
    }
}

void DataOperate::change_style(QString style) {
    LOG_INFO(QString("style = %1").arg(style).toStdString());

    if (!m_source) {
        LOG_ERROR("m_source is null in change_style");
        return;
    }

    SetViewType(VIEWTYPE_DRAW, style);//将鼠标操作设置为绘图模式
    //    elog("draw"+style);
    m_source->m_tCurve = nullptr;
    m_source->m_KeySts.nLButtonTimes = 0;
}

void DataOperate::SetViewType(int tViewtype, QString strSubType)
{
    m_ViewType = tViewtype;
    m_ViewSubType = strSubType;
    ElementBase::SetEnableEditPoint(0);
    //选择模式
    if (m_ViewType == VIEWTYPE_SEL) {
        m_source->set_cursor("default");
    }
    else if (m_ViewType == VIEWTYPE_DRAW) {
        if (strSubType == OP_RECTANGLE || strSubType == OP_ARC_RECTANGLE || strSubType == OP_RUNWAY_RECTANGLE) {
            m_iDrawStep = -1;
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/shape3_cursor.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/shape3_cursor.png");
            }
        }

        else if (m_ViewSubType == OP_SQUARE) {
            m_iDrawStep = -1;
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/shape4_cursor.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/shape4_cursor.png");
            }
        }
        else if (m_ViewSubType == OP_LINE || m_ViewSubType == OP_SINGLE_LINE) {
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/shape9_cursor.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/shape9_cursor.png");
            }
        }
        else if (m_ViewSubType == OP_POLYLINE) {
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/shape1_cursor.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/shape1_cursor.png");
            }
        }
        else if (m_ViewSubType == OP_3PT_ARC) {
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/shape7_cursor.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/shape7_cursor.png");
            }
            m_iDrawStep = -1;
        }
        else if (m_ViewSubType == OP_SCAN_ARC) {
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/shape7_cursor.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/shape7_cursor.png");
            }
            m_iDrawStep = -1;
        }
        else if (m_ViewSubType == OP_CIRCLE) {
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/shape6_cursor.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/shape6_cursor.png");
            }
            m_iDrawStep = -1;
        }
        else if (m_ViewSubType == OP_ELLIPSE) {
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/shape5_cursor.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/shape5_cursor.png");
            }
            m_iDrawStep = -1;
        }
        else if (m_ViewSubType == OP_POLYGON) {
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/shape10_cursor.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/shape10_cursor.png");
            }
            m_iDrawStep = -1;
        }
        else if (m_ViewSubType == OP_SPLINE) {
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/shape2_cursor.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/shape2_cursor.png");
            }
            m_iDrawStep = -1;
        }
        else if (m_ViewSubType == OP_POINT) {
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/shape8_cursor.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/shape8_cursor.png");
            }
            m_iDrawStep = -1;
        }
        else if (m_ViewSubType == OP_TEXT) {
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/cursor3.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/cursor3.png");
            }
            m_iDrawStep = -1;
        }

        else if (m_ViewSubType == OP_ARC_RECTANGLE) {
            m_iDrawStep = -1;
        }
        else if (m_ViewSubType == OP_MEASURE_CURVE)
        {
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/shape11_cursor.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/shape11_cursor.png");
            }
            m_iDrawStep = -1;
        }
        else if (m_ViewSubType == OP_MEASURE_DIST)
        {
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/shape11_cursor.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/shape11_cursor.png");
            }
            m_iDrawStep = -1;
            m_source->m_KeySts.nFlags = 1;
        }
        else if (m_ViewSubType == OP_MODIFY_START)
        {
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/shape13_cursor.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/shape13_cursor.png");
            }
        }
        else if (m_ViewSubType == OP_SET_BRIDGE) {
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/shape17_cursor.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/shape17_cursor.png");
            }
        }
        else if (m_ViewSubType == OP_SET_BREAK_LINE) {//画线裁断
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/shape12_cursor.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/shape12_cursor.png");
            }
        }
        else if (m_ViewSubType == OP_SET_BREAK_POINT) {//打点裁断
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/shape12_cursor.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/shape12_cursor.png");
            }
        }
        else if (m_ViewSubType == OP_SELECT_PROCESS) {
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/shape21_cursor.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/shape21_cursor.png");
            }
        }
        else if (m_ViewSubType == OP_CUT_SURPLUS) {
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/shape18_cursor.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/shape18_cursor.png");
            }
        }
        else if (m_ViewSubType == OP_EXTEND_CURVE) {
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/shape19_cursor.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/shape19_cursor.png");
            }
        }
        else if (m_ViewSubType == OP_CHAMFER) {
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/shape16_cursor.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/shape16_cursor.png");
            }
        }
        else if (m_ViewSubType == OP_MANUAL_COOL_PT) {
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/shape8_cursor.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/shape8_cursor.png");
            }
        }
        else if (m_ViewSubType == OP_SET_STOP_POS) {
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/shape20_cursor.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/shape20_cursor.png");
            }
        }
        else if (m_ViewSubType == OP_SET_MOVE_POS) {
            if (m_source->m_nCursorType == 0) {
                m_source->set_cursor(":/Image/cursor/shape21_cursor.png");
            }
            else {
                m_source->set_cursor(":/Image/cursor_deep/shape21_cursor.png");
            }
        }
    }
    else if (m_ViewType == VIEWTYPE_VIEW) {
        if (m_source->m_nCursorType == 0) {
            m_source->set_cursor(":/Image/cursor/cursor1.png");
        }
        else {
            m_source->set_cursor(":/Image/cursor_deep/cursor1.png");
        }
    }
    else if (m_ViewType == VIEWTYPE_VISION) {
    }
    else if (m_ViewType == VIEWTYPE_PTEDIT) {
        if (m_source->m_nCursorType == 0) {
            m_source->set_cursor(":/Image/cursor/cursor_edit.png");
        }
        else {
            m_source->set_cursor(":/Image/cursor_deep/cursor_edit.png");
        }
        ElementBase::SetEnableEditPoint(1);
    }

    m_source->update_mouse_std(m_ViewType);
}

////////////////////////////////////////////////////////
/// 鼠标框选模式操作
void DataOperate::OnLButtonDownSel(QMouseEvent* event) {
    LOG_INFO(QString("m_ViewSubType = %1").arg(m_ViewSubType).toStdString());

    CadPaintPara* paint_para = m_source->paint_para;
    QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());
    //记录鼠标点击次数，对于绘制图形，不同的点击次数下的绘制动作不同
    m_source->m_KeySts.InitSetMousePoint(logic_point);
    m_source->m_CrossPointList.clear();
    if (m_ViewSubType == OP_COPY) {
        OnCheckCatch(logic_point, event->pos());
        m_source->OnEditPaste(logic_point);
    }
    else if (m_ViewSubType == OP_COPY_IMPORT) {
        OnCheckCatch(logic_point, event->pos());
        m_source->OnEditPaste(logic_point);
        DataSource::ClearClipList();
        //emit update_cur_filename("");
    }
    else if (m_ViewSubType == OP_VIEW_RECT) {
        if (m_iDrawStep == -1) {
            m_source->m_rect_x = logic_point.x();
            m_source->m_rect_y = logic_point.y();
            m_source->m_rect_w = 1;
            m_source->m_rect_h = 1;

            m_source->m_move_x = 0;
            m_source->m_move_y = 0;
            m_iDrawStep = 0;
            QString str, output;
            str.setNum(m_source->m_rect_x);
            output += (str + " ");
            str.setNum(m_source->m_rect_y);
            output += (str + " ");
        }
        else if (m_iDrawStep == 0) {
            CRectEx rc(m_source->m_rect_x, m_source->m_rect_y, m_source->m_rect_w + m_source->m_rect_x, m_source->m_rect_h + m_source->m_rect_y);
            rc.NormalizeRect();
            bool bIntersectRc = false;
            QMutexLocker locker(&m_source->_sourct_mutex);
            //m_source->source_lock("OnLButtonUpSel");//lxz
            for (const auto& pDraw : m_source->GetDrawList()) {
                CRectEx drawRc = pDraw->m_DrawRect;
                CRectEx newRc;
                bIntersectRc = rc.IntersectRect(drawRc, newRc);
                if (bIntersectRc == true) {
                    //m_source->source_unlock();//lxz
                    break;
                }
            }
            //m_source->source_unlock("OnLButtonUpSel");//lxz
            locker.unlock();
            if (bIntersectRc && qAbs(m_source->m_rect_w) > DATA_UNIT && qAbs(m_source->m_rect_h) > DATA_UNIT) {
                m_source->init_rectView(rc);
                m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_NULL);
                if (m_source->m_rect_w != 0) {
                    m_source->m_rect_w = 0;
                    m_source->m_rect_h = 0;
                }
            }
            update();
            m_iDrawStep = -1;
        }
        //dlog(output);
    }
    else if (m_ViewSubType == OP_MODIFY_START) {//此功能只对闭合曲线有效
        //判断是否点击在节点上，在节点上直接把该节点改为起点，点击不再节点上则增加节点并设置为起点

        QPoint dev_point = event->pos();
        QPoint ptLeftTop(dev_point.x() - 4, dev_point.y() - 4);
        QPoint ptRightBottom(dev_point.x() + 4, dev_point.y() + 4);
        QPoint ptLogicLeftTop = paint_para->m_transform.inverted().map(ptLeftTop);
        QPoint ptLogicRightBottom = paint_para->m_transform.inverted().map(ptRightBottom);
        CRectEx rcSel(ptLogicLeftTop, ptLogicRightBottom);

        if (m_nCurHoverIndex != -1 && m_source->m_nMouseHoverEnable == 1) {
            CDraw* pDraw = m_source->GetDrawListNode(m_nCurHoverIndex);
            QMutexLocker locker(&m_source->_sourct_mutex);
            //m_source->source_lock("OnLButtonDownSel");//lxz
            if (pDraw != nullptr) {
                pDraw->ModifyStartPoint(rcSel, logic_point);
                m_source->SetViewType(VIEWTYPE_SEL, "");
                update();
            }
            //m_source->source_unlock("OnLButtonDownSel");
        }
        else if (m_nCurHoverIndex == -1 && m_source->m_nMouseHoverEnable == 0) {//如果鼠标经过不响应图形加粗，则点击时需要判断是否在曲线上
            int nLen = m_source->GetDrawListCount();
            bool blocksel = false;//此变量用于设置锁定只选中一个图形，当一个图形被设置为选中时，后面图形不管是被点中也不会变为选中状态
            //m_source->source_lock("OnLButtonDownSel");
            for (int i = 0; i < nLen; i++) {
                CDraw* pDraw = m_source->GetDrawListNode(i);
                if (pDraw == nullptr) {
                    continue;
                }
                if ((m_source->IsRectSelDraw(rcSel, pDraw, m_source->m_nCalcRectWithoutTech)) != -1 && blocksel == false) {//点击有落在曲线上
                    if (pDraw->m_bMouseOver == false) {//增加此判断条件是为了减少刷新次数，当图形被鼠标经过状态发生变化时才刷新
                        pDraw->SetMouseOver(true);
                        update();
                        blocksel = true;
                    }
                    else {
                        pDraw->SetMouseOver(true);
                        blocksel = true;
                    }
                    m_nCurHoverIndex = i;
                }
                else {
                    if (pDraw->m_bMouseOver == true) {
                        pDraw->SetMouseOver(false);
                        update();
                    }
                    else {
                        pDraw->SetMouseOver(false);
                    }
                }
            }
            //m_source->source_unlock("OnLButtonDownSel");
        }
    }
    else
    {
        bool bNeedUpdate = false;
        //如果点在空白处则设置选中模式子模式为框选状态
        m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_NULL);
        //如果点击位置是某个图标，则切换子模式状态
        OnCheckCatch(logic_point, event->pos());

        //记录鼠标点击次数，对于绘制图形，不同的点击次数下的绘制动作不同
        m_source->m_KeySts.InitSetMousePoint(logic_point);

        QPoint dev_point = event->pos();
        m_source->m_rect_x = logic_point.x();
        m_source->m_rect_y = logic_point.y();
        m_source->m_rect_w = 1;
        m_source->m_rect_h = 1;

        m_source->m_move_x = 0;
        m_source->m_move_y = 0;

        QPoint ptLeftTop(dev_point.x() - 4, dev_point.y() - 4);
        QPoint ptRightBottom(dev_point.x() + 4, dev_point.y() + 4);
        QPoint ptLogicLeftTop = paint_para->m_transform.inverted().map(ptLeftTop);
        QPoint ptLogicRightBottom = paint_para->m_transform.inverted().map(ptRightBottom);
        CRectEx rcSel(ptLogicLeftTop, ptLogicRightBottom);

        m_source->m_ViewSelPoint = 0;
        //若图形已处于选中状态，先判断是否落在拖动点上
        int nSelPt = -1;
        if (m_source->m_SelList.isEmpty()) {
            m_source->m_ViewSelPoint = m_source->IsPtInDragRect(dev_point);
        }
        else
        {
            //判断是否有落在特殊点上
            nSelPt = m_source->HandleSelptPic(rcSel);
            if (nSelPt != -1)
                return;
            //        if(nSelPt ==-1)
            //            ClearAllSelect();
        }

        bool bselNull = true;//如果点击或框选到空白处则清除选中
        QMutexLocker locker(&m_source->_sourct_mutex);
        //m_source->source_lock("OnLButtonDownSel");//lxz
        for (auto pDraw : m_source->GetDrawList()) {
            if (pDraw == nullptr) {
                continue;
            }
            //qDebug() << "鼠标点击耗时" << time.elapsed() << "毫秒";
            if (pDraw->getDrawType() == DRAWTYPE_POINT) {
                if (pDraw->m_DrawRect.PtInRect(logic_point)) {
                    m_source->ClearAllSelect();
                    //点中选中图形
                    m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_MOVE);
                    m_source->m_ViewSelPoint = 5;
                    if (pDraw->isSelected() == false) {
                        m_source->AddSelectDraw(pDraw);
                    }
                    update();
                    //m_source->source_unlock("OnLButtonDownSel");
                    return;
                }
            }
            else {
                if (pDraw->m_DrawRect.PtInRect(logic_point)) {
                    if ((m_source->IsRectSelDraw(rcSel, pDraw, m_source->m_nCalcRectWithoutTech)) != -1) {//点击有落在曲线上
                        if (pDraw->isSelected())
                        {
                            //判断是否落在选中曲线上，用于对图形的移动操作
                            if (false)
                            {
                                //                    ClearSelectDraw(pDraw);
                                bselNull = true;//有落在选中曲线上
                            }
                            else
                            {
                                //点中选中图形
                                m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_MOVE);
                                m_source->m_ViewSelPoint = 5;
                            }
                            update();
                            //m_source->source_unlock("OnLButtonDownSel");
                            return;
                        }
                        else
                        {   //点中未选中的图形
                            if (true)
                            {
                                //如果ctrl按着不放，继续添加，如果没按，先清空
                                if (ElementBase::GetKeyboardCtrl() == 0 && ElementBase::GetKeyboardShift() == 0)
                                {
                                    m_source->ClearAllSelect();
                                }
                                m_source->AddSelectDraw(pDraw);
                                m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_MOVE);

                                if (m_source->m_SelList.size() == 1)
                                {
                                    auto pDraw = m_source->m_SelList.at(0);
                                    if (pDraw->getDrawType() == DRAWTYPE_CURVE) {
                                        Curve* pCurve = (Curve*)pDraw;
                                        if (pCurve)
                                        {
                                            qDebug() << "-----id of selected Curve:" << pCurve->getUid() << "-----";
                                        }
                                    }
                                }

                                bselNull = false;
                                update();
                                break;
                            }
                            else
                            {
                                //ClearAllSelect();
                            }

                            //
                        }
                    }
                    else {//点击未落在图形上
                        if (pDraw->isSelected()) {
                            //判断当前图形是否是字体
                            if (pDraw->getDrawType() == DRAWTYPE_TEXT) {
                                if (pDraw->IsCurveEmpty()) {
                                    //检查发现字体文本为空，则删除该图形
                                    delete pDraw;
                                    m_source->RemoveDrawListNode(pDraw);
                                    m_source->RemoveSelListNode(pDraw);
                                }
                            }
                        }
                        //                    m_source->TellQmlStateChange();
                    }
                }
            }
            //裁片模式
            bool bRes = false;
            if ((pDraw->getDrawType() == DRAWTYPE_GROUP && ElementBase::GetShowPiece() == 1) || pDraw->getDrawType() == DRAWTYPE_DIB) {
                if (pDraw->m_DrawRect.PtInRect(logic_point)) {//鼠标点在图形外框内才再去判断是否再图形内
                    bRes = pDraw->IsPtInCurve(logic_point);
                    if (bRes) {
                        m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_MOVE);
                        if (pDraw->isSelected() == false)
                            m_source->AddSelectDraw(pDraw);
                        bselNull = false;
                    }
                }
            }
        }
        //m_source->source_unlock("OnLButtonDownSel");
        if (bselNull == true && nSelPt == -1) {
            bool bUpdate = false;
            if (m_source->m_SelList.size() > 0) {
                bUpdate = true;
            }
            m_source->ClearAllSelect();
            m_source->CalSelectRect();
            m_source->updateLayerList();
            emit qml_FinishDraw();
        }
        update();
        m_source->TellQmlStateChange();
    }
}
void DataOperate::OnMouseMoveSel(QMouseEvent* event) {
    CadPaintPara* paint_para = m_source->paint_para;
    QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());//设备单位转逻辑单位
    OnCheckCatch(logic_point, event->pos());

    m_source->m_KeySts.m_mouseMovePt = logic_point;
    m_source->m_rect_w = logic_point.x() - m_source->m_rect_x;
    m_source->m_rect_h = logic_point.y() - m_source->m_rect_y;
    if (m_ViewSubType == OP_SEL_MOVE) {
        m_source->m_move_x = m_source->m_rect_w;
        m_source->m_move_y = m_source->m_rect_h;
    }
    else if (m_ViewSubType == OP_SEL_DRAG) {
    }
    else if (m_ViewSubType == OP_SEL_ROTATE) {
    }
}

void DataOperate::OnHoverMoveSel(QHoverEvent* event) {
    CadPaintPara* paint_para = m_source->paint_para;
    QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());//设备单位转逻辑单位
    m_source->m_KeySts.m_mouseMovePt = logic_point;
    m_source->m_rect_w = logic_point.x() - m_source->m_rect_x;
    m_source->m_rect_h = logic_point.y() - m_source->m_rect_y;


    if (m_ViewSubType == OP_COPY || m_ViewSubType == OP_COPY_IMPORT) {
        OnCheckCatch(logic_point, event->pos());
    }
    else if (m_ViewSubType == OP_VIEW_RECT) {
        m_source->update();
    }
    else {
        OnCheckCatch(logic_point, event->pos(), 1);//只显示图形端点

        QPoint dev_point = event->pos();
        QPoint ptLeftTop(dev_point.x() - 4, dev_point.y() - 4);
        QPoint ptRightBottom(dev_point.x() + 4, dev_point.y() + 4);
        QPoint ptLogicLeftTop = paint_para->m_transform.inverted().map(ptLeftTop);
        QPoint ptLogicRightBottom = paint_para->m_transform.inverted().map(ptRightBottom);
        CRectEx rcSel(ptLogicLeftTop, ptLogicRightBottom);
        bool blocksel = false;//此变量用于设置锁定只选中一个图形，当一个图形被设置为选中时，后面图形不管是被点中也不会变为选中状态

        m_nCurHoverIndex = -1;
        int nIndex = 0;
        if (m_source->m_nMouseHoverEnable == 1)//从配置文件读上来，判断是否需要响应鼠标经过图形
        {
            if (true == ElementBase::GetAlgorithmRunStd()) return;
            QMutexLocker locker(&m_source->_sourct_mutex);
            //m_source->source_lock("OnHoverMoveSel");//lxz
            auto drawList = m_source->GetDrawList_unlock();

            for (const auto& pDraw : drawList) {
                if (pDraw == nullptr) {
                    continue;
                }
                if ((m_source->IsRectSelDraw(rcSel, pDraw, m_source->m_nCalcRectWithoutTech)) != -1 && blocksel == false) {//点击有落在曲线上
                    if (pDraw->m_bMouseOver == false) {//增加此判断条件是为了减少刷新次数，当图形被鼠标经过状态发生变化时才刷新
                        pDraw->SetMouseOver(true);
                        update();
                        blocksel = true;
                    }
                    else {
                        pDraw->SetMouseOver(true);
                        blocksel = true;
                    }
                    m_nCurHoverIndex = nIndex;
                }
                else {
                    if (pDraw->m_bMouseOver == true) {
                        pDraw->SetMouseOver(false);
                        update();
                    }
                    else {
                        pDraw->SetMouseOver(false);
                    }
                }

                if (ElementBase::GetShowPiece() == 1) {
                    bool bRes = false;
                    if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
                        if (pDraw->m_DrawRect.PtInRect(logic_point)) {//鼠标点在图形外框内才再去判断是否再图形内
                            bRes = pDraw->IsPtInCurve(logic_point);
                            if (bRes) {
                                if (pDraw->m_bMouseOver == false) {//增加此判断条件是为了减少刷新次数，当图形被鼠标经过状态发生变化时才刷新
                                    pDraw->SetMouseOver(true);
                                    update();
                                    blocksel = true;
                                }
                                else {
                                    pDraw->SetMouseOver(true);
                                    blocksel = true;
                                }
                            }
                            else {
                                if (pDraw->m_bMouseOver == true) {
                                    pDraw->SetMouseOver(false);
                                    update();
                                }
                                else {
                                    pDraw->SetMouseOver(false);
                                }
                            }
                        }
                        else {
                            if (pDraw->m_bMouseOver == true) {
                                pDraw->SetMouseOver(false);
                                update();
                            }
                            else {
                                pDraw->SetMouseOver(false);
                            }
                        }
                    }
                }
                nIndex++;
            }
            //m_source->source_unlock("OnHoverMoveSel");//lxz
        }//从配置文件读上来，判断是否需要响应鼠标经过图形
    }
}

void DataOperate::OnLButtonUpSel(QMouseEvent* event)
{
    CadPaintPara* paint_para = m_source->paint_para;
    bool bNeedUpdate = false;
    if (m_ViewSubType == OP_COPY) {
        if (m_source->m_nCopyCurveSerial == 0) {
            m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_NULL);
            DataSource::ClearClipList();
        }
        update();
    }
    else if (m_ViewSubType == OP_COPY_IMPORT) {
        m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_NULL);
        //        emit update_cur_filename("");
        update();
    }
    else if (m_ViewSubType == OP_VIEW_RECT) {
        //        CRectEx rc(m_source->m_rect_x, m_source->m_rect_y, m_source->m_rect_w + m_source->m_rect_x, m_source->m_rect_h + m_source->m_rect_y);
        //        rc.NormalizeRect();
        //        bool bIntersectRc = false;
        //        for (const auto& pDraw : m_source->GetDrawList()) {
        //            m_source->source_lock("OnLButtonUpSel");
        //            CRectEx drawRc = pDraw->m_DrawRect;
        //            CRectEx newRc;
        //            bIntersectRc = rc.IntersectRect(drawRc, newRc);
        //            if (bIntersectRc == true) {
        //                m_source->source_unlock();
        //                break;
        //            }
        //            m_source->source_unlock("OnLButtonUpSel");
        //        }
        //        if (bIntersectRc) {
        //            m_source->init_rectView(rc);
        //            m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_NULL);
        //            if (m_source->m_rect_w != 0) {
        //                m_source->m_rect_w = 0;
        //                m_source->m_rect_h = 0;
        //            }
        //        }
        //        update();
    }
    else {
        if (m_source->m_rect_w != 0) {
            bNeedUpdate = true;
            m_source->m_rect_w = 0;
            m_source->m_rect_h = 0;
        }
        if (m_ViewSubType == OP_SEL_NULL)/////框选
        {
            QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());
            QPoint point = event->pos();
            QPoint firstdev_point = paint_para->m_transform.map(m_source->m_KeySts.m_FirstPoint);

            //////光标移动值在拾取精度范围内不算框选
            QRect rect = QRect(firstdev_point, point);
            int rectsize = qMax(qAbs(rect.width()), abs(rect.height()));

            if (rectsize < 5)
            {
                //选中列表不为空则检查选中的图形类别
                SetCheckDrawType();
                //updateObjList();
                //            if(bNeedUpdate)
                //                update();

                return;
            }

            rect = QRect(m_source->m_KeySts.m_FirstPoint, logic_point);
            bool bRtoL = false;
            if (m_source->m_KeySts.m_FirstPoint.x() > logic_point.x()) {
                rect.setX(logic_point.x());
                rect.setWidth(m_source->m_KeySts.m_FirstPoint.x() - logic_point.x());
            }
            if (m_source->m_KeySts.m_FirstPoint.y() > logic_point.y()) {
                rect.setY(logic_point.y());
                rect.setHeight(m_source->m_KeySts.m_FirstPoint.y() - logic_point.y());
            }
            if (m_source->m_nOrigin == 0) {
                if (m_source->m_KeySts.m_FirstPoint.x() > logic_point.x()) {
                    bRtoL = true;
                }
                if (m_source->m_KeySts.m_FirstPoint.y() > logic_point.y()) {
                    bRtoL = true;
                }
            }
            else if (m_source->m_nOrigin == 1) {
                if (m_source->m_KeySts.m_FirstPoint.x() < logic_point.x()) {
                    bRtoL = true;
                }
                if (m_source->m_KeySts.m_FirstPoint.y() > logic_point.y()) {
                    bRtoL = true;
                }
            }
            else if (m_source->m_nOrigin == 2) {
                if (m_source->m_KeySts.m_FirstPoint.x() < logic_point.x()) {
                    bRtoL = true;
                }
                if (m_source->m_KeySts.m_FirstPoint.y() < logic_point.y()) {
                    bRtoL = true;
                }
            }
            else if (m_source->m_nOrigin == 3) {
                if (m_source->m_KeySts.m_FirstPoint.x() > logic_point.x()) {
                    bRtoL = true;
                }
                if (m_source->m_KeySts.m_FirstPoint.y() < logic_point.y()) {
                    bRtoL = true;
                }
            }
            CRectEx rt = CRectEx(rect.x(), rect.y(),
                rect.right(), rect.bottom());
            rt.NormalizeRect();

            bool bselNull = true;
            ///////选中框选图形
            for (const auto& pDraw : m_source->GetDrawList()) {
                QMutexLocker locker(&m_source->_sourct_mutex);
                //m_source->source_lock("OnLButtonUpSel");//lxz
                if (pDraw == nullptr) {
                    //m_source->source_unlock();//lxz
                    continue;
                }

                if (pDraw->isSelected() == true)
                    bselNull = false;//鼠标抬起时判断，只要有选中图形就认为选中不为空
                bool bInRect = rt.IsInclude(pDraw->m_DrawRect, 0.1);
                if (bInRect)
                {
                    m_source->AddSelectDraw(pDraw);
                    bselNull = false;
                    bNeedUpdate = true;
                }
                else
                {
                    //从右到左框选图形部分，也选中
                    if (bRtoL)
                    {
                        if (m_source->IsRectSelDraw(rt, pDraw, m_source->m_nCalcRectWithoutTech) != -1) {
                            m_source->AddSelectDraw(pDraw);
                            bselNull = false;
                            bNeedUpdate = true;
                        }
                    }
                }
                //m_source->source_unlock("OnLButtonUpSel");//lxz
            }
            //        if(bselNull==true)
            //            ClearAllSelect();

            m_source->CalSelectRect();
        }
        else if (m_ViewSubType == OP_SEL_MOVE) {
            if (m_source->m_move_x != 0 || m_source->m_move_y != 0) {
                m_source->TransMove(m_source->m_move_x, m_source->m_move_y);
                m_source->AddNewDo(m_source->m_strCurSelCadId);
                bNeedUpdate = true;
                m_source->CalSelectRect();
            }
        }
        else if (m_ViewSubType == OP_SEL_ROTATE) {
            m_source->TransRotate(m_source->m_KeySts.m_FirstPoint, m_source->m_KeySts.m_mouseMovePt, QPoint(0, 0));
            bNeedUpdate = true;
            m_source->CalSelectRect();
        }
        else if (m_ViewSubType == OP_SEL_DRAG) {
            m_source->TransDrag(m_source->m_KeySts.m_FirstPoint, m_source->m_KeySts.m_mouseMovePt);
            bNeedUpdate = true;
            m_source->CalSelectRect();
        }

        m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_NULL);

        //选中列表不为空则检查选中的图形类别
        if (bNeedUpdate)
            update();

        //告诉QML状态发生变化
        m_source->TellQmlStateChange();
    }
}

void DataOperate::OnRButtonDownSel(QMouseEvent* event)
{
    m_source->m_KeySts.nLButtonTimes = 0;
    m_source->ClearAllSelect();
    m_source->RemoveClipElement();
    m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_NULL);
    m_iDrawStep = -1;
    if (m_ViewSubType == OP_VIEW_RECT) {
        m_source->m_rect_w = 0;
        m_source->m_rect_h = 0;
        m_source->m_rect_x = 0;
        m_source->m_rect_y = 0;

    }
    //告诉QML状态发生变化
    m_source->TellQmlStateChange();
    update();
}

void DataOperate::OnDbLButtonDownSel(QMouseEvent* event) {
    CadPaintPara* paint_para = m_source->paint_para;
    QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());
    //记录鼠标点击次数，对于绘制图形，不同的点击次数下的绘制动作不同
    m_source->m_KeySts.InitSetMousePoint(logic_point);
    bool bNeedUpdate = false;
    //如果点在空白处则设置选中模式子模式为框选状态
    m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_NULL);
    //如果点击位置是某个图标，则切换子模式状态

    //记录鼠标点击次数，对于绘制图形，不同的点击次数下的绘制动作不同
    m_source->m_KeySts.InitSetMousePoint(logic_point);

    QPoint dev_point = event->pos();
    m_source->m_rect_x = logic_point.x();
    m_source->m_rect_y = logic_point.y();
    m_source->m_rect_w = 1;
    m_source->m_rect_h = 1;

    m_source->m_move_x = 0;
    m_source->m_move_y = 0;

    QPoint ptLeftTop(dev_point.x() - 4, dev_point.y() - 4);
    QPoint ptRightBottom(dev_point.x() + 4, dev_point.y() + 4);
    QPoint ptLogicLeftTop = paint_para->m_transform.inverted().map(ptLeftTop);
    QPoint ptLogicRightBottom = paint_para->m_transform.inverted().map(ptRightBottom);
    CRectEx rcSel(ptLogicLeftTop, ptLogicRightBottom);

    m_source->m_ViewSelPoint = 0;
    //若图形已处于选中状态，先判断是否落在拖动点上
    int nSelPt = -1;
    bool bselText = false;
    if (m_source->m_SelList.isEmpty()) {
        m_source->m_ViewSelPoint = m_source->IsPtInDragRect(dev_point);
    }
    else
    {
        //判断是否有落在特殊点上
        nSelPt = m_source->HandleSelptPic(rcSel);
        //        if(nSelPt ==-1)
        //            ClearAllSelect();
        if (nSelPt != -1) {
            for (const auto& pDraw : m_source->GetDrawList()) {
                QMutexLocker locker(&m_source->_sourct_mutex);
                //m_source->source_lock("OnDbLButtonDownSel");//lxz
                if (pDraw == nullptr) {
                    //m_source->source_unlock("OnDbLButtonDownSel");//lxz
                    continue;
                }

                if (pDraw->getDrawType() == DRAWTYPE_TEXT) {
                    if (pDraw->isSelected())
                    {
                        bselText = true;
                        m_source->ClearAllSelect();//实现选中多个字体的时候，只操作双击光标所在的字体
                        m_source->AddSelectDraw(pDraw);
                        //m_source->source_unlock("OnDbLButtonDownSel");//lxz
                        break;
                    }
                }
                //m_source->source_unlock("OnDbLButtonDownSel");//lxz
            }
            if (bselText) {
                emit qml_edit_text();
                return;
            }
        }
    }

    bool bselNull = true;//如果点击或框选到空白处则清除选中
    for (const auto& pDraw : m_source->GetDrawList()) {
        QMutexLocker locker(&m_source->_sourct_mutex);
        //m_source->source_lock("OnDbLButtonDownSel");//lxz
        if (pDraw == nullptr) {
            //m_source->source_unlock("OnDbLButtonDownSel");//lxz
            continue;
        }

        if ((m_source->IsRectSelDraw(rcSel, pDraw, m_source->m_nCalcRectWithoutTech)) != -1) {//点击有落在曲线上
            if (pDraw->getDrawType() == DRAWTYPE_TEXT) {
                bselText = true;
            }
            if (pDraw->isSelected())
            {
                //判断是否落在选中曲线上，用于对图形的移动操作
                if (true)
                {
                    m_source->ClearAllSelect();
                    m_source->AddSelectDraw(pDraw);
                    bselNull = false;//有落在选中曲线上
                }

                update();
                if (bselText) {
                    emit qml_edit_text();
                }
                //m_source->source_unlock("OnDbLButtonDownSel");//lxz
                return;
            }
            else
            {   //点中未选中的图形
                if (true)
                {
                    m_source->ClearAllSelect();
                    m_source->AddSelectDraw(pDraw);
                    m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_MOVE);

                    bselNull = false;
                    update();
                    //m_source->source_unlock("OnDbLButtonDownSel");//lxz
                    break;
                }
                else
                {
                    //ClearAllSelect();
                }

                //
            }
        }

        //裁片模式
        bool bRes = false;
        if (pDraw->getDrawType() == DRAWTYPE_GROUP && ElementBase::GetShowPiece()) {
            if (pDraw->m_DrawRect.PtInRect(logic_point)) {//鼠标点在图形外框内才再去判断是否再图形内
                bRes = pDraw->IsPtInCurve(logic_point);
                if (bRes) {
                    m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_MOVE);
                    if (pDraw->isSelected() == false)
                        m_source->AddSelectDraw(pDraw);
                    bselNull = false;
                }
            }
        }
        //m_source->source_unlock("OnDbLButtonDownSel");//lxz
    }

    if (bselNull == true && nSelPt == -1) {
        bool bUpdate = false;
        if (m_source->m_SelList.size() > 0)
            bUpdate = true;
        m_source->ClearAllSelect();
        m_source->CalSelectRect();
        //emit m_trans->qml_enable_cad_viewtype();
        if (bUpdate)
            update();
    }
}

//鼠标绘图模式操作
void DataOperate::OnLButtonDownDraw(QMouseEvent* event)
{
    if (!m_source) {
        LOG_ERROR("m_source is null in OnLButtonDownDraw");
        return;
    }

    CadPaintPara* paint_para = m_source->paint_para;
    if (!paint_para) {
        LOG_ERROR("paint_para is null");
        return;
    }

    //    dlog(m_ViewSubType);
    QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());

    //通过捕捉功能过滤，强制修改鼠标逻辑坐标
    int nCatch = OnCheckCatch(logic_point, event->pos());

    //检查极轴功能
    if (m_ViewSubType == OP_POLYLINE || m_ViewSubType == OP_SINGLE_LINE) {
        if (m_source->m_KeySts.nLButtonTimes == 0) {
            m_source->m_ptLastLogic = QPoint(-1000000, -1000000);//实现鼠标第一次点击时不生成极轴
        }
        OnCheckPageAxis(logic_point, m_source->m_ptLastLogic, event->pos());
    }
    m_source->m_ptLastLogic = logic_point;
    //记录鼠标点击次数，对于绘制图形，不同的点击次数下的绘制动作不同
    m_source->m_KeySts.nLButtonTimes++;
    //vlog(QString("%1").arg(m_source->m_KeySts.nLButtonTimes));
    if (m_source->m_KeySts.nLButtonTimes == 1)
    {
        m_source->m_KeySts.InitSetMousePoint(logic_point);

        //第一次点击鼠标进行绘制，此时是没有绘制任何图形的
        m_source->m_tCurve = nullptr;
    }
    if (m_ViewSubType == OP_RECTANGLE) {
        if (m_iDrawStep == -1) {
            m_source->graph_handle("new", m_ViewSubType, m_source->m_nDrawUseLargeLayer);//创建新图元
            m_iDrawStep = 0;
            //生成绘制临时框坐标数据
            m_source->m_rect_x = logic_point.x();
            m_source->m_rect_y = logic_point.y();
            m_source->m_rect_w = 1;
            m_source->m_rect_h = 1;
            ElementPolyline::SetDrawRectX(m_source->m_rect_x);
            ElementPolyline::SetDrawRectY(m_source->m_rect_y);
            ElementPolyline::SetDrawRectW(m_source->m_rect_w);
            ElementPolyline::SetDrawRectH(m_source->m_rect_h);
        }
        else if (m_iDrawStep == 0)
        {
            m_iDrawStep = 1;
            m_source->m_KeySts.m_mouseMovePt = logic_point;
        }
    }
    else if (m_ViewSubType == OP_ARC_RECTANGLE) {
        if (m_iDrawStep == -1) {
            m_source->graph_handle("new", m_ViewSubType, m_source->m_nDrawUseLargeLayer);//创建新图元
            Curve* pCurve = (Curve*)m_source->m_pCurDraw;
            m_source->m_tCurve = nullptr;

            m_iDrawStep = 0;
            //生成绘制临时框坐标数据
            m_source->m_rect_x = logic_point.x();
            m_source->m_rect_y = logic_point.y();
            m_source->m_rect_w = 10;
            m_source->m_rect_h = 10;
            ElementPolyline::SetDrawRectX(m_source->m_rect_x);
            ElementPolyline::SetDrawRectY(m_source->m_rect_y);
            ElementPolyline::SetDrawRectW(m_source->m_rect_w);
            ElementPolyline::SetDrawRectH(m_source->m_rect_h);

            pCurve->RemoveAllEleList();
            //添加第一段直线
            ElementPolyline* pPolyline = new ElementPolyline();
            pPolyline->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
            MPoint ptLineStart = MPoint(m_source->m_rect_x, m_source->m_rect_y);
            MPoint ptLineEnd = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y);
            pPolyline->AddPoint(ptLineStart);
            pPolyline->AddPoint(ptLineEnd);
            pCurve->append((ElementBase*)pPolyline);
            m_source->m_tCurve = (ElementBase*)pPolyline;

            //添加第二段圆弧
            ElementPolyline* pPolyline1 = new ElementPolyline();
            pPolyline1->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
            ptLineStart = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y);
            ptLineEnd = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y + m_source->m_rect_h);
            pPolyline1->AddPoint(ptLineStart);
            pPolyline1->AddPoint(ptLineEnd);
            pCurve->append((ElementBase*)pPolyline1);
            m_source->m_tCurve = (ElementBase*)pPolyline1;

            //添加第三段直线
            ElementPolyline* pPolyline2 = new ElementPolyline();
            pPolyline2->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
            ptLineStart = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y + m_source->m_rect_h);
            ptLineEnd = MPoint(m_source->m_rect_x, m_source->m_rect_y + m_source->m_rect_h);
            pPolyline2->AddPoint(ptLineStart);
            pPolyline2->AddPoint(ptLineEnd);
            pCurve->append((ElementBase*)pPolyline2);

            //添加第四段圆弧
            ElementPolyline* pPolyline3 = new ElementPolyline();
            pPolyline3->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
            ptLineStart = MPoint(m_source->m_rect_x, m_source->m_rect_y + m_source->m_rect_h);
            ptLineEnd = MPoint(m_source->m_rect_x, m_source->m_rect_y);
            pPolyline3->AddPoint(ptLineStart);
            pPolyline3->AddPoint(ptLineEnd);
            pCurve->append((ElementBase*)pPolyline3);
            m_source->m_tCurve = (ElementBase*)pPolyline3;
        }
        else if (m_iDrawStep == 0)
        {
            m_iDrawStep = 1;
            m_source->m_KeySts.m_mouseMovePt = logic_point;
            m_source->m_KeySts.m_SecondPoint = logic_point;
            return;
        }
        else if (m_iDrawStep == 1) {
            m_iDrawStep = 2;
        }
    }
    else if (m_ViewSubType == OP_RUNWAY_RECTANGLE) {
        if (m_iDrawStep == -1) {
            m_source->graph_handle("new", m_ViewSubType, m_source->m_nDrawUseLargeLayer);//创建新图元
            Curve* pCurve = (Curve*)m_source->m_pCurDraw;
            m_source->m_tCurve = nullptr;

            m_iDrawStep = 0;
            //生成绘制临时框坐标数据
            m_source->m_rect_x = logic_point.x();
            m_source->m_rect_y = logic_point.y();
            m_source->m_rect_w = 10;
            m_source->m_rect_h = 10;
            ElementPolyline::SetDrawRectX(m_source->m_rect_x);
            ElementPolyline::SetDrawRectY(m_source->m_rect_y);
            ElementPolyline::SetDrawRectW(m_source->m_rect_w);
            ElementPolyline::SetDrawRectH(m_source->m_rect_h);

            pCurve->RemoveAllEleList();
            //添加第一段直线
            ElementPolyline* pPolyline = new ElementPolyline();
            pPolyline->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
            MPoint ptLineStart = MPoint(m_source->m_rect_x, m_source->m_rect_y);
            MPoint ptLineEnd = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y);
            pPolyline->AddPoint(ptLineStart);
            pPolyline->AddPoint(ptLineEnd);
            pCurve->append((ElementBase*)pPolyline);
            m_source->m_tCurve = (ElementBase*)pPolyline;

            //添加第二段圆弧
            ElementArc* pArc = new ElementArc();
            int nRadius = qAbs(m_source->m_rect_h * 0.5);
            pArc->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
            pArc->setRadius(nRadius);
            pArc->setCCW(false);//顺时针
            MPoint ptArcStart = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y);
            MPoint ptArcEnd = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y + m_source->m_rect_h);
            MPoint ptArcMid = MPoint(m_source->m_rect_x + m_source->m_rect_w + nRadius, m_source->m_rect_y + 0.5 * m_source->m_rect_h);
            MPoint ptArcCen = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y + 0.5 * m_source->m_rect_h);
            pArc->setStart(ptArcStart);
            pArc->setEnd(ptArcEnd);
            pArc->setMiddle(ptArcMid);
            pArc->setCenter(ptArcCen);
            pArc->m_bFinished = true;
            pArc->m_cDrawStep = -1;
            pCurve->append((ElementBase*)pArc);

            //添加第三段直线
            ElementPolyline* pPolyline2 = new ElementPolyline();
            pPolyline2->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
            ptLineStart = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y + m_source->m_rect_h);
            ptLineEnd = MPoint(m_source->m_rect_x, m_source->m_rect_y + m_source->m_rect_h);
            pPolyline2->AddPoint(ptLineStart);
            pPolyline2->AddPoint(ptLineEnd);
            pCurve->append((ElementBase*)pPolyline2);

            //添加第四段圆弧
            ElementArc* pArc2 = new ElementArc();
            pArc2->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
            pArc2->setRadius(nRadius);
            pArc2->setCCW(false);//顺时针
            ptArcStart = MPoint(m_source->m_rect_x, m_source->m_rect_y + m_source->m_rect_h);
            ptArcEnd = MPoint(m_source->m_rect_x, m_source->m_rect_y);
            ptArcMid = MPoint(m_source->m_rect_x - nRadius, m_source->m_rect_y + 0.5 * m_source->m_rect_h);
            ptArcCen = MPoint(m_source->m_rect_x, m_source->m_rect_y + 0.5 * m_source->m_rect_h);
            pArc2->setStart(ptArcStart);
            pArc2->setEnd(ptArcEnd);
            pArc2->setMiddle(ptArcMid);
            pArc2->setCenter(ptArcCen);
            pArc2->m_bFinished = true;
            pArc2->m_cDrawStep = -1;
            pCurve->append((ElementBase*)pArc2);
        }
        else if (m_iDrawStep == 0)
        {
            m_iDrawStep = 1;
            m_source->m_KeySts.m_mouseMovePt = logic_point;
            return;
            Curve* pCurve = (Curve*)m_source->m_pCurDraw;
            pCurve->RemoveAllEleList();

            //添加第一段直线
            ElementPolyline* pPolyline = new ElementPolyline();
            pPolyline->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
            MPoint ptLineStart = MPoint(m_source->m_rect_x, m_source->m_rect_y);
            MPoint ptLineEnd = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y);
            pPolyline->AddPoint(ptLineStart);
            pPolyline->AddPoint(ptLineEnd);
            pCurve->append((ElementBase*)pPolyline);
            m_source->m_tCurve = (ElementBase*)pPolyline;

            //添加第二段圆弧
            ElementArc* pArc = new ElementArc();
            int nRadius = m_source->m_rect_h * 0.5;
            pArc->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
            pArc->setRadius(nRadius);
            pArc->setCCW(false);//顺时针
            MPoint ptArcStart = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y);
            MPoint ptArcEnd = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y + m_source->m_rect_h);
            MPoint ptArcMid = MPoint(m_source->m_rect_x + m_source->m_rect_w - nRadius, m_source->m_rect_y + 0.5 * m_source->m_rect_h);
            MPoint ptArcCen = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y + 0.5 * m_source->m_rect_h);
            pArc->setStart(ptArcStart);
            pArc->setEnd(ptArcEnd);
            pArc->setMiddle(ptArcMid);
            pArc->setCenter(ptArcCen);
            pArc->m_bFinished = true;
            pArc->m_cDrawStep = -1;
            pArc->m_elementRect.reset();
            pCurve->append((ElementBase*)pArc);

            //添加第三段直线
            ElementPolyline* pPolyline2 = new ElementPolyline();
            pPolyline2->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
            ptLineStart = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y + m_source->m_rect_h);
            ptLineEnd = MPoint(m_source->m_rect_x, m_source->m_rect_y + m_source->m_rect_h);
            pPolyline2->AddPoint(ptLineStart);
            pPolyline2->AddPoint(ptLineEnd);
            pCurve->append((ElementBase*)pPolyline2);

            //添加第四段圆弧
            ElementArc* pArc2 = new ElementArc();
            pArc2->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
            pArc2->setRadius(nRadius);
            pArc2->setCCW(false);//顺时针
            ptArcStart = MPoint(m_source->m_rect_x, m_source->m_rect_y + m_source->m_rect_h);
            ptArcEnd = MPoint(m_source->m_rect_x, m_source->m_rect_y);
            ptArcMid = MPoint(m_source->m_rect_x + nRadius, m_source->m_rect_y + 0.5 * m_source->m_rect_h);
            ptArcCen = MPoint(m_source->m_rect_x, m_source->m_rect_y + 0.5 * m_source->m_rect_h);
            pArc2->setStart(ptArcStart);
            pArc2->setEnd(ptArcEnd);
            pArc2->setMiddle(ptArcMid);
            pArc2->setCenter(ptArcCen);
            pArc2->m_bFinished = true;
            pArc2->m_cDrawStep = -1;
            pArc2->m_elementRect.reset();
            pCurve->append((ElementBase*)pArc2);
            pCurve->CalcRect();
            return;
        }
    }
    else if (m_ViewSubType == OP_SQUARE) {
        if (m_iDrawStep == -1) {
            m_source->graph_handle("new", m_ViewSubType, m_source->m_nDrawUseLargeLayer);//创建新图元
            m_iDrawStep = 0;
            //生成绘制临时框坐标数据
            m_source->m_rect_x = logic_point.x();
            m_source->m_rect_y = logic_point.y();
            m_source->m_rect_w = 1;
            m_source->m_rect_h = 1;
            ElementPolyline::SetDrawRectX(m_source->m_rect_x);
            ElementPolyline::SetDrawRectY(m_source->m_rect_y);
            ElementPolyline::SetDrawRectW(m_source->m_rect_w);
            ElementPolyline::SetDrawRectH(m_source->m_rect_h);
        }
        else if (m_iDrawStep == 0)
        {
            m_iDrawStep = 1;
            m_source->m_KeySts.m_mouseMovePt = logic_point;
        }
    }
    else if (m_ViewSubType == OP_ELLIPSE) {
        if (m_iDrawStep == -1) {
            m_source->graph_handle("new", m_ViewSubType, m_source->m_nDrawUseLargeLayer);//创建新图元
            m_iDrawStep = 0;
        }
        else if (m_iDrawStep == 0)
        {
            m_iDrawStep = 1;
            m_source->m_KeySts.m_mouseMovePt = logic_point;
        }
    }
    else if (m_ViewSubType == OP_CIRCLE) {
        if (m_iDrawStep == -1) {
            m_source->graph_handle("new", m_ViewSubType, m_source->m_nDrawUseLargeLayer);//创建新图元
            m_iDrawStep = 0;
        }
        else if (m_iDrawStep == 0)
        {
            m_iDrawStep = 1;
            m_source->m_KeySts.m_mouseMovePt = logic_point;
        }
    }
    else if (m_ViewSubType == OP_3PT_ARC)
    {
        if (m_iDrawStep == -1)
        {
            m_source->graph_handle("new", m_ViewSubType, m_source->m_nDrawUseLargeLayer);//创建新图元
            ((ElementArc*)m_source->m_tCurve)->setDrawType(0);
            m_iDrawStep = 0;
            qDebug() << "3PtArc step = 0";
        }
        else if (m_iDrawStep == 0)
        {
            m_iDrawStep = 1;
            m_source->m_KeySts.m_mouseMovePt = logic_point;
            qDebug() << "3PtArc step = 1";
        }
        else if (m_iDrawStep == 1) {
            m_iDrawStep = 2;
        }
    }
    else if (m_ViewSubType == OP_SCAN_ARC)
    {
        if (m_iDrawStep == -1)
        {
            m_source->graph_handle("new", m_ViewSubType, m_source->m_nDrawUseLargeLayer);//创建新图元
            ((ElementArc*)m_source->m_tCurve)->setDrawType(1);
            m_iDrawStep = 0;
        }
        else if (m_iDrawStep == 0)
        {
            m_iDrawStep = 1;
            m_source->m_KeySts.m_mouseMovePt = logic_point;
        }
        else if (m_iDrawStep == 1) {
            QPoint ptStart = ((ElementArc*)m_source->m_tCurve)->getStart().toPoint();

            if (logic_point != ptStart) {
                m_iDrawStep = 2;
                if (m_iDrawStep == 2)
                {
                    CurrentDrawEnd();
                }
            }
        }
    }
    else if (m_ViewSubType == OP_POINT) {
        m_source->graph_handle("new", m_ViewSubType, m_source->m_nDrawUseLargeLayer);//创建新图元
    }
    else if (m_ViewSubType == OP_SPLINE) {
        if (m_source->m_KeySts.nLButtonTimes == 1) {
            m_source->graph_handle("new", m_ViewSubType, m_source->m_nDrawUseLargeLayer);//创建新图元
            m_source->m_tCurve->m_bFinished = false;
        }
        else
        {
            m_source->m_KeySts.m_SecondPoint = logic_point;
        }
        m_source->m_ptDrawList.append(GeoUtility::toMPoint(logic_point));
    }
    else if (m_ViewSubType == OP_POLYLINE) {
        if (m_source->m_KeySts.nLButtonTimes == 1) {
            m_source->graph_handle("new", m_ViewSubType, m_source->m_nDrawUseLargeLayer);//创建新图元
            m_source->m_tCurve->m_bFinished = false;
        }
        else
        {
            m_source->m_KeySts.m_SecondPoint = logic_point;
        }
        m_source->m_ptDrawList.append(GeoUtility::toMPoint(logic_point));
    }
    else if (m_ViewSubType == OP_LINE) {
        if (m_source->m_KeySts.nLButtonTimes == 1) {
            m_source->graph_handle("new", m_ViewSubType, m_source->m_nDrawUseLargeLayer);//创建新图元
            m_source->m_tCurve->m_bFinished = false;
            m_source->m_ptDrawList.append(GeoUtility::toMPoint(logic_point));
        }
        else
        {
            m_source->m_KeySts.m_SecondPoint = m_source->m_KeySts.m_mouseMovePt;
            m_source->m_ptDrawList.append(GeoUtility::toMPoint(m_source->m_KeySts.m_SecondPoint));
        }
    }
    else if (m_ViewSubType == OP_SINGLE_LINE) {
        if (m_source->m_KeySts.nLButtonTimes == 1) {
            m_source->graph_handle("new", m_ViewSubType, m_source->m_nDrawUseLargeLayer);//创建新图元
            m_source->m_tCurve->m_bFinished = false;
            m_source->m_ptDrawList.append(GeoUtility::toMPoint(logic_point));

            ElementPolyline* pPoly = (ElementPolyline*)m_source->m_tCurve;
            pPoly->AddPoint(GeoUtility::toMPoint(logic_point));
        }
        else
        {
            m_source->m_KeySts.m_SecondPoint = m_source->m_KeySts.m_mouseMovePt;
            m_source->m_ptDrawList.append(GeoUtility::toMPoint(m_source->m_KeySts.m_SecondPoint));
            m_source->AddSelectDraw(m_source->m_pCurDraw);
            m_source->m_KeySts.nLButtonTimes = 0;
            ElementPolyline* pPoly = (ElementPolyline*)m_source->m_tCurve;
            pPoly->AddPoint(GeoUtility::toMPoint(logic_point));
            pPoly->m_elementRect.reset();

            m_source->graph_handle("new", m_ViewSubType, m_source->m_nDrawUseLargeLayer);//创建新图元
            m_source->m_tCurve->m_bFinished = false;
            m_source->m_ptDrawList.append(GeoUtility::toMPoint(logic_point));
            pPoly = (ElementPolyline*)m_source->m_tCurve;
            pPoly->AddPoint(GeoUtility::toMPoint(logic_point));
            m_source->m_KeySts.nLButtonTimes = 1;
        }
    }
    else if (m_ViewSubType == OP_TEXT) {
        m_source->graph_handle("new", m_ViewSubType, m_source->m_nDrawUseLargeLayer);//创建新图元
    }
    else if (m_ViewSubType == OP_POLYGON) {
        if (m_iDrawStep == -1) {
            m_source->graph_handle("new", m_ViewSubType, m_source->m_nDrawUseLargeLayer);//创建新图元
            m_iDrawStep = 0;
            //生成绘制临时框坐标数据
            m_source->m_rect_x = logic_point.x();
            m_source->m_rect_y = logic_point.y();
            m_source->m_rect_w = 1;
            m_source->m_rect_h = 1;
            ElementPolyline::SetDrawRectX(m_source->m_rect_x);
            ElementPolyline::SetDrawRectY(m_source->m_rect_y);
            ElementPolyline::SetDrawRectW(m_source->m_rect_w);
            ElementPolyline::SetDrawRectH(m_source->m_rect_h);
        }
        else if (m_iDrawStep == 0)
        {
            m_iDrawStep = 1;
            m_source->m_KeySts.m_mouseMovePt = logic_point;
        }
    }
    else if (m_ViewSubType == OP_MEASURE_CURVE)
    {
        if (m_iDrawStep == -1)
        {
            m_iDrawStep = 0;
            int elementIndex = -1;
            int nodeIndex = -1;
            MPoint ptCatch{};
            int idx = CatchElement(event->pos(), &elementIndex, &nodeIndex, &ptCatch);

            // TODO
            // 1. find nearest curve by dist, and take the nearest point as first point
            // 2. find nearest point as second point
            // 3. measure
            //Curve* pNearestCurve = nullptr;
            //auto qP = event->pos();
            //MxPoint mp(qP.x(), qP.y());
            //bool ok = GeoUtility::calcNearestPtOnCurve(mp, pNearestCurve, elementIndex, nodeIndex, ptCatch);

            if (idx >= 0 && elementIndex >= 0)
            {
                CDraw* pDraw = m_source->GetDrawListNode(idx);
                QMutexLocker locker(&m_source->_sourct_mutex);
                //m_source->source_lock("OnLButtonDownDraw");//lxz
                Curve* pCurve = dynamic_cast<Curve*>(pDraw);

                if (pCurve)
                {
                    CatchInfo catchInfo;

                    catchInfo.pCurve = pCurve;
                    catchInfo.eleId = elementIndex;
                    catchInfo.ptId = nodeIndex;
                    catchInfo.ptCatch = ptCatch;

                    m_maybeCatchInfo = catchInfo;

                    m_source->m_nCurveMeasure = 1;
                }
                else
                {
                    m_maybeCatchInfo.reset();
                }
                //m_source->source_unlock("OnLButtonDownDraw");//lxz
            }
            else
            {
                m_maybeCatchInfo.reset();
            }
        }
        else if (m_iDrawStep == 0)
        {
            m_iDrawStep = -1;

            for (const auto tDraw : m_source->GetDrawList()) {
                QMutexLocker locker(&m_source->_sourct_mutex);
                //m_source->source_lock("OnLButtonDownDraw");//lxz
                if (tDraw == nullptr) {
                    //m_source->source_unlock();//lxz
                    continue;
                }

                tDraw->HighLightElement(-1, -1, QPoint(0, 0));//重置绘制状态
                //m_source->source_unlock("OnLButtonDownDraw");//lxz
            }
            QString strLength = QString::number(m_source->m_dMeasureLen, 'f', 3);
            emit measure_curve_result(strLength + "mm");

            m_source->m_dMeasureLen = 0;
            m_source->m_nCurveMeasure = 0;

            m_source->SetViewType(VIEWTYPE_SEL, "");

            update();
        }
    }
    else if (m_ViewSubType == OP_MEASURE_DIST) {
        if (m_iDrawStep == -1) {
            m_source->m_KeySts.InitSetMousePoint(logic_point);

            m_iDrawStep = 0;
        }
        else if (m_iDrawStep == 0) {
            m_source->m_KeySts.m_SecondPoint = logic_point;
            CurrentDrawEnd();
        }
    }
    else if (m_ViewSubType == OP_MODIFY_START)
    {
        int elementIndex = -1;
        int nodeIndex = -1;
        MPoint ptCatch{};
        int idx = CatchElement((event->pos()), &elementIndex, &nodeIndex, &ptCatch);

        if (idx >= 0 && elementIndex >= 0)
        {
            m_source->m_KeySts.nLButtonTimes = 0;
            CDraw* pDraw = m_source->GetDrawListNode(idx);

            auto drawType = pDraw->getDrawType();
            if (drawType == DRAWTYPE_CURVE || drawType == DRAWTYPE_CIRCLE || drawType == DRAWTYPE_ELLIPSE)
            {
                Curve* pCurve = dynamic_cast<Curve*>(pDraw);

                if (pCurve)
                {
                    bool bClosed = GeoUtility::isClosedCurve(pCurve);
                    TechParameter param;

                    param.ringCutParam.nRingCutCloseLight = m_source->m_techParam.ringCutParam.nRingCutCloseLight;
                    param.ringCutParam.nRingCutTypeIndex = m_source->m_techParam.ringCutParam.nRingCutTypeIndex;
                    param.ringCutParam.dRingCutMaxAngle = m_source->m_techParam.ringCutParam.dRingCutMaxAngle;
                    param.ringCutParam.dRingCutMinSide = m_source->m_techParam.ringCutParam.dRingCutMinSide;
                    param.ringCutParam.dRingCutLength = m_source->m_techParam.ringCutParam.dRingCutLength;

                    param.underOverCutParam.dOvercutLen = m_source->m_techParam.underOverCutParam.dOvercutLen;
                    param.underOverCutParam.dGapcutLen = m_source->m_techParam.underOverCutParam.dGapcutLen;
                    param.underOverCutParam.nOvercutTypeIndex = m_source->m_techParam.underOverCutParam.nOvercutTypeIndex;
                    param.underOverCutParam.nGapcutTypeIndex = m_source->m_techParam.underOverCutParam.nGapcutTypeIndex;

                    if (bClosed)
                    {
                        auto pEle = pCurve->GetEleListNode(elementIndex);

                        auto& drawList = m_source->m_DrawList;
                        QMutexLocker locker(&m_source->_sourct_mutex);
                        //m_source->source_lock("OnLButtonDownDraw");//lxz

                        std::vector<int> ids = BusinessUtility::getLeadInIds(pCurve);
                        bool hasLead = ids.size() > 0;
                        bool bManualSegLead = m_source->m_bManualLeaderLine == true;

                        if (m_source->m_bManualLeaderLine == true) {//第一次点击是在图形外
                            m_source->m_bManualLeaderLine = false;
                            //增加引线并修改起点
                            bool ok = BusinessUtility::adjustCurveStartPoint(pCurve, drawList, param, elementIndex, nodeIndex, m_source->m_ptLeaderLineStartPos, ptCatch);
                        }
                        else {
                            bool ok = BusinessUtility::adjustCurveStartPoint(pCurve, drawList, param, elementIndex, nodeIndex, ptCatch);
                        }

                        pDraw->SetSelected(false);
                        pDraw->SetMouseOver(false);
                        pDraw->HighLightElement(-1, -1, QPoint(0, 0));//重置绘制状态
                        //m_source->source_unlock("OnLButtonDownDraw");//lxz
                        locker.unlock();

                        if (m_source->m_nModifyStartSerial == 0) {
                            m_source->SetViewType(VIEWTYPE_SEL, OP_EMPTY);
                        }

                        if (hasLead && !bManualSegLead)
                        {
                            std::vector<CDraw*> curves{ pCurve };
                            QVariant qCurves;
                            qCurves.setValue(curves);

                            emit leader_line(curves);//发送启动引线功能，通知process_cad_2d类
                        }

                        m_source->AddNewDo(m_source->m_strCurSelCadId);
                        m_source->update();
                    }
                }
            }
        }
        else if (idx == -1 && m_source->m_KeySts.nLButtonTimes >= 1) {//起点点在图形外，用于增加引线
            m_source->m_bManualLeaderLine = true;
            m_source->m_ptLeaderLineStartPos = GeoUtility::toMPoint(logic_point);
        }
    }
    else if (m_ViewSubType == OP_SET_BRIDGE) {
        if (m_iDrawStep == -1) {
            m_iDrawStep = 0;
        }
        else if (m_iDrawStep == 0)
        {
            m_source->m_KeySts.m_mouseMovePt = logic_point;
            m_source->m_KeySts.m_SecondPoint = m_source->m_KeySts.m_mouseMovePt;
            MPoint p1 = GeoUtility::toMPoint(m_source->m_KeySts.m_FirstPoint);
            MPoint p2 = GeoUtility::toMPoint(m_source->m_KeySts.m_SecondPoint);

            //auto& drawList = m_source->GetDrawList();

            CRectEx rectOfLine(p1.toPoint(), p2.toPoint());
            CRectEx rectTmp;
            std::vector<CDraw*> relatedDrawings;
            for (auto pDraw : m_source->GetDrawList())
            {
                auto rect = pDraw->CalcRect();
                if (pDraw->getDrawType() == DRAWTYPE_PIECE)
                {
                    CPiece* pPiece = (CPiece*)pDraw;
                    if (pPiece)
                    {
                        rect = BusinessUtility::calcPieceRect(pPiece);
                    }
                }

                if (rect.IntersectRect(rectOfLine, rectTmp))
                {
                    relatedDrawings.push_back(pDraw);
                }
            }

            std::vector<CDraw*> newPolygons;
            std::vector<CDraw*> toKeepCurves;
            std::vector<CDraw*> toRemoved;

            bridgePieces(relatedDrawings, p1, p2, m_source->m_dBridgeWidth, newPolygons, toKeepCurves, toRemoved);

            // clean up
            m_source->ClearAllSelect();

            for (auto polygon : newPolygons)
            {
                CGroup* pGroup = dynamic_cast<CGroup*>(polygon);
                if (pGroup)
                {
                    auto origList = pGroup->getOrigList();
                    for (auto item : origList)
                    {
                        auto it = std::find(m_source->GetDrawList().begin(), m_source->GetDrawList().end(), item);
                        if (it != m_source->GetDrawList().end())
                        {
                            m_source->RemoveDrawListNode(item);
                            m_source->RemoveSelListNode(polygon);
                        }
                    }
                }

                m_source->AppendDrawListNode(polygon);
                polygon->CalcRect();
            }

            for (auto pDraw : toRemoved)
            {
                m_source->RemoveDrawListNode(pDraw);
                m_source->m_SelList.removeOne(pDraw);
            }

            for (auto pDraw : toKeepCurves)
            {
                if (!pDraw) {
                    LOG_WARNING("pDraw is null in toKeepCurves");
                    continue;
                }
                if (!m_source->GetDrawList().contains(pDraw))
                {
                    m_source->AppendDrawListNode(pDraw);
                }
            }

            CurrentDrawEnd();
        }
    }
    else if (m_ViewSubType == OP_SET_BREAK_LINE) {//画线裁断
        if (m_iDrawStep == -1) {
            m_iDrawStep = 0;
        }
        else if (m_iDrawStep == 0)
        {
            m_source->m_KeySts.m_mouseMovePt = logic_point;
            m_source->m_KeySts.m_SecondPoint = m_source->m_KeySts.m_mouseMovePt;
            auto p1 = m_source->m_KeySts.m_FirstPoint;
            auto p2 = m_source->m_KeySts.m_SecondPoint;

            auto& drawList = m_source->m_DrawList;
            auto& selList = m_source->m_SelList;

            CRectEx rectOfLine(p1, p2);
            CRectEx rectTmp;
            std::vector<CDraw*> relatedDrawings;
            for (auto pDraw : drawList)
            {
                if (!pDraw) {
                    LOG_WARNING("pDraw is null in drawList");
                    continue;
                }
                auto rect = pDraw->CalcRect();
                if (rect.IntersectRect(rectOfLine, rectTmp))
                {
                    relatedDrawings.push_back(pDraw);
                }
            }

            std::vector<CDraw*> newCurves;
            std::vector<CDraw*> toRemoveDrawings;
            std::vector<Curve*> toKeepCurves;
            std::vector<Curve*> toDeleteCurves;
            BusinessUtility::cutDrawings(relatedDrawings, GeoUtility::toMPoint(p1), GeoUtility::toMPoint(p2), newCurves, toRemoveDrawings, toDeleteCurves, toKeepCurves);

            for (auto pToRemove : toRemoveDrawings)
            {
                auto it = std::find(drawList.begin(), drawList.end(), pToRemove);
                if (it != drawList.end())
                {
                    it = drawList.erase(it);
                }
            }

            for (auto toRemoveDrawing : toRemoveDrawings)
            {
                if (toRemoveDrawing->getDrawType() == DRAWTYPE_CURVE)
                {
                    delete toRemoveDrawing;
                    toRemoveDrawing = nullptr;
                }
                else
                {
                    for (auto toDeleteCurve : toDeleteCurves)
                    {
                        bool ok = BusinessUtility::deleteCurveFromDrawing(toRemoveDrawing, toDeleteCurve);
                    }
                }
            }

            selList.clear();

            for (auto c : newCurves)
            {
                drawList.append(c);
            }

            for (auto c : toKeepCurves)
            {
                if (!drawList.contains(c))
                {
                    drawList.append(c);
                }
            }

            CurrentDrawEnd();
        }
    }
    else if (m_ViewSubType == OP_SET_BREAK_POINT) {//打点裁断
        int elementIndex = -1;
        int nodeIndex = -1;
        MPoint ptCatch{};
        int idx = CatchElement(event->pos(), &elementIndex, &nodeIndex, &ptCatch);

        if (idx >= 0 && elementIndex >= 0)
        {
            CDraw* pDraw = m_source->GetDrawListNode(idx);
            auto drawType = pDraw->getDrawType();
            if (drawType == DRAWTYPE_CURVE || drawType == DRAWTYPE_CIRCLE || drawType == DRAWTYPE_ELLIPSE)
            {
                Curve* pCurve = dynamic_cast<Curve*>(pDraw);

                if (pCurve)
                {
                    std::optional<std::vector<Curve*>> maybeCurves = GeoUtility::splitCurve(pCurve, elementIndex, nodeIndex, ptCatch);

                    if (!maybeCurves.has_value())
                    {
                        return;
                    }
                    auto curves = maybeCurves.value();
                    int s = curves.size();
                    if (s <= 1)
                    {
                        return;
                    }

                    m_source->RemoveDrawListNode(pCurve);
                    m_source->RemoveSelListNode(pCurve);
                    pCurve->ClearEleList();
                    delete pCurve;
                    pCurve = nullptr;

                    for (auto c : curves)
                    {
                        c->HighLightElement(-1, -1, QPoint(0, 0));//重置绘制状态
                        m_source->AppendDrawListNode(c);
                    }

                    if (m_source->m_nBreakCurveSerial == 0) {
                        m_source->SetViewType(VIEWTYPE_SEL, OP_EMPTY);
                    }
                    m_source->AddNewDo(m_source->m_strCurSelCadId);
                    m_source->update();
                }
            }
        }
    }
    else if (m_ViewSubType == OP_SELECT_PROCESS) {//选中加工
        // 使用新的函数，直接获取 Curve 列表
        QList<Curve*> curveList;
        int startCurveIndex = 0;
        int startElemIndex = 0;
        int startNodeIndex = 0;
        MPoint startPoint;

        bool success = CatchElementForProcess(
            event->pos(),
            curveList,
            &startCurveIndex,
            &startElemIndex,
            &startNodeIndex,
            &startPoint
        );

        LOG_INFO(QString("OP_SELECT_PROCESS: success=%1, curveListSize=%2, startElemId=%3, startNodeId=%4")
            .arg(success).arg(curveList.size()).arg(startElemIndex).arg(startNodeIndex).toStdString());

        if (success && !curveList.isEmpty())
        {
            // 发送信号，传递 Curve 列表、起始位置信息
            LOG_INFO(QString("OP_SELECT_PROCESS: Emitting signal with xpos=%1, ypos=%2")
                .arg(startPoint.x()).arg(startPoint.y()).toStdString());
            emit createCutDataWithCurveList(curveList, startElemIndex, startNodeIndex, startPoint.x(), startPoint.y(), true);
            m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_NULL);
        }
        else
        {
            //退出选中加工
            emit createCutDataWithCurveList(QList<Curve*>(), 0, 0, 0, 0, false);
        }
    }
    else if (m_ViewSubType == OP_CUT_SURPLUS) {
        if (m_source->m_nModifyCutCurveSerial == 0) {
            m_source->SetViewType(VIEWTYPE_SEL, OP_EMPTY);
        }

        int elementIndex = -1;
        int nodeIndex = -1;
        MPoint ptCatch{};
        int idx = CatchElement(event->pos(), &elementIndex, &nodeIndex, &ptCatch);

        if (idx >= 0 && elementIndex >= 0)
        {
            CDraw* pDraw = m_source->GetDrawListNode(idx);
            auto drawType = pDraw->getDrawType();
            if (drawType == DRAWTYPE_CURVE || drawType == DRAWTYPE_CIRCLE || drawType == DRAWTYPE_ELLIPSE)
            {
                Curve* pCurve = dynamic_cast<Curve*>(pDraw);

                if (pCurve)
                {
                    auto pEle = pCurve->GetEleListNode(elementIndex);
                    CutKey cutKey{};
                    cutKey.pCurve = pCurve;
                    cutKey.eleId = elementIndex;

                    std::vector<ElementBase*> subEles;
                    if (m_subEleMap.get(cutKey, subEles))
                    {
                        int onEleId = -1;

                        if (subEles.size() > 0)
                        {
                            onEleId = BusinessUtility::onWhichEle(ptCatch, subEles);

                            if (onEleId >= 0)
                            {
                                int toDeleteEleId = onEleId;
                                std::vector<Curve*> newCurves = BusinessUtility::splitCurveBySubEle(pCurve, subEles, elementIndex, toDeleteEleId);

                                // don't delete it if it is alone
                                if (newCurves.size() > 0)
                                {
                                    m_source->RemoveDrawListNode(pCurve);
                                    m_source->RemoveSelListNode(pCurve);
                                    pCurve->ClearEleList();
                                    delete pCurve;
                                    pCurve = nullptr;
                                }

                                for (auto c : newCurves)
                                {
                                    c->HighLightElement(-1, -1, QPoint(0, 0));//重置绘制状态
                                    m_source->AppendDrawListNode(c);
                                }

                                m_source->AddNewDo(m_source->m_strCurSelCadId);
                            }
                        }
                        else
                        {
                            bool bOneEdgeCircle = GeoUtility::isOneEdgeCircle(pCurve);
                            int n = pCurve->GetEleListCount();
                            auto pEle = pCurve->GetEleListNode(0);
                            bool bPolyline = false;

                            if (pEle == ELEMENT_POLYLINE) {
                                if (ElementPolyline* pPolyline = (ElementPolyline*)(pEle))
                                {
                                    bPolyline = true;
                                }
                            }

                            m_source->AddNewDo(m_source->m_strCurSelCadId);
                        }
                    }
                    else
                    {
                        bool bOneEdgeCircle = GeoUtility::isOneEdgeCircle(pCurve);
                        int n = pCurve->GetEleListCount();
                        auto pEle = pCurve->GetEleListNode(0);
                        bool bPolyline = false;

                        if (pEle->getElementType() == ELEMENT_POLYLINE) {
                            if (ElementPolyline* pPolyline = (ElementPolyline*)(pEle))
                            {
                                pCurve->RemoveOneEleList(pEle);
                                delete pEle;
                                pEle = nullptr;
                            }
                        }
                    }
                }
            }
        }
    }
    else if (m_ViewSubType == OP_EXTEND_CURVE) {
        m_source->SetViewType(VIEWTYPE_SEL, OP_EMPTY);

        int elementIndex = -1;
        int nodeIndex = -1;
        MPoint ptCatch{};
        int idx = CatchElement(event->pos(), &elementIndex, &nodeIndex, &ptCatch);

        if (idx >= 0 && elementIndex >= 0)
        {
            CDraw* pDraw = m_source->GetDrawListNode(idx);
            if (pDraw->getDrawType() == DRAWTYPE_CURVE) {

                Curve* pCurve = dynamic_cast<Curve*>(pDraw);

                if (pCurve && !GeoUtility::isClosedCurve(pCurve))
                {
                    int nTerminal = BusinessUtility::isNearCurveTerminal(pCurve, elementIndex, nodeIndex, ptCatch);
                    if (nTerminal >= 0)
                    {
                        bool extendFirstHalf = (nTerminal == 0);

                        bool bChecked = true;
                        if (m_extMap.find(pCurve) == m_extMap.end())
                        {
                            bChecked = false;
                        }
                        else
                        {
                            auto extInfo = m_extMap[pCurve];

                            if ((extendFirstHalf && !extInfo.startCalculated) || (!extendFirstHalf && !extInfo.endCalculated))
                            {
                                bChecked = false;
                            }
                        }

                        if (bChecked)
                        {
                            auto& extInfo = m_extMap[pCurve];

                            MPoint newPt;
                            if (extendFirstHalf && extInfo.maybeNewStartPt)
                            {
                                newPt = extInfo.maybeNewStartPt.value();
                            }
                            else if (!extendFirstHalf && extInfo.maybeNewEndPt)
                            {
                                newPt = extInfo.maybeNewEndPt.value();
                            }

                            BusinessUtility::extCurveTerminal(pCurve, newPt, extendFirstHalf);
                            pDraw->HighLightElement(-1, -1, QPoint(0, 0));//重置绘制状态
                            m_source->AddNewDo(m_source->m_strCurSelCadId);
                            m_source->update();
                            //m_extMap.clear();
                        }
                    }
                }
            }
        }

        for (auto& tDraw : m_source->GetDrawList()) {
            QMutexLocker locker(&m_source->_sourct_mutex);
            //m_source->source_lock("OnLButtonDownDraw");//lxz
            tDraw->HighLightElement(-1, -1, QPoint(0, 0));//重置绘制状态
            //m_source->source_unlock("OnLButtonDownDraw");//lxz
        }
    }
    else if (m_ViewSubType == OP_CHAMFER) {
        if (m_source->m_nManualChamferSerial == 0) {
            m_source->SetViewType(VIEWTYPE_SEL, OP_EMPTY);
        }

        if (m_maybeCatchInfoWithEle.has_value())
        {
            QMutexLocker locker(&m_source->_sourct_mutex);
            //m_source->source_lock("OP_CHAMFER");////lxz
            auto catchInfo = m_maybeCatchInfoWithEle.value();
            auto pCurve = catchInfo.pCurve;
            int eleId = catchInfo.eleId;
            int ptId = catchInfo.ptId;
            auto ptOnEle = catchInfo.ptCatch;
            ElementArc* pSmoothArc = nullptr;
            if (std::holds_alternative<ElementArc*>(catchInfo.pNewEle))
            {
                std::vector<int> ids = BusinessUtility::getLeadInIds(pCurve);

                pSmoothArc = std::get<ElementArc*>(catchInfo.pNewEle);

                bool ok = BusinessUtility::insertSmoothArc(pCurve, eleId, ptId, ptOnEle, pSmoothArc);
                pCurve->PopBackTmpListNode();

                pCurve->HighLightElement(-1, -1, QPoint(0, 0));//重置绘制状态

                if (ids.size() > 0)
                {
                    std::vector<CDraw*> curves{ pCurve };
                    QVariant qCurves;
                    qCurves.setValue(curves);

                    emit leader_line(curves);//发送启动引线功能，通知process_cad_2d类
                }
            }
            //m_source->source_unlock("OP_CHAMFER");//lxz

            m_source->AddNewDo(m_source->m_strCurSelCadId);
        }
    }
    else if (m_ViewSubType == OP_MANUAL_COOL_PT) {
        int elementIndex = -1;
        int nodeIndex = -1;
        MPoint ptCatch{};
        int idx = CatchElement(event->pos(), &elementIndex, &nodeIndex, &ptCatch);

        if (idx >= 0 && elementIndex >= 0)
        {
            CDraw* pDraw = m_source->GetDrawListNode(idx);
            if (pDraw->getDrawType() == DRAWTYPE_CURVE) {

                Curve* pCurve = dynamic_cast<Curve*>(pDraw);

                if (pCurve)
                {
                    QMutexLocker locker(&m_source->_sourct_mutex);
                    //m_source->source_lock("OnLButtonDownDraw");//lxz
                    int ok = BusinessUtility::coolDownManually(pCurve, elementIndex, nodeIndex, ptCatch);
                    //m_source->source_unlock("OnLButtonDownDraw");//lxz

                    if (ok)
                    {
                        pDraw->SetSelected(false);
                        pDraw->SetMouseOver(false);
                        pDraw->HighLightElement(-1, -1, QPoint(0, 0));//重置绘制状态

                        if (m_source->m_nCoolPointSerial == 0) {
                            m_source->SetViewType(VIEWTYPE_SEL, OP_EMPTY);
                        }
                        m_source->AddNewDo(m_source->m_strCurSelCadId);
                        m_source->update();

                        std::vector<CDraw*> curves{ pCurve };
                        QVariant qCurves;
                        qCurves.setValue(curves);

                        emit leader_line(curves);//发送启动引线功能，通知process_cad_2d类
                    }
                }
            }
        }
    }
    else if (m_ViewSubType == OP_SET_STOP_POS) {
        //        set_ini_para("m_dStopPosX", QString("%1").arg(logic_point.x() / DATA_UNIT)); //
        //        set_ini_para("m_dStopPosY", QString("%1").arg(logic_point.y() / DATA_UNIT)); //
        m_draw->m_ptStopPos = GeoUtility::toMPoint(logic_point);
        m_source->SetViewType(VIEWTYPE_SEL, OP_EMPTY);
        m_source->update();
        emit setStopPos(m_source->m_strCurSelCadId, QString("%1").arg(logic_point.x() / DATA_UNIT), QString("%1").arg(logic_point.y() / DATA_UNIT));
    }
    else if (m_ViewSubType == OP_SET_MOVE_POS) {
        //        set_ini_para("m_dMovePosX", QString("%1").arg(logic_point.x() / DATA_UNIT)); //
        //        set_ini_para("m_dMovePosY", QString("%1").arg(logic_point.y() / DATA_UNIT)); //
        m_draw->m_ptLocation = GeoUtility::toMPoint(logic_point);
        m_source->SetViewType(VIEWTYPE_SEL, OP_EMPTY);
        m_source->update();
        emit setStopPos(m_source->m_strCurSelCadId, QString("%1").arg(logic_point.x() / DATA_UNIT), QString("%1").arg(logic_point.y() / DATA_UNIT));
    }
    // 响应鼠标按下的函数
    if (m_source->m_tCurve != nullptr) {
        m_source->m_tCurve->m_drawtype = m_ViewSubType;//把绘制的曲线单元类型传入到对应的类
        QList<MPoint> ptList;
        m_source->m_tCurve->mousePressEvent(event, GeoUtility::toMPoint(logic_point), ptList);

        //因为修改了节点位置，所以增加节点放到外部去做
        if (m_ViewSubType == OP_LINE) {
            ElementPolyline* pPoly = (ElementPolyline*)m_source->m_tCurve;
            pPoly->AddPoint(GeoUtility::toMPoint(m_source->m_KeySts.m_mouseMovePt));
        }
    }
}

void DataOperate::OnMouseMoveDraw(QMouseEvent* event)
{
    if (!m_source) {
        LOG_ERROR("m_source is null in OnMouseMoveDraw");
        return;
    }

    CadPaintPara* paint_para = m_source->paint_para;
    if (!paint_para) {
        LOG_ERROR("paint_para is null");
        return;
    }

    // 如果没有图元或者临时变量为空则直接退出
    if (m_source->GetDrawList().isEmpty() || m_source->m_tCurve == nullptr)
    {
        return;
    }

    QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());//设备单位转逻辑单位
    m_source->m_KeySts.m_mouseMovePt = logic_point;
    if (m_ViewSubType == OP_RECTANGLE && false) {
        m_source->m_rect_w = logic_point.x() - m_source->m_rect_x;
        m_source->m_rect_h = logic_point.y() - m_source->m_rect_y;
        ElementPolyline::SetDrawRectW(m_source->m_rect_w);
        ElementPolyline::SetDrawRectH(m_source->m_rect_h);
    }
    else if (m_ViewSubType == OP_SQUARE && false) {
        m_source->m_rect_w = logic_point.x() - m_source->m_rect_x;
        m_source->m_rect_h = logic_point.y() - m_source->m_rect_y;

        int twidth = m_source->m_rect_w;
        int theight = m_source->m_rect_h;
        int tw = 1;
        int th = 1;
        if (twidth < 0) {
            twidth *= -1;
            tw = -1;
        }
        if (theight < 0) {
            theight *= -1;
            th = -1;
        }
        //求出长度宽度较短的值，长度只有正值
        m_source->m_rect_w = twidth < theight ? m_source->m_rect_w : m_source->m_rect_h;
        m_source->m_rect_h = m_source->m_rect_w;

        //得到较短长度之后，需要恢复尺寸原有的正负符号
        if (m_source->m_rect_w * tw < 0) {//乘积小于0说明正负符号发生过变化
            m_source->m_rect_w *= -1;
        }
        if (m_source->m_rect_h * th < 0) {
            m_source->m_rect_h *= -1;
        }
        ElementPolyline::SetDrawRectW(m_source->m_rect_w);
        ElementPolyline::SetDrawRectH(m_source->m_rect_h);
    }
    else if (m_ViewSubType == OP_ELLIPSE) {
    }
    else if (m_ViewSubType == OP_CIRCLE) {
    }
    else if (m_ViewSubType == OP_3PT_ARC)
    {
    }
    else if (m_ViewSubType == OP_SCAN_ARC)
    {
    }
    else if (m_ViewSubType == OP_POLYLINE) {
        m_source->m_KeySts.m_mouseMovePt = logic_point;
    }

    m_source->m_tCurve->m_drawtype = m_ViewSubType;//把绘制的曲线单元类型传入到对应的类
    QList<MPoint> ptList;
    m_source->m_tCurve->mouseMoveEvent(event, GeoUtility::toMPoint(logic_point), ptList);

    return;
}

void DataOperate::OnHoverMoveDraw(QHoverEvent* event)
{
    CadPaintPara* paint_para = m_source->paint_para;
    // 如果没有图元或者临时变量为空则直接退出
//    if (m_source->m_DrawList.isEmpty())
//        return;

    QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());//设备单位转逻辑单位

    int nCatch = OnCheckCatch(logic_point, event->pos());
    if (m_ViewSubType == OP_POLYLINE || m_ViewSubType == OP_SINGLE_LINE || m_ViewSubType == OP_MEASURE_DIST) {
        if (m_source->m_KeySts.nLButtonTimes == 0) {
            m_source->m_ptLastLogic = QPoint(-1000000, -1000000);//实现鼠标第一次点击时不生成极轴
        }
        OnCheckPageAxis(logic_point, m_source->m_ptLastLogic, event->pos());
    }

    m_source->m_KeySts.m_mouseMovePt = logic_point;

    if (m_ViewSubType == OP_RECTANGLE) {
        m_source->m_rect_w = logic_point.x() - m_source->m_rect_x;
        m_source->m_rect_h = logic_point.y() - m_source->m_rect_y;
        ElementPolyline::SetDrawRectW(m_source->m_rect_w);
        ElementPolyline::SetDrawRectH(m_source->m_rect_h);
        ElementPolyline::SetDrawRectX(m_source->m_rect_x);
        ElementPolyline::SetDrawRectY(m_source->m_rect_y);
    }
    else if (m_ViewSubType == OP_ARC_RECTANGLE) {
        if (m_iDrawStep == 0) {
            m_source->m_rect_w = logic_point.x() - m_source->m_rect_x;
            m_source->m_rect_h = logic_point.y() - m_source->m_rect_y;
            ElementPolyline::SetDrawRectW(m_source->m_rect_w);
            ElementPolyline::SetDrawRectH(m_source->m_rect_h);
            m_source->m_KeySts.m_SecondPoint = logic_point;

            Curve* pCurve = (Curve*)m_source->m_pCurDraw;

            ElementPolyline* pPolyline = (ElementPolyline*)(pCurve->GetEleListNode(0));
            ElementPolyline* pPolyline1 = (ElementPolyline*)(pCurve->GetEleListNode(1));
            ElementPolyline* pPolyline2 = (ElementPolyline*)(pCurve->GetEleListNode(2));
            ElementPolyline* pPolyline3 = (ElementPolyline*)(pCurve->GetEleListNode(3));

            //添加第一段直线
            pPolyline->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
            MPoint ptLineStart = MPoint(m_source->m_rect_x, m_source->m_rect_y);
            MPoint ptLineEnd = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y);
            pPolyline->SetPtListNode(0, ptLineStart);
            pPolyline->SetPtListNode(1, ptLineEnd);
            pPolyline->m_elementRect.reset();
            pPolyline->CalcRect();

            //添加第二段圆弧
            pPolyline1->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
            ptLineStart = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y);
            ptLineEnd = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y + m_source->m_rect_h);
            pPolyline1->SetPtListNode(0, ptLineStart);
            pPolyline1->SetPtListNode(1, ptLineEnd);
            pPolyline1->m_elementRect.reset();
            pPolyline1->CalcRect();

            //添加第三段直线
            pPolyline2->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
            ptLineStart = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y + m_source->m_rect_h);
            ptLineEnd = MPoint(m_source->m_rect_x, m_source->m_rect_y + m_source->m_rect_h);
            pPolyline2->SetPtListNode(0, ptLineStart);
            pPolyline2->SetPtListNode(1, ptLineEnd);
            pPolyline2->m_elementRect.reset();
            pPolyline2->CalcRect();

            //添加第四段圆弧
            pPolyline3->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
            ptLineStart = MPoint(m_source->m_rect_x, m_source->m_rect_y + m_source->m_rect_h);
            ptLineEnd = MPoint(m_source->m_rect_x, m_source->m_rect_y);
            pPolyline3->SetPtListNode(0, ptLineStart);
            pPolyline3->SetPtListNode(1, ptLineEnd);
            pPolyline3->m_elementRect.reset();
            pPolyline3->CalcRect();
            m_source->update();
        }
        else if (m_iDrawStep == 1) {
            //上一个点与当前鼠标点的距离作为圆弧半径
            int nDist = CadMath::ndist(m_source->m_KeySts.m_mouseMovePt, m_source->m_KeySts.m_SecondPoint);
            Curve* pCurve = (Curve*)m_source->m_pCurDraw;
            pCurve->RemoveAllEleList();
            if (m_source->m_rect_h < 0) {
                int tmpY = m_source->m_rect_y;
                m_source->m_rect_y = logic_point.y();
                logic_point.setY(tmpY);
                m_source->m_rect_h = qAbs(m_source->m_rect_h);
            }
            if (m_source->m_rect_w < 0) {
                int tmpX = m_source->m_rect_x;
                m_source->m_rect_x = logic_point.x();
                logic_point.setY(tmpX);
                m_source->m_rect_w = qAbs(m_source->m_rect_w);
            }
            int minLen = qAbs(m_source->m_rect_h) < qAbs(m_source->m_rect_w) ? qAbs(m_source->m_rect_h) : qAbs(m_source->m_rect_w);
            if (nDist > minLen * 0.5) {
                nDist = minLen * 0.5;
            }
            if (nDist == 0) {
                //添加第一段直线
                ElementPolyline* pPolyline = new ElementPolyline();
                pPolyline->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
                MPoint ptLineStart = MPoint(m_source->m_rect_x, m_source->m_rect_y);
                MPoint ptLineEnd = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y);
                pPolyline->AddPoint(ptLineStart);
                pPolyline->AddPoint(ptLineEnd);
                pCurve->append((ElementBase*)pPolyline);
                m_source->m_tCurve = (ElementBase*)pPolyline;

                //添加第二段圆弧
                ElementPolyline* pPolyline1 = new ElementPolyline();
                pPolyline1->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
                ptLineStart = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y);
                ptLineEnd = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y + m_source->m_rect_h);
                pPolyline1->AddPoint(ptLineStart);
                pPolyline1->AddPoint(ptLineEnd);
                pCurve->append((ElementBase*)pPolyline1);
                m_source->m_tCurve = (ElementBase*)pPolyline1;

                //添加第三段直线
                ElementPolyline* pPolyline2 = new ElementPolyline();
                pPolyline2->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
                ptLineStart = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y + m_source->m_rect_h);
                ptLineEnd = MPoint(m_source->m_rect_x, m_source->m_rect_y + m_source->m_rect_h);
                pPolyline2->AddPoint(ptLineStart);
                pPolyline2->AddPoint(ptLineEnd);
                pCurve->append((ElementBase*)pPolyline2);

                //添加第四段圆弧
                ElementPolyline* pPolyline3 = new ElementPolyline();
                pPolyline3->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
                ptLineStart = MPoint(m_source->m_rect_x, m_source->m_rect_y + m_source->m_rect_h);
                ptLineEnd = MPoint(m_source->m_rect_x, m_source->m_rect_y);
                pPolyline3->AddPoint(ptLineStart);
                pPolyline3->AddPoint(ptLineEnd);
                pCurve->append((ElementBase*)pPolyline3);
                m_source->m_tCurve = (ElementBase*)pPolyline3;
            }
            else {
                //添加第一段直线

                MPoint ptLineStart = MPoint(m_source->m_rect_x + nDist, m_source->m_rect_y);
                MPoint ptLineEnd = MPoint(m_source->m_rect_x + m_source->m_rect_w - nDist, m_source->m_rect_y);
                int nTmpDist = CadMath::ndist(ptLineStart.toPoint(), ptLineEnd.toPoint());
                if (nTmpDist != 0) {
                    ElementPolyline* pPolyline = new ElementPolyline();
                    pPolyline->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
                    pPolyline->AddPoint(ptLineStart);
                    pPolyline->AddPoint(ptLineEnd);
                    pCurve->append((ElementBase*)pPolyline);
                    m_source->m_tCurve = (ElementBase*)pPolyline;
                }

                //添加第二段圆弧
                ElementArc* pArc = new ElementArc();
                int nRadius = qAbs(nDist);
                pArc->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
                pArc->setRadius(nRadius);
                pArc->setCCW(true);//顺时针
                MPoint ptArcStart = MPoint(m_source->m_rect_x + m_source->m_rect_w - nDist, m_source->m_rect_y);
                MPoint ptArcEnd = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y + nDist);
                MPoint ptArcMid = MPoint(m_source->m_rect_x + m_source->m_rect_w - nDist * (1 - 1 / qSqrt(2)), m_source->m_rect_y + nDist * (1 - 1 / qSqrt(2)));
                MPoint ptArcCen = MPoint(m_source->m_rect_x + m_source->m_rect_w - nDist, m_source->m_rect_y + nDist);
                pArc->setStart(ptArcStart);
                pArc->setEnd(ptArcEnd);
                pArc->setMiddle(ptArcMid);
                pArc->setCenter(ptArcCen);
                pArc->m_bFinished = true;
                pArc->m_cDrawStep = -1;
                pCurve->append((ElementBase*)pArc);

                //添加第三段直线
                ptLineStart = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y + nDist);
                ptLineEnd = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y + m_source->m_rect_h - nDist);
                nTmpDist = CadMath::ndist(ptLineStart.toPoint(), ptLineEnd.toPoint());
                if (nTmpDist != 0) {
                    ElementPolyline* pPolyline1 = new ElementPolyline();
                    pPolyline1->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
                    pPolyline1->AddPoint(ptLineStart);
                    pPolyline1->AddPoint(ptLineEnd);
                    pCurve->append((ElementBase*)pPolyline1);
                    m_source->m_tCurve = (ElementBase*)pPolyline1;
                }

                //添加第四段圆弧
                ElementArc* pArc1 = new ElementArc();
                pArc1->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
                pArc1->setRadius(nRadius);
                pArc1->setCCW(true);//顺时针
                ptArcStart = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y + m_source->m_rect_h - nDist);
                ptArcEnd = MPoint(m_source->m_rect_x + m_source->m_rect_w - nDist, m_source->m_rect_y + m_source->m_rect_h);
                ptArcMid = MPoint(m_source->m_rect_x + m_source->m_rect_w - nDist * (1 - 1 / qSqrt(2)), m_source->m_rect_y + m_source->m_rect_h - nDist * (1 - 1 / qSqrt(2)));
                ptArcCen = MPoint(m_source->m_rect_x + m_source->m_rect_w - nDist, m_source->m_rect_y + m_source->m_rect_h - nDist);
                pArc1->setStart(ptArcStart);
                pArc1->setEnd(ptArcEnd);
                pArc1->setMiddle(ptArcMid);
                pArc1->setCenter(ptArcCen);
                pArc1->m_bFinished = true;
                pArc1->m_cDrawStep = -1;
                pCurve->append((ElementBase*)pArc1);

                //添加第五段直线
                ptLineStart = MPoint(m_source->m_rect_x + m_source->m_rect_w - nDist, m_source->m_rect_y + m_source->m_rect_h);
                ptLineEnd = MPoint(m_source->m_rect_x + nDist, m_source->m_rect_y + m_source->m_rect_h);
                nTmpDist = CadMath::ndist(ptLineStart.toPoint(), ptLineEnd.toPoint());
                if (nTmpDist != 0) {
                    ElementPolyline* pPolyline2 = new ElementPolyline();
                    pPolyline2->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
                    pPolyline2->AddPoint(ptLineStart);
                    pPolyline2->AddPoint(ptLineEnd);
                    pCurve->append((ElementBase*)pPolyline2);
                }

                //添加第六段圆弧
                ElementArc* pArc2 = new ElementArc();
                pArc2->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
                pArc2->setRadius(nRadius);
                pArc2->setCCW(true);//顺时针
                ptArcStart = MPoint(m_source->m_rect_x + nDist, m_source->m_rect_y + m_source->m_rect_h);
                ptArcEnd = MPoint(m_source->m_rect_x, m_source->m_rect_y + m_source->m_rect_h - nDist);
                ptArcMid = MPoint(m_source->m_rect_x + nDist * (1 - 1 / qSqrt(2)), m_source->m_rect_y + m_source->m_rect_h - nDist * (1 - 1 / qSqrt(2)));
                ptArcCen = MPoint(m_source->m_rect_x + nDist, m_source->m_rect_y + m_source->m_rect_h - nDist);
                pArc2->setStart(ptArcStart);
                pArc2->setEnd(ptArcEnd);
                pArc2->setMiddle(ptArcMid);
                pArc2->setCenter(ptArcCen);
                pArc2->m_bFinished = true;
                pArc2->m_cDrawStep = -1;
                pCurve->append((ElementBase*)pArc2);

                //添加第七段圆弧
                ptLineStart = MPoint(m_source->m_rect_x, m_source->m_rect_y + m_source->m_rect_h - nDist);
                ptLineEnd = MPoint(m_source->m_rect_x, m_source->m_rect_y + nDist);
                nTmpDist = CadMath::ndist(ptLineStart.toPoint(), ptLineEnd.toPoint());
                if (nTmpDist != 0) {
                    ElementPolyline* pPolyline3 = new ElementPolyline();
                    pPolyline3->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
                    pPolyline3->AddPoint(ptLineStart);
                    pPolyline3->AddPoint(ptLineEnd);
                    pCurve->append((ElementBase*)pPolyline3);
                    m_source->m_tCurve = (ElementBase*)pPolyline3;
                }

                //添加第八段圆弧
                ElementArc* pArc3 = new ElementArc();
                pArc3->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
                pArc3->setRadius(nRadius);
                pArc3->setCCW(true);//顺时针
                ptArcStart = MPoint(m_source->m_rect_x, m_source->m_rect_y + nDist);
                ptArcEnd = MPoint(m_source->m_rect_x + nDist, m_source->m_rect_y);
                ptArcMid = MPoint(m_source->m_rect_x + nDist * (1 - 1 / qSqrt(2)), m_source->m_rect_y + nDist * (1 - 1 / qSqrt(2)));
                ptArcCen = MPoint(m_source->m_rect_x + nDist, m_source->m_rect_y + nDist);
                pArc3->setStart(ptArcStart);
                pArc3->setEnd(ptArcEnd);
                pArc3->setMiddle(ptArcMid);
                pArc3->setCenter(ptArcCen);
                pArc3->m_bFinished = true;
                pArc3->m_cDrawStep = -1;
                pCurve->append((ElementBase*)pArc3);
            }

            m_source->update();
            m_source->update();
            return;
        }
    }
    else if (m_ViewSubType == OP_RUNWAY_RECTANGLE) {
        if (m_iDrawStep == 0) {
            m_source->m_rect_w = qAbs(logic_point.x() - m_source->m_rect_x);
            m_source->m_rect_h = -qAbs(logic_point.y() - m_source->m_rect_y);

            ElementPolyline::SetDrawRectW(m_source->m_rect_w);
            ElementPolyline::SetDrawRectH(m_source->m_rect_h);
            m_source->m_KeySts.m_SecondPoint = logic_point;

            Curve* pCurve = (Curve*)m_source->m_pCurDraw;

            ElementPolyline* pPolyline = (ElementPolyline*)(pCurve->GetEleListNode(0));
            ElementArc* pArc = (ElementArc*)(pCurve->GetEleListNode(1));
            ElementPolyline* pPolyline2 = (ElementPolyline*)(pCurve->GetEleListNode(2));
            ElementArc* pArc2 = (ElementArc*)(pCurve->GetEleListNode(3));

            //添加第一段直线
            pPolyline->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
            MPoint ptLineStart = MPoint(m_source->m_rect_x, m_source->m_rect_y);
            MPoint ptLineEnd = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y);
            pPolyline->SetPtListNode(0, ptLineStart);
            pPolyline->SetPtListNode(1, ptLineEnd);
            pPolyline->m_elementRect.reset();
            pPolyline->CalcRect();

            //添加第二段圆弧
            int nRadius = m_source->m_rect_h * 0.5;
            pArc->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
            pArc->setRadius(nRadius);
            pArc->setCCW(false);//顺时针
            MPoint ptArcStart = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y);
            MPoint ptArcEnd = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y + m_source->m_rect_h);
            MPoint ptArcMid = MPoint(m_source->m_rect_x + m_source->m_rect_w - nRadius, m_source->m_rect_y + 0.5 * m_source->m_rect_h);
            MPoint ptArcCen = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y + 0.5 * m_source->m_rect_h);
            pArc->setStart(ptArcStart);
            pArc->setEnd(ptArcEnd);
            pArc->setMiddle(ptArcMid);
            pArc->setCenter(ptArcCen);
            pArc->m_bFinished = true;
            pArc->m_cDrawStep = -1;

            //添加第三段直线
            pPolyline2->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
            ptLineStart = MPoint(m_source->m_rect_x + m_source->m_rect_w, m_source->m_rect_y + m_source->m_rect_h);
            ptLineEnd = MPoint(m_source->m_rect_x, m_source->m_rect_y + m_source->m_rect_h);
            pPolyline2->SetPtListNode(0, ptLineStart);
            pPolyline2->SetPtListNode(1, ptLineEnd);
            pPolyline2->m_elementRect.reset();
            pPolyline2->CalcRect();

            //添加第四段圆弧
            pArc2->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
            pArc2->setRadius(nRadius);
            pArc2->setCCW(false);//顺时针
            ptArcStart = MPoint(m_source->m_rect_x, m_source->m_rect_y + m_source->m_rect_h);
            ptArcEnd = MPoint(m_source->m_rect_x, m_source->m_rect_y);
            ptArcMid = MPoint(m_source->m_rect_x + nRadius, m_source->m_rect_y + 0.5 * m_source->m_rect_h);
            ptArcCen = MPoint(m_source->m_rect_x, m_source->m_rect_y + 0.5 * m_source->m_rect_h);
            pArc2->setStart(ptArcStart);
            pArc2->setEnd(ptArcEnd);
            pArc2->setMiddle(ptArcMid);
            pArc2->setCenter(ptArcCen);
            pArc2->m_bFinished = true;
            pArc2->m_cDrawStep = -1;
        }
        else if (m_iDrawStep == 1) {
            //上一个点与当前鼠标点的距离作为圆弧半径
            int nDist = CadMath::ndist(m_source->m_KeySts.m_mouseMovePt, m_source->m_KeySts.m_SecondPoint);

            update();
            return;
        }
    }
    else if (m_ViewSubType == OP_SQUARE) {
        m_source->m_rect_w = logic_point.x() - m_source->m_rect_x;
        m_source->m_rect_h = logic_point.y() - m_source->m_rect_y;

        int twidth = m_source->m_rect_w;
        int theight = m_source->m_rect_h;
        int tw = 1;
        int th = 1;
        if (twidth < 0) {
            twidth *= -1;
            tw = -1;
        }
        if (theight < 0) {
            theight *= -1;
            th = -1;
        }
        //求出长度宽度较短的值，长度只有正值
        m_source->m_rect_w = twidth < theight ? m_source->m_rect_w : m_source->m_rect_h;
        m_source->m_rect_h = m_source->m_rect_w;

        //得到较短长度之后，需要恢复尺寸原有的正负符号
        if (m_source->m_rect_w * tw < 0) {//乘积小于0说明正负符号发生过变化
            m_source->m_rect_w *= -1;
        }
        if (m_source->m_rect_h * th < 0) {
            m_source->m_rect_h *= -1;
        }
        ElementPolyline::SetDrawRectW(m_source->m_rect_w);
        ElementPolyline::SetDrawRectH(m_source->m_rect_h);
    }
    else if (m_ViewSubType == OP_POLYLINE) {
        m_source->m_KeySts.m_mouseMovePt = logic_point;
    }
    else if (m_ViewSubType == OP_LINE) {
        m_source->m_KeySts.m_mouseMovePt = logic_point;
        qreal offsetX = 0;
        offsetX = qFabs(m_source->m_KeySts.m_SecondPoint.x() - logic_point.x());
        qreal offsetY = 0;
        offsetY = qFabs(m_source->m_KeySts.m_SecondPoint.y() - logic_point.y());
        if (offsetX > offsetY)
            m_source->m_KeySts.m_mouseMovePt.setY(m_source->m_KeySts.m_SecondPoint.y());
        else
            m_source->m_KeySts.m_mouseMovePt.setX(m_source->m_KeySts.m_SecondPoint.x());
    }
    else if (m_ViewSubType == OP_SPLINE) {
        m_source->m_KeySts.m_mouseMovePt = logic_point;
    }
    else if (m_ViewSubType == OP_3PT_ARC || m_ViewSubType == OP_SCAN_ARC)
    {
        if (m_source->m_tCurve != nullptr) {
            QList<MPoint> ptList;
            m_source->m_tCurve->hoverMoveEvent(event, GeoUtility::toMPoint(logic_point), ptList);
        }
    }
    else if (m_ViewSubType == OP_CIRCLE) {
        if (m_source->m_tCurve != nullptr) {
            QList<MPoint> ptList;
            m_source->m_tCurve->hoverMoveEvent(event, GeoUtility::toMPoint(logic_point), ptList);
        }
    }
    else if (m_ViewSubType == OP_ELLIPSE) {
        if (m_source->m_tCurve != nullptr) {
            QList<MPoint> ptList;
            m_source->m_tCurve->hoverMoveEvent(event, GeoUtility::toMPoint(logic_point), ptList);
        }
    }
    else if (m_ViewSubType == OP_POLYGON) {
        m_source->m_rect_w = logic_point.x() - m_source->m_rect_x;
        m_source->m_rect_h = logic_point.y() - m_source->m_rect_y;
        ElementPolyline::SetDrawRectW(m_source->m_rect_w);
        ElementPolyline::SetDrawRectH(m_source->m_rect_h);

        if (m_source->m_tCurve != nullptr) {
            ElementPolyline* pPolyline = (ElementPolyline*)(m_source->m_tCurve);
            pPolyline->CreatePolygon(GeoUtility::toMPoint(logic_point), m_nPolygonSideNum);
            pPolyline->m_elementRect.reset();
        }
    }
    else if (m_ViewSubType == OP_MEASURE_CURVE)
    {
        int elementIndex = -1;
        int nodeIndex = -1;
        MPoint ptCatch{};
        int idx = CatchElement(event->pos(), &elementIndex, &nodeIndex, &ptCatch);

        if (m_iDrawStep == 0)
        {//动态生成测量曲线
            int elementIndex = -1;
            int nodeIndex = -1;
            MPoint ptCatch{};
            int idx = CatchElement(event->pos(), &elementIndex, &nodeIndex, &ptCatch);

            if (idx >= 0 && elementIndex >= 0)
            {
                CDraw* pDraw = m_source->GetDrawListNode(idx);
                if (pDraw->getDrawType() == DRAWTYPE_CURVE) {

                    Curve* pCurve = dynamic_cast<Curve*>(pDraw);

                    //                pDraw->HighLightElement(-1, -1, QPoint(0, 0));//重置绘制状态

                    if (pCurve && m_maybeCatchInfo)
                    {
                        auto& catchInfo = m_maybeCatchInfo.value();
                        if (pCurve == catchInfo.pCurve)
                        {
                            int ele1Id = catchInfo.eleId;
                            int pt1Id = catchInfo.ptId;
                            MPoint pt1OnEle = catchInfo.ptCatch;

                            std::vector<EleBasePtr> eles = BusinessUtility::clonePartOfCurve(pCurve, ele1Id, pt1Id, pt1OnEle, elementIndex, nodeIndex, ptCatch);

                            double totalLen = BusinessUtility::calcElementsLength(eles);
                            m_source->m_dMeasureLen = totalLen / DATA_UNIT;

                            pCurve->clear_temporary_list();
                            for (auto pEle : eles)
                            {
                                if (!pEle)
                                {
                                    continue;
                                }

                                if (pEle->getElementType() == ELEMENT_ARC) {
                                    pEle->m_cDrawStep = -1;
                                    pEle->m_bFinished = true;
                                }

                                pCurve->PushBackTmpListNode(pEle);
                            }
                            m_source->update();
                        }

                        //测试轨迹跟踪功能
                        if (pCurve && false) {
                            std::optional<Curve*>  pStdCurve;
                            pStdCurve = BusinessUtility::clonePartOfCurveWithStartByNearPt(pCurve, ptCatch);
                            pCurve->clear_temporary_list();
                            if (pStdCurve) {
                                Curve* pNewCurve = pStdCurve.value();
                                for (auto pEle : pNewCurve->GetEleList())
                                {
                                    if (!pEle)
                                    {
                                        continue;
                                    }

                                    if (pEle->getElementType() == ELEMENT_ARC) {
                                        pEle->m_cDrawStep = -1;
                                        pEle->m_bFinished = true;
                                    }

                                    pCurve->PushBackTmpListNode(pEle);
                                }
                            }
                        }
                    }
                    else
                    {
                        m_maybeCatchInfo.reset();
                    }
                }
            }
        }
    }
    else if (m_ViewSubType == OP_MEASURE_DIST) {
        m_source->m_KeySts.m_mouseMovePt = logic_point;
    }
    else if (m_ViewSubType == OP_MODIFY_START)
    {
        for (auto tDraw : m_source->GetDrawList()) {
            if (tDraw == nullptr) {
                continue;
            }
            QMutexLocker locker(&m_source->_sourct_mutex);
            //m_source->source_lock("OnHoverMoveDraw");//lxz
            tDraw->HighLightElement(-1, -1, QPoint(0, 0));//重置绘制状态
            //m_source->source_unlock("OnHoverMoveDraw");//lxz
        }

        int elementIndex = -1;
        int nodeIndex = -1;
        MPoint ptCatch{};
        bool catchEleWithTech = false;
        CatchElement(event->pos(), &elementIndex, &nodeIndex, &ptCatch, catchEleWithTech);
    }
    else if (m_ViewSubType == OP_SET_BRIDGE) {
    }
    else if (m_ViewSubType == OP_SET_BREAK_POINT) {//打点裁断
        foreach(auto tDraw, m_source->GetDrawList()) {
            QMutexLocker locker(&m_source->_sourct_mutex);
            //m_source->source_lock("OnHoverMoveDraw");//lxz
            if (tDraw == nullptr) {
                //m_source->source_unlock("OnHoverMoveDraw");//lxz
                continue;
            }
            tDraw->HighLightElement(-1, -1, QPoint(0, 0));//重置绘制状态
            //m_source->source_unlock("OnHoverMoveDraw");//lxz
        }
        CatchElement(event->pos());
    }
    else if (m_ViewSubType == OP_SELECT_PROCESS) {//选中加工
        foreach(auto tDraw, m_source->GetDrawList()) {
            QMutexLocker locker(&m_source->_sourct_mutex);
            //m_source->source_lock("OnHoverMoveDraw");//lxz
            if (tDraw == nullptr) {
                //m_source->source_unlock("OnHoverMoveDraw");//lxz
                continue;
            }

            tDraw->HighLightElement(-1, -1, QPoint(0, 0));//重置绘制状态
            //m_source->source_unlock("OnHoverMoveDraw");//lxz
        }
        CatchElement(event->pos());
    }
    else if (m_ViewSubType == OP_CUT_SURPLUS) {//裁剪多余
        int elementIndex = -1;
        int nodeIndex = -1;
        MPoint ptCatch{};
        foreach(auto tDraw, m_source->GetDrawList()) {
            QMutexLocker locker(&m_source->_sourct_mutex);
            //m_source->source_lock("OnHoverMoveDraw");//lxz
            if (tDraw == nullptr) {
                //m_source->source_unlock("OnHoverMoveDraw");//lxz
                continue;
            }

            tDraw->HighLightElement(-1, -1, QPoint(0, 0));//重置绘制状态
            //m_source->source_unlock("OnHoverMoveDraw");//lxz
        }
        int idx = CatchElement(event->pos(), &elementIndex, &nodeIndex, &ptCatch);

        if (idx >= 0 && elementIndex >= 0)
        {
            CDraw* pDraw = m_source->GetDrawListNode(idx);
            auto drawType = pDraw->getDrawType();
            if (drawType == DRAWTYPE_CURVE || drawType == DRAWTYPE_CIRCLE || drawType == DRAWTYPE_ELLIPSE)
            {
                Curve* pCurve = dynamic_cast<Curve*>(pDraw);

                QList<CDraw*>  drawlist = m_source->GetDrawList();
                CRectEx bigRect = BusinessUtility::calcRect(drawlist);

                if (pCurve)
                {
                    auto pEle = pCurve->GetEleListNode(elementIndex);
                    CutKey cutKey{};
                    cutKey.pCurve = pCurve;
                    cutKey.eleId = elementIndex;

                    std::vector<ElementBase*> vec;
                    if (!m_subEleMap.get(cutKey, vec))
                    {
                        const auto& eles = pCurve->GetEleList();
                        std::set<ElementBase*> toIgnoreEles{ pEle };

                        //auto splitArcPair = BusinessUtility::divideEllipseByNear( pCurve, elementIndex, drawlist);

                        QList<CDraw*> drawlist = m_source->GetDrawList();
                        auto subEles = BusinessUtility::divideByNear(pEle, toIgnoreEles, drawlist);
                        m_subEleMap.insert(cutKey, subEles);
                    }
                }
            }
        }
    }
    else if (m_ViewSubType == OP_EXTEND_CURVE) {//延申曲线
        int elementIndex = -1;
        int nodeIndex = -1;
        MPoint ptCatch{};
        foreach(auto tDraw, m_source->m_DrawList) {
            if (tDraw == nullptr) {
                continue;
            }

            tDraw->HighLightElement(-1, -1, QPoint(0, 0));//重置绘制状态
        }

        int idx = CatchElement(event->pos(), &elementIndex, &nodeIndex, &ptCatch);

        if (idx >= 0 && elementIndex >= 0)
        {
            CDraw* pDraw = m_source->m_DrawList[idx];
            if (pDraw->getDrawType() == DRAWTYPE_CURVE) {
                Curve* pCurve = dynamic_cast<Curve*>(pDraw);

                CRectEx bigRect = BusinessUtility::calcRect(m_source->m_DrawList);

                if (pCurve && !GeoUtility::isClosedCurve(pCurve))
                {
                    int nTerminal = BusinessUtility::isNearCurveTerminal(pCurve, elementIndex, nodeIndex, ptCatch);
                    if (nTerminal >= 0)
                    {
                        bool extendFirstHalf = (nTerminal == 0);

                        bool bChecked = true;
                        //                    if (m_extMap.find(pCurve) == m_extMap.end())
                        //                    {
                        //                        bChecked = false;
                        //                    }
                        //                    else
                        //                    {
                        //                        auto extInfo = m_extMap[pCurve];

                        //                        if ((extendFirstHalf && !extInfo.startCalculated) || (!extendFirstHalf && !extInfo.endCalculated))
                        //                        {
                        //                            bChecked = false;
                        //                        }
                        //                    }

                        if (!bChecked || true)
                        {
                            auto maybeNearestPt = BusinessUtility::extendToNear(pCurve, elementIndex, nodeIndex, ptCatch, bigRect, m_source->m_DrawList, extendFirstHalf);
                            if (maybeNearestPt)
                            {
                                auto& nearestPt = maybeNearestPt.value();
                                if (m_extMap.find(pCurve) == m_extMap.end() || true)
                                {
                                    ExtInfo extInfo{};
                                    if (extendFirstHalf)
                                    {
                                        extInfo.startCalculated = true;
                                        extInfo.maybeNewStartPt = nearestPt;
                                    }
                                    else
                                    {
                                        extInfo.endCalculated = true;
                                        extInfo.maybeNewEndPt = nearestPt;
                                    }

                                    m_extMap[pCurve] = extInfo;

                                    pCurve->clear_temporary_list();
                                    ElementBase* pExtendedPart = BusinessUtility::makeExtendedPartAtTerminal(pCurve, nearestPt, extendFirstHalf);
                                    pCurve->PushBackTmpListNode(pExtendedPart);
                                }
                                else
                                {
                                    auto& extInfo = m_extMap[pCurve];
                                    if (extendFirstHalf)
                                    {
                                        extInfo.startCalculated = true;
                                        extInfo.maybeNewStartPt = nearestPt;
                                    }
                                    else
                                    {
                                        extInfo.endCalculated = true;
                                        extInfo.maybeNewEndPt = nearestPt;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    else if (m_ViewSubType == OP_CHAMFER) {
        int elementIndex = -1;
        int nodeIndex = -1;
        MPoint ptCatch{};
        foreach(auto tDraw, m_source->m_DrawList) {
            if (tDraw == nullptr) {
                continue;
            }

            tDraw->HighLightElement(-1, -1, QPoint(0, 0));//重置绘制状态
        }
        int idx = CatchElement(event->pos(), &elementIndex, &nodeIndex, &ptCatch);

        if (idx >= 0 && elementIndex >= 0)
        {
            CDraw* pDraw = m_source->m_DrawList[idx];
            Curve* pCurve = nullptr;

            if (pDraw->getDrawType() == DRAWTYPE_CURVE) {
                pCurve = dynamic_cast<Curve*>(pDraw);
            }
            else if (pDraw->getDrawType() == DRAWTYPE_GROUP)
            {
                CGroup* pGroup = dynamic_cast<CGroup*>(pDraw);
                if (pGroup)
                {
                    auto items = pGroup->getGroupList();
                    if (items.size() == 1 && items.at(0)->getDrawType() == DRAWTYPE_CURVE)
                    {
                        auto pItem = items.at(0);
                        if (pItem->getDrawType() == DRAWTYPE_CURVE)
                        {
                            pCurve = dynamic_cast<Curve*>(pItem);
                        }
                    }
                }
            }

            if (pCurve)
            {
                int nEle = pCurve->GetEleListCount();
                std::optional<MxArcPtr> maybeArc = BusinessUtility::calcTangentArc(pCurve, elementIndex, nodeIndex, ptCatch, m_source->m_dRectArcRadius);
                if (maybeArc.has_value())
                {
                    MxArcPtr pArc = maybeArc.value();
                    pCurve->clear_temporary_list();
                    pCurve->PushBackTmpListNode(pArc);

                    CatchInfoWithEle catchInfo;
                    catchInfo.pCurve = pCurve;
                    catchInfo.pNewEle = pArc;
                    catchInfo.eleId = elementIndex;
                    catchInfo.ptId = nodeIndex;
                    catchInfo.ptCatch = ptCatch;
                    m_maybeCatchInfoWithEle = catchInfo;
                }
                else
                {
                    m_maybeCatchInfoWithEle.reset();

                    pDraw->HighLightElement(-1, -1, QPoint(0, 0));//重置绘制状态
                }
            }
            else
            {
                m_maybeCatchInfoWithEle.reset();
            }
        }
        else
        {
            m_maybeCatchInfoWithEle.reset();
        }
    }
    else if (m_ViewSubType == OP_MANUAL_COOL_PT) {
        QMutexLocker locker(&m_source->_sourct_mutex);
        //m_source->source_lock("OnHoverMoveDraw");//lxz
        CatchElement(event->pos());
        //m_source->source_unlock("OnHoverMoveDraw");//lxz
    }

    if (m_ViewSubType == OP_POLYLINE || m_ViewSubType == OP_LINE) {
        QPoint dev_point = event->pos();
        QPoint ptLeftTop(dev_point.x() - 2, dev_point.y() - 2);
        QPoint ptRightBottom(dev_point.x() + 2, dev_point.y() + 2);
        QPoint ptLogicLeftTop = paint_para->m_transform.inverted().map(ptLeftTop);
        QPoint ptLogicRightBottom = paint_para->m_transform.inverted().map(ptRightBottom);
        CRectEx rcSel(ptLogicLeftTop, ptLogicRightBottom);
        bool blocksel = false;//此变量用于设置锁定只选中一个图形，当一个图形被设置为选中时，后面图形不管是被点中也不会变为选中状态

        int nLen = m_source->m_DrawList.size();
        m_nCurHoverIndex = -1;
        m_source->m_bIsCurveNode = false;
        m_source->m_nPtIndex = 0;
        m_source->m_ptMouseCurveNode.clear();
        for (int i = 0; i < nLen; i++) {
            CDraw* pDraw = m_source->m_DrawList[i];
            pDraw->m_listEleIndex.clear();
            if ((m_source->IsRectSelDrawNode(rcSel, pDraw, pDraw->m_listEleIndex)) == true) {//点击有落在曲线上
                if (pDraw->getDrawType() == DRAWTYPE_CURVE) {
                    Curve* pCurve = (Curve*)pDraw;
                    m_source->m_pDrawCatch = pDraw;//因为有可能是从群组里获取出来的图元，所以图元索引不一定能获取到正确的图元
                    //因此用此变量来记录捕捉点对应的图元
                    m_source->m_bIsCurveNode = true;
                    int nLen = pCurve->GetEleListCount();
                    for (int i = 0; i < nLen; i++)
                    {
                        auto pBase = pCurve->GetEleListNode(i);
                        pBase->GetEditPoint(m_source->m_ptMouseCurveNode);
                    }
                }
                else if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
                    CGroup* pGroup = (CGroup*)pDraw;
                    int nCount = pGroup->m_GroupList.count();
                    if (nCount != 0) {
                        Curve* pCurve = (Curve*)pGroup->m_GroupList[0];
                        if (pCurve->getDrawType() == DRAWTYPE_CURVE) {
                            m_source->m_pDrawCatch = pDraw;//因为有可能是从群组里获取出来的图元，所以图元索引不一定能获取到正确的图元
                            //因此用此变量来记录捕捉点对应的图元
                            m_source->m_bIsCurveNode = true;
                            //                            ElementBase* pBase = pCurve->m_ElementList[m_source->m_nEleIndex];
                            //                            m_source->m_ptMouseCurveNode = pBase->GetPoint(m_source->m_nPtIndex);
                            for (int i = 0; i < nLen; i++)
                                //                    foreach(auto pBase, pCurve->m_ElementList)
                            {
                                auto pBase = pCurve->GetEleListNode(i);
                                pBase->GetEditPoint(m_source->m_ptMouseCurveNode);
                            }
                        }
                    }
                }
                break;
            }
        }
    }

    update();

    //    m_tCurve->m_drawtype = m_ViewSubType;//把绘制的曲线单元类型传入到对应的类
    //    m_tCurve->mouseMoveEvent(event);
    return;
}

void DataOperate::OnLButtonUpDraw(QMouseEvent* event)
{
    if (!m_source) {
        LOG_ERROR("m_source is null in OnLButtonUpDraw");
        return;
    }

    // 如果没有图元或者临时变量为空则直接退出
    if (m_source->m_DrawList.isEmpty() || m_source->m_tCurve == nullptr)
        return;

    CadPaintPara* paint_para = m_source->paint_para;
    if (!paint_para) {
        LOG_ERROR("paint_para is null");
        return;
    }
    QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());//设备单位转逻辑单位
    int nCatch = OnCheckCatch(logic_point, event->pos());
    m_source->m_tCurve->m_drawtype = m_ViewSubType;//把绘制的曲线单元类型传入到对应的类
    QList<MPoint> ptList;
    m_source->m_tCurve->mouseReleaseEvent(event, GeoUtility::toMPoint(logic_point), ptList);
    if (m_ViewSubType == OP_RECTANGLE) {
        if (m_iDrawStep == 1) {
            CurrentDrawEnd();
        }
    }
    else if (m_ViewSubType == OP_ARC_RECTANGLE) {
        if (m_iDrawStep == 2) {
            CurrentDrawEnd();
        }
    }
    else if (m_ViewSubType == OP_RUNWAY_RECTANGLE) {
        if (m_iDrawStep == 1) {
            CurrentDrawEnd();
        }
    }
    else if (m_ViewSubType == OP_SQUARE) {
        if (m_iDrawStep == 1) {
            CurrentDrawEnd();
        }
    }
    else if (m_ViewSubType == OP_POLYGON) {
        if (m_iDrawStep == 1) {
            CurrentDrawEnd();
        }
    }
    else if (m_ViewSubType == OP_ELLIPSE) {
        if (m_iDrawStep == 1) {
            CurrentDrawEnd();
        }
    }
    else if (m_ViewSubType == OP_CIRCLE) {
        if (m_iDrawStep == 1) {
            CurrentDrawEnd();
        }
    }
    else if (m_ViewSubType == OP_3PT_ARC)
    {
        if (m_iDrawStep == 2)
        {
            CurrentDrawEnd();
        }
    }
    else if (m_ViewSubType == OP_SCAN_ARC)
    {
        //        if (m_iDrawStep == 2)
        //        {
        //            CurrentDrawEnd();
        //        }
    }
    else if (m_ViewSubType == OP_POINT) {
        CurrentDrawEnd();
    }
    else if (m_ViewSubType == OP_TEXT) {
        CurrentDrawEnd();
    }
    else if (m_ViewSubType == OP_POLYLINE || m_ViewSubType == OP_LINE) {
    }
    update();

    return;
}

void DataOperate::OnRButtonDownDraw(QMouseEvent* event) {
    CurrentDrawRightBtEnd();
    return;
}

void DataOperate::OnDbLButtonDownDraw(QMouseEvent* event)
{
    return;
}

/**
 * @brief DataOperate::OnCheckCatch
 * @param ptLogic
 * @param ptDev
 * @param nCheckType 0. 端点和网格都检测  1.只检测端点 2.只检测网格点
 * @return
 */
int DataOperate::OnCheckCatch(QPoint& ptLogic, QPoint ptDev, int nCheckType)
{
    if (true == ElementBase::GetAlgorithmRunStd()) return 0;

    //使能检查网格节点
    CadPaintPara* paint_para = m_source->paint_para;

    m_source->m_bIsDrawNode = false;
    m_source->m_bIsGridNode = false;
    //m_source->source_lock("OnCheckCatch");//lxz
    QMutexLocker locker(&m_source->_sourct_mutex);
    if (m_source->m_nEnableCatchDrawPt == 1 && (nCheckType == 0 || nCheckType == 1)) {
        QPoint ptLeftTop(ptDev.x() - m_source->m_nDrawCatchWidth, ptDev.y() - m_source->m_nDrawCatchWidth);
        QPoint ptRightBottom(ptDev.x() + m_source->m_nDrawCatchWidth, ptDev.y() + m_source->m_nDrawCatchWidth);
        QPoint ptLogicLeftTop = paint_para->m_transform.inverted().map(ptLeftTop);
        QPoint ptLogicRightBottom = paint_para->m_transform.inverted().map(ptRightBottom);
        CRectEx rcSel(ptLogicLeftTop, ptLogicRightBottom);

        // 防御性编程：避免在容器被修改时访问
        if (!m_source || m_source->m_nPtDrawLock == 1) {
            //m_source->source_unlock("OnCheckCatch");//lxz
            return 0;
        }

        // 使用局部变量缓存 count，避免重复调用
        int nLen = 0;
        try {
            nLen = m_source->m_ptDrawList.count();
            // 合理性检查：如果数量异常大，可能是内存损坏
            if (nLen < 0 || nLen > 100000) {
                //m_source->source_unlock("OnCheckCatch");//lxz
                return 0;
            }
        }
        catch (...) {
            // count() 崩溃时直接返回
            //m_source->source_unlock("OnCheckCatch");//lxz
            return 0;
        }

        // 遍历时每次都检查边界和锁状态
        for (int i = 0; i < nLen; i++) {
            // 每次循环都检查锁状态
            if (m_source->m_nPtDrawLock == 1) {
                break;
            }

            try {
                // 再次检查边界，防止在循环过程中列表被修改
                if (i >= m_source->m_ptDrawList.count()) {
                    break;
                }

                bool bCatch = rcSel.PtInRect(m_source->m_ptDrawList[i].toPoint());
                if (bCatch) {
                    ptLogic = m_source->m_ptDrawList[i].toPoint();
                    m_source->m_bIsDrawNode = true;
                    m_source->m_ptCatchDrawNode = (ptLogic);
                    m_source->update();
                    //m_source->source_unlock("OnCheckCatch");//lxz
                    return 1;

                    break;
                }
            }
            catch (...) {
                // 如果访问元素时出错，跳过这个元素继续
                continue;
            }
        }
    }

    if (m_source->m_nEnableCatchGridPt == 1 && (nCheckType == 0 || nCheckType == 2)) {
        if (m_ViewSubType == OP_MEASURE_CURVE) {
            //m_source->source_unlock("OnCheckCatch");//lxz
            return 0;
        }
        else if (m_ViewSubType == OP_MODIFY_START) {
            //m_source->source_unlock("OnCheckCatch");//lxz
            return 0;
        }
        else if (m_ViewSubType == OP_SET_BREAK_POINT) {
            //m_source->source_unlock("OnCheckCatch");//lxz
            return 0;
        }
        else if (m_ViewSubType == OP_CUT_SURPLUS) {
            //m_source->source_unlock("OnCheckCatch");//lxz
            return 0;
        }
        else if (m_ViewSubType == OP_EXTEND_CURVE) {
            //m_source->source_unlock("OnCheckCatch");//lxz
            return 0;
        }
        else if (m_ViewSubType == OP_CHAMFER) {
            //m_source->source_unlock("OnCheckCatch");//lxz
            return 0;
        }

        QPoint ptLeftTop(ptDev.x() - m_source->m_nGridCatchWidth, ptDev.y() - m_source->m_nGridCatchWidth);
        QPoint ptRightBottom(ptDev.x() + m_source->m_nGridCatchWidth, ptDev.y() + m_source->m_nGridCatchWidth);
        QPoint ptLogicLeftTop = paint_para->m_transform.inverted().map(ptLeftTop);
        QPoint ptLogicRightBottom = paint_para->m_transform.inverted().map(ptRightBottom);
        CRectEx rcSel(ptLogicLeftTop, ptLogicRightBottom);

        for (auto& ptGrid : m_source->m_ptGrid) {
            bool bCatch = rcSel.PtInRect(ptGrid.toPoint());
            if (bCatch) {
                ptLogic = ptGrid.toPoint();
                m_source->m_bIsGridNode = true;
                m_source->m_ptCatchGridNode = (ptLogic);
                m_source->update();
                //m_source->source_unlock("OnCheckCatch");//lxz
                return 2;
            }
        }
    }

    m_source->m_bIsGridNode = false;
    m_source->m_bIsDrawNode = false;
    //m_source->source_unlock("OnCheckCatch");//lxz
}

int DataOperate::OnCheckPageAxis(QPoint& ptLogic, QPoint ptLastLogic, QPoint ptDev, int nCheckType)
{
    CadPaintPara* paint_para = m_source->paint_para;
    QPoint ptLeftTop(ptDev.x() - m_source->m_nDrawCatchWidth, ptDev.y() - m_source->m_nDrawCatchWidth);
    QPoint ptRightBottom(ptDev.x() + m_source->m_nDrawCatchWidth, ptDev.y() + m_source->m_nDrawCatchWidth);
    QPoint ptLogicLeftTop = paint_para->m_transform.inverted().map(ptLeftTop);
    QPoint ptLogicRightBottom = paint_para->m_transform.inverted().map(ptRightBottom);
    CRectEx rcSel(ptLogicLeftTop, ptLogicRightBottom);
    m_source->m_bIsDrawAxisX = false;
    m_source->m_bIsDrawAxisY = false;

    if (ptLastLogic.x() >= rcSel.Xmin && ptLastLogic.x() <= rcSel.Xmax) {
        //Y轴产生极轴线
        ptLogic.setX(ptLastLogic.x());
        m_source->m_bIsDrawAxisY = true;
        m_source->update();
        return 1;
    }
    else if (ptLastLogic.y() >= rcSel.Ymin && ptLastLogic.y() <= rcSel.Ymax) {
        //X轴产生极轴线
        ptLogic.setY(ptLastLogic.y());
        m_source->m_bIsDrawAxisX = true;
        m_source->update();
        return 1;
    }
    return 0;
}

//鼠标画布模式操作
void DataOperate::OnLButtonDownView(QMouseEvent* event)
{
    CadPaintPara* paint_para = m_source->paint_para;
    paint_para->m_prevPoint = event->pos();
    return;
}

void DataOperate::OnMouseMoveView(QMouseEvent* event)
{
    CadPaintPara* paint_para = m_source->paint_para;
    QPoint curPos = event->pos();
    QPoint offsetPos = curPos - paint_para->m_prevPoint;
    QTransform tm = QTransform().translate(offsetPos.x(), offsetPos.y());
    paint_para->m_prevPoint = curPos;
    paint_para->m_transform *= tm;
    return;
}

void DataOperate::OnLButtonUpView(QMouseEvent* event)
{
    return;
}

void DataOperate::OnRButtonDownView(QMouseEvent* event) {
    m_source->SetViewType(VIEWTYPE_SEL);
    return;
}

void DataOperate::OnDbLButtonDownView(QMouseEvent* event) {
    return;
}

//鼠标视觉模式操作
void DataOperate::OnLButtonDownVision(QMouseEvent* event) {
    CadPaintPara* paint_para = m_source->paint_para;
    QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());
    //send_cmd("VisionFunc", "CadMgr2D#OnLButtonDownVision" + QString("#%1").arg(logic_point.x()) + QString("#%1").arg(logic_point.y()));
    //记录鼠标点击次数，对于绘制图形，不同的点击次数下的绘制动作不同
    m_source->m_KeySts.InitSetMousePoint(logic_point);

    if (true)
    {
        bool bNeedUpdate = false;
        //如果点在空白处则设置选中模式子模式为框选状态
        m_source->SetViewType(VIEWTYPE_VISION, OP_SEL_NULL);
        //如果点击位置是某个图标，则切换子模式状态

        //记录鼠标点击次数，对于绘制图形，不同的点击次数下的绘制动作不同
        m_source->m_KeySts.InitSetMousePoint(logic_point);

        QPoint dev_point = event->pos();
        m_source->m_rect_x = logic_point.x();
        m_source->m_rect_y = logic_point.y();
        m_source->m_rect_w = 1;
        m_source->m_rect_h = 1;

        m_source->m_move_x = 0;
        m_source->m_move_y = 0;

        QPoint ptLeftTop(dev_point.x() - 4, dev_point.y() - 4);
        QPoint ptRightBottom(dev_point.x() + 4, dev_point.y() + 4);
        QPoint ptLogicLeftTop = paint_para->m_transform.inverted().map(ptLeftTop);
        QPoint ptLogicRightBottom = paint_para->m_transform.inverted().map(ptRightBottom);
        CRectEx rcSel(ptLogicLeftTop, ptLogicRightBottom);

        m_source->m_ViewSelPoint = 0;
        //若图形已处于选中状态，先判断是否落在拖动点上
        int nSelPt = -1;
        if (m_source->m_SelList.isEmpty()) {
            m_source->m_ViewSelPoint = m_source->IsPtInDragRect(dev_point);
        }
        else
        {
            //判断是否有落在特殊点上
            nSelPt = m_source->HandleSelptPic(rcSel);
            if (nSelPt != -1)
                return;
            //        if(nSelPt ==-1)
            //            ClearAllSelect();
        }

        bool bselNull = true;//如果点击或框选到空白处则清除选中
        foreach(auto pDraw, m_source->m_DrawList) {
            if (pDraw == nullptr) {
                continue;
            }

            if ((m_source->IsRectSelDraw(rcSel, pDraw, m_source->m_nCalcRectWithoutTech)) != -1) {//点击有落在曲线上
                if (pDraw->isSelected())
                {
                    //判断是否落在选中曲线上，用于对图形的移动操作
                    if (false)
                    {
                        //                    ClearSelectDraw(pDraw);
                        bselNull = true;//有落在选中曲线上
                    }
                    else
                    {
                        //点中选中图形
                        m_source->SetViewType(VIEWTYPE_VISION, OP_SEL_MOVE);
                        m_source->m_ViewSelPoint = 5;
                    }
                    update();
                    return;
                }
                else
                {   //点中未选中的图形
                    if (true)
                    {
                        m_source->AddSelectDraw(pDraw);
                        m_source->SetViewType(VIEWTYPE_VISION, OP_SEL_MOVE);

                        bselNull = false;
                        update();
                        break;
                    }
                    else
                    {
                        //ClearAllSelect();
                    }

                    //
                }
            }
            else {//点击未落在图形上
                if (pDraw->isSelected()) {
                    //判断当前图形是否是字体
                    if (pDraw->getDrawType() == DRAWTYPE_TEXT) {
                        if (pDraw->IsCurveEmpty()) {
                            //检查发现字体文本为空，则删除该图形
                            delete pDraw;
                            m_source->m_DrawList.removeOne(pDraw);
                            m_source->m_SelList.removeOne(pDraw);
                        }
                    }
                }
                m_source->TellQmlStateChange();
            }
            //裁片模式
            bool bRes = false;
            if ((pDraw->getDrawType() == DRAWTYPE_GROUP && ElementBase::GetShowPiece()) || pDraw->getDrawType() == DRAWTYPE_DIB) {
                if (pDraw->m_DrawRect.PtInRect(logic_point)) {//鼠标点在图形外框内才再去判断是否再图形内
                    bRes = pDraw->IsPtInCurve(logic_point);
                    if (bRes) {
                        m_source->SetViewType(VIEWTYPE_VISION, OP_SEL_MOVE);
                        if (pDraw->isSelected() == false)
                            m_source->AddSelectDraw(pDraw);
                        bselNull = false;
                    }
                }
            }
        }

        if (bselNull == true && nSelPt == -1) {
            bool bUpdate = false;
            if (m_source->m_SelList.size() > 0)
                bUpdate = true;
            m_source->ClearAllSelect();
            m_source->CalSelectRect();

            if (bUpdate)
                update();
        }
    }
    return;
}

void DataOperate::OnMouseMoveVision(QMouseEvent* event) {
    CadPaintPara* paint_para = m_source->paint_para;
    QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());//设备单位转逻辑单位
    //send_cmd("VisionFunc", "CadMgr2D#OnMouseMoveVision" + QString("#%1").arg(logic_point.x()) + QString("#%1").arg(logic_point.y()));
    m_source->m_KeySts.m_mouseMovePt = logic_point;
    m_source->m_rect_w = logic_point.x() - m_source->m_rect_x;
    m_source->m_rect_h = logic_point.y() - m_source->m_rect_y;

    return;
}

void DataOperate::OnHoverMoveVision(QHoverEvent* event) {
    CadPaintPara* paint_para = m_source->paint_para;
    QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());//设备单位转逻辑单位
    //send_cmd("VisionFunc", "CadMgr2D#OnHoverMoveVision" + QString("#%1").arg(logic_point.x()) + QString("#%1").arg(logic_point.y()));
    m_source->m_KeySts.m_mouseMovePt = logic_point;
    m_source->m_rect_w = logic_point.x() - m_source->m_rect_x;
    m_source->m_rect_h = logic_point.y() - m_source->m_rect_y;
}

void DataOperate::OnLButtonUpVision(QMouseEvent* event)
{
    CadPaintPara* paint_para = m_source->paint_para;
    bool bNeedUpdate = false;
    if (true) {
        if (m_ViewSubType == OP_SEL_NULL)/////框选
        {
            QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());
            //send_cmd("VisionFunc", "CadMgr2D#OnLButtonUpVision" + QString("#%1").arg(logic_point.x()) + QString("#%1").arg(logic_point.y()));
            QPoint point = event->pos();
            QPoint firstdev_point = paint_para->m_transform.map(m_source->m_KeySts.m_FirstPoint);

            //////光标移动值在拾取精度范围内不算框选
            QRect rect = QRect(firstdev_point, point);
            int rectsize = qMax(qAbs(rect.width()), qAbs(rect.height()));

            if (rectsize < 5)
            {
                //选中列表不为空则检查选中的图形类别
                SetCheckDrawType();
                //                updateObjList();
                                //            if(bNeedUpdate)
                                //                update();

                return;
            }

            rect = QRect(m_source->m_KeySts.m_FirstPoint, logic_point);
            bool bRtoL = false;
            if (m_source->m_KeySts.m_FirstPoint.x() > logic_point.x()) {
                rect.setX(logic_point.x());
                rect.setWidth(m_source->m_KeySts.m_FirstPoint.x() - logic_point.x());
            }
            if (m_source->m_KeySts.m_FirstPoint.y() > logic_point.y()) {
                rect.setY(logic_point.y());
                rect.setHeight(m_source->m_KeySts.m_FirstPoint.y() - logic_point.y());
            }
            if (m_source->m_nOrigin == 0) {
                if (m_source->m_KeySts.m_FirstPoint.x() > logic_point.x()) {
                    bRtoL = true;
                }
                if (m_source->m_KeySts.m_FirstPoint.y() > logic_point.y()) {
                    bRtoL = true;
                }
            }
            else if (m_source->m_nOrigin == 1) {
                if (m_source->m_KeySts.m_FirstPoint.x() < logic_point.x()) {
                    bRtoL = true;
                }
                if (m_source->m_KeySts.m_FirstPoint.y() > logic_point.y()) {
                    bRtoL = true;
                }
            }
            else if (m_source->m_nOrigin == 2) {
                if (m_source->m_KeySts.m_FirstPoint.x() < logic_point.x()) {
                    bRtoL = true;
                }
                if (m_source->m_KeySts.m_FirstPoint.y() < logic_point.y()) {
                    bRtoL = true;
                }
            }
            else if (m_source->m_nOrigin == 3) {
                if (m_source->m_KeySts.m_FirstPoint.x() > logic_point.x()) {
                    bRtoL = true;
                }
                if (m_source->m_KeySts.m_FirstPoint.y() < logic_point.y()) {
                    bRtoL = true;
                }
            }
            CRectEx rt = CRectEx(rect.x(), rect.y(),
                rect.right(), rect.bottom());
            rt.NormalizeRect();

            bool bselNull = true;

            m_source->CalSelectRect();
        }

        if (m_source->m_rect_w != 0) {
            bNeedUpdate = true;
            m_source->m_rect_w = 0;
            m_source->m_rect_h = 0;
        }

        //选中列表不为空则检查选中的图形类别
        if (bNeedUpdate)
            update();

        //告诉QML状态发生变化
        m_source->TellQmlStateChange();
        m_source->SetViewType(VIEWTYPE_VISION, OP_SEL_NULL);
    }
    return;
}

void DataOperate::OnRButtonDownVision(QMouseEvent* event)
{
    CadPaintPara* paint_para = m_source->paint_para;
    QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());
    //send_cmd("VisionFunc", "CadMgr2D#OnRButtonDownVision" + QString("#%1").arg(logic_point.x()) + QString("#%1").arg(logic_point.y()));
    //记录鼠标点击次数，对于绘制图形，不同的点击次数下的绘制动作不同
    m_source->m_KeySts.InitSetMousePoint(logic_point);
    QPoint dev_point = event->pos();
    m_source->m_rect_x = logic_point.x();
    m_source->m_rect_y = logic_point.y();
    m_source->m_rect_w = 1;
    m_source->m_rect_h = 1;

    m_source->m_move_x = 0;
    m_source->m_move_y = 0;
    //如果点在空白处则设置选中模式子模式为框选状态
    m_source->SetViewType(VIEWTYPE_VISION, OP_SEL_DELETE);

    update();

    return;
}

void DataOperate::OnRButtonUpVision(QMouseEvent* event)
{
    CadPaintPara* paint_para = m_source->paint_para;
    QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());
    //send_cmd("VisionFunc", "CadMgr2D#OnRButtonUpVision" + QString("#%1").arg(logic_point.x()) + QString("#%1").arg(logic_point.y()));
    return;
}

void DataOperate::OnDbLButtonDownVision(QMouseEvent* event) {
    CadPaintPara* paint_para = m_source->paint_para;
    QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());
    //send_cmd("VisionFunc", "CadMgr2D#OnDbLButtonDownVision" + QString("#%1").arg(logic_point.x()) + QString("#%1").arg(logic_point.y()));
    //记录鼠标点击次数，对于绘制图形，不同的点击次数下的绘制动作不同
    m_source->m_KeySts.InitSetMousePoint(logic_point);
    bool bNeedUpdate = false;
    //如果点在空白处则设置选中模式子模式为框选状态
    m_source->SetViewType(VIEWTYPE_VISION, OP_SEL_NULL);
    //如果点击位置是某个图标，则切换子模式状态

    QPoint dev_point = event->pos();
    m_source->m_rect_x = logic_point.x();
    m_source->m_rect_y = logic_point.y();
    m_source->m_rect_w = 1;
    m_source->m_rect_h = 1;

    m_source->m_move_x = 0;
    m_source->m_move_y = 0;

    QPoint ptLeftTop(dev_point.x() - 4, dev_point.y() - 4);
    QPoint ptRightBottom(dev_point.x() + 4, dev_point.y() + 4);
    QPoint ptLogicLeftTop = paint_para->m_transform.inverted().map(ptLeftTop);
    QPoint ptLogicRightBottom = paint_para->m_transform.inverted().map(ptRightBottom);
    CRectEx rcSel(ptLogicLeftTop, ptLogicRightBottom);

    m_source->m_ViewSelPoint = 0;
    //若图形已处于选中状态，先判断是否落在拖动点上
    int nSelPt = -1;
    if (m_source->m_SelList.isEmpty()) {
        m_source->m_ViewSelPoint = m_source->IsPtInDragRect(dev_point);
    }
    else
    {
        //判断是否有落在特殊点上
        nSelPt = m_source->HandleSelptPic(rcSel);
        //        if(nSelPt ==-1)
        //            ClearAllSelect();
    }

    bool bselNull = true;//如果点击或框选到空白处则清除选中
    foreach(auto pDraw, m_source->m_DrawList) {
        if (pDraw == nullptr) {
            continue;
        }
        if ((m_source->IsRectSelDraw(rcSel, pDraw, m_source->m_nCalcRectWithoutTech)) != -1) {//点击有落在曲线上
            if (pDraw->isSelected())
            {
                //判断是否落在选中曲线上，用于对图形的移动操作
                if (true)
                {
                    m_source->ClearSelectDraw(pDraw);
                    bselNull = false;//有落在选中曲线上
                }

                update();
                return;
            }
            else
            {   //点中未选中的图形
                if (true)
                {
                    m_source->AddSelectDraw(pDraw);
                    m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_MOVE);

                    bselNull = false;
                    update();
                    break;
                }
                else
                {
                    //ClearAllSelect();
                }

                //
            }
        }

        //裁片模式
        bool bRes = false;
        if (pDraw->getDrawType() == DRAWTYPE_GROUP && ElementBase::GetShowPiece()) {
            if (pDraw->m_DrawRect.PtInRect(logic_point)) {//鼠标点在图形外框内才再去判断是否再图形内
                bRes = pDraw->IsPtInCurve(logic_point);
                if (bRes) {
                    m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_MOVE);
                    if (pDraw->isSelected() == false)
                        m_source->AddSelectDraw(pDraw);
                    bselNull = false;
                }
            }
        }
    }

    if (bselNull == true && nSelPt == -1) {
        bool bUpdate = false;
        if (m_source->m_SelList.size() > 0)
            bUpdate = true;
        m_source->ClearAllSelect();
        m_source->CalSelectRect();

        if (bUpdate)
            update();
    }

    return;
}

//鼠标节点编辑模式操作
void DataOperate::OnLButtonDownEdit(QMouseEvent* event) {
    // 如果没有图元或者临时变量为空则直接退出
    if (m_source->m_DrawList.isEmpty())
        return;
    CadPaintPara* paint_para = m_source->paint_para;
    QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());
    //通过捕捉功能过滤，强制修改鼠标逻辑坐标
    int nCatch = OnCheckCatch(logic_point, event->pos(), 2);
    m_source->m_KeySts.m_mouseMovePt = logic_point;

    QPoint dev_point = event->pos();
    QPoint ptLeftTop(dev_point.x() - 6, dev_point.y() - 6);
    QPoint ptRightBottom(dev_point.x() + 6, dev_point.y() + 6);
    QPoint ptLogicLeftTop = paint_para->m_transform.inverted().map(ptLeftTop);
    QPoint ptLogicRightBottom = paint_para->m_transform.inverted().map(ptRightBottom);
    CRectEx rcSel(ptLogicLeftTop, ptLogicRightBottom);
    bool blocksel = false;//此变量用于设置锁定只选中一个图形，当一个图形被设置为选中时，后面图形不管是被点中也不会变为选中状态

    int nLen = m_source->m_DrawList.size();
    m_nCurHoverIndex = -1;
    m_source->m_bIsCurveNode = false;
    m_source->m_nPtIndex = 0;
    m_source->m_ptMouseCurveNode.clear();
    m_source->ClearAllSelect();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_source->m_DrawList[i];
        if ((m_source->IsRectSelDraw(rcSel, pDraw, m_source->m_nCalcRectWithoutTech)) != -1) {//点击有落在曲线上
            m_source->AddSelectDraw(pDraw);
            update();

            //判断点是否落在节点上
            if ((m_source->IsRectSelDrawNode(rcSel, pDraw, pDraw->m_listEleIndex)) == true) {//点击有落在曲线上
                if (pDraw->getDrawType() == DRAWTYPE_CURVE || pDraw->getDrawType() == DRAWTYPE_CIRCLE || pDraw->getDrawType() == DRAWTYPE_ELLIPSE) {
                    Curve* pCurve = (Curve*)pDraw;
                    m_source->m_pDrawCatch = pDraw;//因为有可能是从群组里获取出来的图元，所以图元索引不一定能获取到正确的图元
                    //因此用此变量来记录捕捉点对应的图元
                    m_source->m_bIsCurveNode = true;
                    int nLen = pCurve->GetEleListCount();
                    for (int i = 0; i < nLen; i++) {
                        auto pBase = pCurve->GetEleListNode(i);
                        pBase->GetEditPoint(m_source->m_ptMouseCurveNode);
                        pBase->SelEditPoint();
                    }
                }
                else if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
                    CGroup* pGroup = (CGroup*)pDraw;
                    int nCount = pGroup->m_GroupList.count();
                    for (int k = 0; k < nCount; k++) {
                        CDraw* tDraw = pGroup->m_GroupList[k];
                        if ((m_source->IsRectSelDrawNode(rcSel, tDraw, tDraw->m_listEleIndex)) == true) {//点击有落在曲线上
                            if (tDraw->getDrawType() == DRAWTYPE_CURVE) {
                                Curve* tCurve = (Curve*)tDraw;
                                m_source->m_pDrawCatch = pDraw;//因为有可能是从群组里获取出来的图元，所以图元索引不一定能获取到正确的图元
                                //因此用此变量来记录捕捉点对应的图元
                                m_source->m_bIsCurveNode = true;
                                int nLen = tCurve->GetEleListCount();
                                for (int i = 0; i < nLen; i++) {
                                    auto pBase = tCurve->GetEleListNode(i);
                                    pBase->GetEditPoint(m_source->m_ptMouseCurveNode);
                                    pBase->SelEditPoint();
                                }
                            }
                        }
                    }
                }
                else if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
                    CPiece* pPiece = (CPiece*)pDraw;
                    int nCount = pPiece->m_CurveList.count();
                    for (int k = 0; k < nCount; k++) {
                        CDraw* tDraw = pPiece->m_CurveList[k];
                        if ((m_source->IsRectSelDrawNode(rcSel, tDraw, tDraw->m_listEleIndex)) == true) {//点击有落在曲线上
                            if (tDraw->getDrawType() == DRAWTYPE_CURVE) {
                                Curve* tCurve = (Curve*)tDraw;
                                m_source->m_pDrawCatch = pDraw;//因为有可能是从群组里获取出来的图元，所以图元索引不一定能获取到正确的图元
                                //因此用此变量来记录捕捉点对应的图元
                                m_source->m_bIsCurveNode = true;
                                int nLen = tCurve->GetEleListCount();
                                for (int i = 0; i < nLen; i++) {
                                    auto pBase = tCurve->GetEleListNode(i);
                                    pBase->GetEditPoint(m_source->m_ptMouseCurveNode);
                                    pBase->SelEditPoint();
                                }
                            }
                        }
                    }
                }
                break;
            }
        }
    }
    update();

    return;
}

void DataOperate::OnMouseMoveEdit(QMouseEvent* event) {
    CadPaintPara* paint_para = m_source->paint_para;
    QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());//设备单位转逻辑单位
    //通过捕捉功能过滤，强制修改鼠标逻辑坐标
    int nCatch = OnCheckCatch(logic_point, event->pos(), 0);
    QPoint dev_point = event->pos();
    m_source->m_KeySts.m_mouseMovePt = logic_point;
    m_source->m_rect_w = logic_point.x() - m_source->m_rect_x;
    m_source->m_rect_h = logic_point.y() - m_source->m_rect_y;

    QPoint ptLeftTop(dev_point.x() - 6, dev_point.y() - 6);
    QPoint ptRightBottom(dev_point.x() + 6, dev_point.y() + 6);
    QPoint ptLogicLeftTop = paint_para->m_transform.inverted().map(ptLeftTop);
    QPoint ptLogicRightBottom = paint_para->m_transform.inverted().map(ptRightBottom);
    CRectEx rcSel(ptLogicLeftTop, ptLogicRightBottom);

    int nRes = 0;
    CDraw* curDraw = nullptr;
    QList<MPoint> ptList;
    foreach(auto pDraw, m_source->m_DrawList) {
        if (pDraw == nullptr) {
            continue;
        }
        nRes = pDraw->mouseMoveEvent(event, GeoUtility::toMPoint(logic_point), ptList);
        if (nRes == 1) {
            //移动的节点是线条的端点
            curDraw = pDraw;
        }
    }

    int nSelCount = 0;
    int nLen = m_source->m_DrawList.size();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_source->m_DrawList[i];
        if ((m_source->IsRectSelDrawNode(rcSel, pDraw, pDraw->m_listEleIndex)) == true) {//点击有落在曲线上
            if (pDraw->getDrawType() == DRAWTYPE_CURVE || pDraw->getDrawType() == DRAWTYPE_CIRCLE || pDraw->getDrawType() == DRAWTYPE_ELLIPSE) {
                Curve* pCurve = (Curve*)pDraw;
                int nLen = pCurve->GetEleListCount();
                for (int i = 0; i < nLen; i++) {
                    auto pBase = pCurve->GetEleListNode(i);
                    pBase->GetEditPoint(m_source->m_ptMouseCurveNode);
                    pBase->ShowEditPoint(nSelCount * 7);
                    pBase->m_elementRect.reset();
                }
                nSelCount++;
            }
            else if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
                CGroup* pGroup = (CGroup*)pDraw;
                int nCount = pGroup->m_GroupList.count();
                for (int k = 0; k < nCount; k++) {
                    CDraw* tDraw = pGroup->m_GroupList[k];
                    if ((m_source->IsRectSelDrawNode(rcSel, tDraw, tDraw->m_listEleIndex)) == true) {//点击有落在曲线上
                        if (tDraw->getDrawType() == DRAWTYPE_CURVE) {
                            Curve* tCurve = (Curve*)tDraw;
                            int nLen = tCurve->GetEleListCount();
                            for (int i = 0; i < nLen; i++) {
                                auto pBase = tCurve->GetEleListNode(i);
                                pBase->GetEditPoint(m_source->m_ptMouseCurveNode);
                                pBase->ShowEditPoint(nSelCount * 7);
                            }
                            nSelCount++;
                        }
                    }
                }
            }
            else if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
                CPiece* pPiece = (CPiece*)pDraw;
                int nCount = pPiece->m_CurveList.count();
                for (int k = 0; k < nCount; k++) {
                    CDraw* tDraw = pPiece->m_CurveList[k];
                    if ((m_source->IsRectSelDrawNode(rcSel, tDraw, tDraw->m_listEleIndex)) == true) {//点击有落在曲线上
                        if (tDraw->getDrawType() == DRAWTYPE_CURVE) {
                            Curve* tCurve = (Curve*)tDraw;
                            int nLen = tCurve->GetEleListCount();
                            for (int i = 0; i < nLen; i++) {
                                auto pBase = tCurve->GetEleListNode(i);
                                pBase->GetEditPoint(m_source->m_ptMouseCurveNode);
                                pBase->ShowEditPoint(nSelCount * 7);
                            }
                            nSelCount++;
                        }
                    }
                }
            }
            //break;
        }
    }

    return;
}

void DataOperate::OnHoverMoveEdit(QHoverEvent* event) {
    CadPaintPara* paint_para = m_source->paint_para;
    // 如果没有图元或者临时变量为空则直接退出
    if (m_source->m_DrawList.isEmpty())
        return;
    QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());//设备单位转逻辑单位
    int nCatch = OnCheckCatch(logic_point, event->pos(), 0);
    m_source->m_KeySts.m_mouseMovePt = logic_point;

    QPoint dev_point = event->pos();
    QPoint ptLeftTop(dev_point.x() - 6, dev_point.y() - 6);
    QPoint ptRightBottom(dev_point.x() + 6, dev_point.y() + 6);
    QPoint ptLogicLeftTop = paint_para->m_transform.inverted().map(ptLeftTop);
    QPoint ptLogicRightBottom = paint_para->m_transform.inverted().map(ptRightBottom);
    CRectEx rcSel(ptLogicLeftTop, ptLogicRightBottom);
    bool blocksel = false;//此变量用于设置锁定只选中一个图形，当一个图形被设置为选中时，后面图形不管是被点中也不会变为选中状态

    int nLen = m_source->m_DrawList.size();
    m_nCurHoverIndex = -1;
    m_source->m_bIsCurveNode = false;
    m_source->m_nPtIndex = 0;
    int nSelCount = 0;

    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_source->m_DrawList[i];
        if ((m_source->IsRectSelDrawNode(rcSel, pDraw, pDraw->m_listEleIndex)) == true) {//点击有落在曲线上
            if (pDraw->getDrawType() == DRAWTYPE_CURVE || pDraw->getDrawType() == DRAWTYPE_CIRCLE || pDraw->getDrawType() == DRAWTYPE_ELLIPSE) {
                Curve* pCurve = (Curve*)pDraw;
                m_source->m_pDrawCatch = pDraw;//因为有可能是从群组里获取出来的图元，所以图元索引不一定能获取到正确的图元
                //因此用此变量来记录捕捉点对应的图元
                m_source->m_bIsCurveNode = true;
                int nLen = pCurve->GetEleListCount();
                for (int i = 0; i < nLen; i++) {
                    auto pBase = pCurve->GetEleListNode(i);
                    pBase->GetEditPoint(m_source->m_ptMouseCurveNode);
                    pBase->ShowEditPoint(nSelCount * 4);
                }
                nSelCount++;
            }
            else if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
                CGroup* pGroup = (CGroup*)pDraw;
                int nCount = pGroup->m_GroupList.count();
                for (int k = 0; k < nCount; k++) {
                    CDraw* tDraw = pGroup->m_GroupList[k];
                    if ((m_source->IsRectSelDrawNode(rcSel, tDraw, tDraw->m_listEleIndex)) == true) {//点击有落在曲线上
                        if (tDraw->getDrawType() == DRAWTYPE_CURVE) {
                            Curve* tCurve = (Curve*)tDraw;
                            m_source->m_pDrawCatch = tDraw;//因为有可能是从群组里获取出来的图元，所以图元索引不一定能获取到正确的图元
                            //因此用此变量来记录捕捉点对应的图元
                            m_source->m_bIsCurveNode = true;
                            int nLen = tCurve->GetEleListCount();
                            for (int i = 0; i < nLen; i++) {
                                auto pBase = tCurve->GetEleListNode(i);
                                pBase->GetEditPoint(m_source->m_ptMouseCurveNode);
                                pBase->ShowEditPoint(nSelCount * 7);
                            }
                            nSelCount++;
                        }
                    }
                }
            }
            else if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
                CPiece* pPiece = (CPiece*)pDraw;
                int nCount = pPiece->m_CurveList.count();
                for (int k = 0; k < nCount; k++) {
                    CDraw* tDraw = pPiece->m_CurveList[k];
                    if ((m_source->IsRectSelDrawNode(rcSel, tDraw, tDraw->m_listEleIndex)) == true) {//点击有落在曲线上
                        if (tDraw->getDrawType() == DRAWTYPE_CURVE) {
                            Curve* tCurve = (Curve*)tDraw;
                            m_source->m_pDrawCatch = tDraw;//因为有可能是从群组里获取出来的图元，所以图元索引不一定能获取到正确的图元
                            //因此用此变量来记录捕捉点对应的图元
                            m_source->m_bIsCurveNode = true;
                            int nLen = tCurve->GetEleListCount();
                            for (int i = 0; i < nLen; i++) {
                                auto pBase = tCurve->GetEleListNode(i);
                                pBase->GetEditPoint(m_source->m_ptMouseCurveNode);
                                pBase->ShowEditPoint(nSelCount * 7);
                            }
                            nSelCount++;
                        }
                    }
                }
            }
            //break;
        }
    }

    foreach(auto tDraw, m_source->m_DrawList) {
        if (tDraw == nullptr) {
            continue;
        }

        tDraw->HighLightElement(-1, -1, QPoint(0, 0));//重置绘制状态
    }

    int elementIndex = -1;
    int nodeIndex = -1;
    MPoint ptCatch{};
    bool catchEleWithTech = false;
    CatchElement(event->pos(), &elementIndex, &nodeIndex, &ptCatch, catchEleWithTech);

    update();

    return;
}

void DataOperate::OnLButtonUpEdit(QMouseEvent* event)
{
    CadPaintPara* paint_para = m_source->paint_para;
    if (m_source->m_DrawList.isEmpty())
        return;

    QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());//设备单位转逻辑单位
    int nCatch = OnCheckCatch(logic_point, event->pos(), 2);
    QPoint dev_point = event->pos();
    m_source->m_KeySts.m_mouseMovePt = logic_point;
    m_source->m_rect_w = logic_point.x() - m_source->m_rect_x;
    m_source->m_rect_h = logic_point.y() - m_source->m_rect_y;
    QPoint ptLeftTop(dev_point.x() - 6, dev_point.y() - 6);
    QPoint ptRightBottom(dev_point.x() + 6, dev_point.y() + 6);
    QPoint ptLogicLeftTop = paint_para->m_transform.inverted().map(ptLeftTop);
    QPoint ptLogicRightBottom = paint_para->m_transform.inverted().map(ptRightBottom);
    CRectEx rcSel(ptLogicLeftTop, ptLogicRightBottom);

    int nRes = 0;
    CDraw* curDraw = nullptr;
    QList<MPoint> ptList;
    foreach(auto pDraw, m_source->m_DrawList) {
        if (pDraw == nullptr) {
            continue;
        }
        nRes = pDraw->mouseReleaseEvent(event, GeoUtility::toMPoint(logic_point), ptList);
        if (nRes == 1 && pDraw->getDrawType() == DRAWTYPE_CURVE) {
            //移动的节点是线条的端点
            curDraw = pDraw;
        }
        if (pDraw->getDrawType() == DRAWTYPE_CURVE) {
            //处理圆弧的终点与起点重合特殊情况
            Curve* pCurve = (Curve*)pDraw;
            int nEleLen = pCurve->GetEleListCount();
            if (nEleLen == 1) {
                ElementBase* pBase = pCurve->GetEleListNode(0);
                if (pBase->getElementType() == ELEMENT_ARC) {
                    ElementArc* pArc = (ElementArc*)pBase;
                    MPoint ptStart = pArc->getStart();
                    MPoint ptEnd = pArc->getEnd();
                    if (ptStart == ptEnd) {
                        //自动转换成整圆
                        ElementCircle* pCircle = new ElementCircle();
                        pCircle->SetDrawPen(pBase->getColor().name(), pBase->getLayer());
                        pCircle->setCCW(pArc->getCCW());
                        pCircle->setStart(ptStart);
                        pCircle->setCenter(pArc->getCenter());
                        pCircle->m_bFinished = true;
                        pCircle->m_cDrawStep = -1;
                        pCurve->RemoveAllEleList();
                        pCurve->append(pCircle);
                        pCurve->setDrawType(DRAWTYPE_CIRCLE);
                    }
                }
            }
        }
        if (nRes > 0) {
            pDraw->CalcRect();
            m_source->AddNewDo(m_source->m_strCurSelCadId);
            break;
        }
    }
    if (curDraw == nullptr) {
        update();
        return;
    }

    update();

    return;

    m_source->m_SelList.clear();
    //判断是否有与其他图形的末尾点相连
    int nLen = m_source->m_DrawList.count();

    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_source->m_DrawList[i];
        if (pDraw == nullptr) {
            continue;
        }

        if (pDraw != curDraw) {
            if ((m_source->IsRectSelDrawNode(rcSel, pDraw, pDraw->m_listEleIndex)) == true) {//点击有落在曲线上
                if (pDraw->getDrawType() == DRAWTYPE_CURVE || pDraw->getDrawType() == DRAWTYPE_CIRCLE || pDraw->getDrawType() == DRAWTYPE_ELLIPSE) {
                    Curve* pCurve = (Curve*)pDraw;
                    if (pCurve->IsClosed() == false) {
                        int nLen = pCurve->GetEleListCount();
                        for (int i = 0; i < nLen; i++) {
                            auto pBase = pCurve->GetEleListNode(i);
                            pBase->ShowEditPoint(m_source->m_nPtIndex);
                            MPoint curPt = pBase->GetPoint(m_source->m_nPtIndex);
                            if (curPt == pBase->GetFirstPoint() || curPt == pBase->GetLastPoint()) {
                                m_source->m_DrawList.removeOne(curDraw);
                                m_source->m_DrawList.removeOne(pDraw);
                                m_source->AddSelectDraw(curDraw);
                                m_source->AddSelectDraw(pDraw);
                                double dDist = rcSel.Width() / DATA_UNIT;
                                m_source->CombineDraw(m_source->m_SelList, dDist);
                                foreach(auto tSelDraw, m_source->m_SelList) {
                                    m_source->m_DrawList.insert(i, tSelDraw);
                                }
                                m_source->m_SelList.clear();
                                m_source->AddNewDo(m_source->m_strCurSelCadId);
                                break;
                            }
                        }
                    }
                }
                else if (pDraw->getDrawType() == DRAWTYPE_GROUP && false) {
                    CGroup* pGroup = (CGroup*)pDraw;
                    int nCount = pGroup->m_GroupList.count();
                    for (int k = 0; k < nCount; k++) {
                        CDraw* tDraw = pGroup->m_GroupList[k];
                        if ((m_source->IsRectSelDrawNode(rcSel, tDraw, tDraw->m_listEleIndex)) == true) {//点击有落在曲线上
                            if (tDraw->getDrawType() == DRAWTYPE_CURVE || pDraw->getDrawType() == DRAWTYPE_CIRCLE || pDraw->getDrawType() == DRAWTYPE_ELLIPSE) {
                                Curve* tCurve = (Curve*)tDraw;
                                if (tCurve->IsClosed() == false) {
                                    int nLen = tCurve->GetEleListCount();
                                    for (int i = 0; i < nLen; i++) {
                                        auto pBase = tCurve->GetEleListNode(i);
                                        pBase->ShowEditPoint(m_source->m_nPtIndex);
                                        MPoint curPt = pBase->GetPoint(m_source->m_nPtIndex);
                                        if (curPt == pBase->GetFirstPoint() || curPt == pBase->GetLastPoint()) {
                                            m_source->AddSelectDraw(curDraw);
                                            m_source->AddSelectDraw(tDraw);
                                            double dDist = rcSel.Width() / DATA_UNIT;
                                            m_source->CombineDraw(m_source->m_SelList, dDist);
                                            m_source->m_SelList.clear();
                                            m_source->AddNewDo(m_source->m_strCurSelCadId);
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                else if (pDraw->getDrawType() == DRAWTYPE_PIECE && false) {
                    CPiece* pPiece = (CPiece*)pDraw;
                    int nCount = pPiece->m_CurveList.count();
                    for (int k = 0; k < nCount; k++) {
                        CDraw* tDraw = pPiece->m_CurveList[k];
                        if ((m_source->IsRectSelDrawNode(rcSel, tDraw, tDraw->m_listEleIndex)) == true) {//点击有落在曲线上
                            if (tDraw->getDrawType() == DRAWTYPE_CURVE || pDraw->getDrawType() == DRAWTYPE_CIRCLE || pDraw->getDrawType() == DRAWTYPE_ELLIPSE) {
                                Curve* tCurve = (Curve*)tDraw;
                                if (tCurve->IsClosed() == false) {
                                    int nLen = tCurve->GetEleListCount();
                                    for (int i = 0; i < nLen; i++) {
                                        auto pBase = tCurve->GetEleListNode(i);
                                        pBase->ShowEditPoint();
                                        MPoint curPt = pBase->GetPoint(m_source->m_nPtIndex);
                                        if (curPt == pBase->GetFirstPoint() || curPt == pBase->GetLastPoint()) {
                                            pPiece->m_CurveList.removeOne(tDraw);
                                            m_source->AddSelectDraw(curDraw);
                                            m_source->AddSelectDraw(tDraw);
                                            double dDist = rcSel.Width() / DATA_UNIT;
                                            m_source->CombineDraw(m_source->m_SelList, dDist);
                                            m_source->m_SelList.clear();
                                            m_source->AddNewDo(m_source->m_strCurSelCadId);
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                break;
            }
        }
        else {
            //判断是否需要把曲线闭合
            if ((m_source->IsRectSelDrawNode(rcSel, pDraw, pDraw->m_listEleIndex)) == true) {//点击有落在曲线上
                if (pDraw->getDrawType() == DRAWTYPE_CURVE) {
                    Curve* pCurve = (Curve*)pDraw;
                    if (pCurve->IsClosed() == false && pDraw != nullptr) {
                        int nLen = pCurve->GetEleListCount();
                        for (int i = 0; i < nLen; i++) {
                            auto pBase = pCurve->GetEleListNode(i);
                            pBase->GetEditPoint(m_source->m_ptMouseCurveNode);
                            pBase->ShowEditPoint();

                            MPoint curPt = pBase->GetPoint(m_source->m_nPtIndex);
                            if (curPt == pBase->GetFirstPoint()) {
                                //AddNewDo();
                                break;
                            }
                            else if (curPt == pBase->GetLastPoint()) {
                                //AddNewDo();
                                break;
                            }
                        }
                    }
                }
            }
        }
    }
}

void DataOperate::OnRButtonDownEdit(QMouseEvent* event)
{
    CadPaintPara* paint_para = m_source->paint_para;
    // 如果没有图元或者临时变量为空则直接退出
    if (m_source->m_DrawList.isEmpty())
        return;
    QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());//设备单位转逻辑单位
    //m_source->m_KeySts.m_mouseMovePt = logic_point;
    m_source->m_KeySts.nLButtonTimes = 0;

    QPoint dev_point = event->pos();
    QPoint ptLeftTop(dev_point.x() - 6, dev_point.y() - 6);
    QPoint ptRightBottom(dev_point.x() + 6, dev_point.y() + 6);
    QPoint ptLogicLeftTop = paint_para->m_transform.inverted().map(ptLeftTop);
    QPoint ptLogicRightBottom = paint_para->m_transform.inverted().map(ptRightBottom);
    CRectEx rcSel(ptLogicLeftTop, ptLogicRightBottom);
    bool blocksel = false;//此变量用于设置锁定只选中一个图形，当一个图形被设置为选中时，后面图形不管是被点中也不会变为选中状态

    int nLen = m_source->m_DrawList.size();
    m_nCurHoverIndex = -1;
    m_source->m_bIsCurveNode = false;
    m_source->m_nPtIndex = 0;
    m_source->m_ptMouseCurveNode.clear();
    m_source->ClearAllSelect();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_source->m_DrawList[i];
        if ((m_source->IsRectSelDraw(rcSel, pDraw, m_source->m_nCalcRectWithoutTech)) != -1) {//点击有落在曲线上
            m_source->AddSelectDraw(pDraw);
            update();

            //判断点是否落在节点上
            if ((m_source->IsRectSelDrawNode(rcSel, pDraw, pDraw->m_listEleIndex)) == true) {//点击有落在曲线上
                if (pDraw->getDrawType() == DRAWTYPE_CURVE || pDraw->getDrawType() == DRAWTYPE_CIRCLE || pDraw->getDrawType() == DRAWTYPE_ELLIPSE) {
                    Curve* pCurve = (Curve*)pDraw;
                    m_source->m_pDrawCatch = pDraw;//因为有可能是从群组里获取出来的图元，所以图元索引不一定能获取到正确的图元
                    //因此用此变量来记录捕捉点对应的图元
                    m_source->m_bIsCurveNode = true;
                    int nLen = pCurve->GetEleListCount();
                    for (int i = 0; i < nLen; i++) {
                        auto pBase = pCurve->GetEleListNode(i);
                        pBase->GetEditPoint(m_source->m_ptMouseCurveNode);
                        pBase->SelEditPoint();
                    }
                }
                else if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
                    CGroup* pGroup = (CGroup*)pDraw;
                    int nCount = pGroup->m_GroupList.count();
                    for (int k = 0; k < nCount; k++) {
                        CDraw* tDraw = pGroup->m_GroupList[k];
                        if ((m_source->IsRectSelDrawNode(rcSel, tDraw, tDraw->m_listEleIndex)) == true) {//点击有落在曲线上
                            if (tDraw->getDrawType() == DRAWTYPE_CURVE) {
                                Curve* tCurve = (Curve*)tDraw;
                                m_source->m_pDrawCatch = pDraw;//因为有可能是从群组里获取出来的图元，所以图元索引不一定能获取到正确的图元
                                //因此用此变量来记录捕捉点对应的图元
                                m_source->m_bIsCurveNode = true;
                                int nLen = tCurve->GetEleListCount();
                                for (int i = 0; i < nLen; i++) {
                                    auto pBase = tCurve->GetEleListNode(i);
                                    pBase->GetEditPoint(m_source->m_ptMouseCurveNode);
                                    pBase->SelEditPoint();
                                }
                            }
                        }
                    }
                }
                else if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
                    CPiece* pPiece = (CPiece*)pDraw;
                    int nCount = pPiece->m_CurveList.count();
                    for (int k = 0; k < nCount; k++) {
                        CDraw* tDraw = pPiece->m_CurveList[k];
                        if ((m_source->IsRectSelDrawNode(rcSel, tDraw, tDraw->m_listEleIndex)) == true) {//点击有落在曲线上
                            if (tDraw->getDrawType() == DRAWTYPE_CURVE) {
                                Curve* tCurve = (Curve*)tDraw;
                                m_source->m_pDrawCatch = pDraw;//因为有可能是从群组里获取出来的图元，所以图元索引不一定能获取到正确的图元
                                //因此用此变量来记录捕捉点对应的图元
                                m_source->m_bIsCurveNode = true;
                                int nLen = tCurve->GetEleListCount();
                                for (int i = 0; i < nLen; i++) {
                                    auto pBase = tCurve->GetEleListNode(i);
                                    pBase->GetEditPoint(m_source->m_ptMouseCurveNode);
                                    pBase->SelEditPoint();
                                }
                            }
                        }
                    }
                }
                break;
            }
        }
    }
    update();

    return;
}

void DataOperate::OnRButtonUpEdit(QMouseEvent* event)
{
    CadPaintPara* paint_para = m_source->paint_para;
    QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());//设备单位转逻辑单位
    QList<MPoint> ptList;
    foreach(auto pDraw, m_source->m_DrawList) {
        if (pDraw == nullptr) {
            continue;
        }
        pDraw->mouseReleaseEvent(event, GeoUtility::toMPoint(logic_point), ptList);
    }
    update();

    return;
}

void DataOperate::OnDbLButtonDownEdit(QMouseEvent* event) {
    CadPaintPara* paint_para = m_source->paint_para;
    // 如果没有图元或者临时变量为空则直接退出
    if (m_source->m_DrawList.isEmpty())
        return;
    QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());//设备单位转逻辑单位
    m_source->m_KeySts.m_mouseMovePt = logic_point;

    QPoint dev_point = event->pos();
    QPoint ptLeftTop(dev_point.x() - 6, dev_point.y() - 6);
    QPoint ptRightBottom(dev_point.x() + 6, dev_point.y() + 6);
    QPoint ptLogicLeftTop = paint_para->m_transform.inverted().map(ptLeftTop);
    QPoint ptLogicRightBottom = paint_para->m_transform.inverted().map(ptRightBottom);
    CRectEx rcSel(ptLogicLeftTop, ptLogicRightBottom);
    int elementIndex = -1;
    int nodeIndex = -1;
    MPoint ptCatch{};
    int idx = CatchElement(event->pos(), &elementIndex, &nodeIndex, &ptCatch);

    if (idx >= 0 && elementIndex >= 0)
    {
        CDraw* pDraw = m_source->m_DrawList[idx];
        Curve* pCurve = dynamic_cast<Curve*>(pDraw);

        if (pCurve)
        {
            //增加添加节点函数
/*
            1.鼠标正好在节点上，双击无效
            2.鼠标在圆弧上双击，新增的节点会把原来的圆弧分成两段ElementArc
            3.鼠标在整圆上双击，新增的节点会把ElementCircle分割成多段ElementArc
            4.鼠标点击在ElementPolyline线段上，直接在ElementPolylie的m_basePointList添加相应的节点
*/
            int count = pCurve->GetEleListCount();

            // case 1
            auto pEle = pCurve->GetEleListNode(elementIndex);
            //auto fp = pEle->GetFirstPoint();

            QList<MPoint> ptList;
            pCurve->GetAllPoint(ptList);
            foreach(auto fp, ptList) {
                if (GeoUtility::samePoint(fp, ptCatch))
                {
                    return;
                }
            }

            // case 3
            if (count == 1)
            {
                auto pEle0 = pCurve->GetEleListNode(0);

                if (pEle0->getElementType() == ELEMENT_CIRCLE)
                {
                    auto pCircle = dynamic_cast<ElementCircle*>(pEle0);
                    if (!pCircle)
                    {
                        return;
                    }

                    auto ps = pCircle->getStart();
                    auto pc = pCircle->getCenter();
                    auto r = pCircle->getRadius();
                    auto ccw = pCircle->getCCW();

                    MxPoint midPt1;
                    MxPoint midPt2;
                    int newR;
                    bool ok1 = BaseGeoUtil::calcArcMidPtAndR(ps, ptCatch, pc, ccw, midPt1, newR);
                    bool ok2 = BaseGeoUtil::calcArcMidPtAndR(ptCatch, ps, pc, ccw, midPt2, newR);

                    auto pts1 = GeoUtility::arcToPointsByTol(pc.x(), pc.y(), r, ps.x(), ps.y(), ptCatch.x(), ptCatch.y(), ccw);
                    auto pts2 = GeoUtility::arcToPointsByTol(pc.x(), pc.y(), r, ptCatch.x(), ptCatch.y(), ps.x(), ps.y(), ccw);
                    QVector<MPoint> qVec1 = QVector<MPoint>::fromStdVector(pts1);
                    QVector<MPoint> qVec2 = QVector<MPoint>::fromStdVector(pts2);

                    auto pArc1 = new ElementArc();
                    auto pArc2 = new ElementArc();

                    pArc1->setStart(ps);
                    pArc1->setEnd(ptCatch);
                    pArc1->setCenter(pc);
                    pArc1->setMiddle(midPt1);
                    pArc1->setCCW(ccw);
                    pArc1->setRadius(r);
                    pArc1->setPoints(qVec1);
                    pArc1->CalcRect();

                    pArc2->setStart(ptCatch);
                    pArc2->setEnd(ps);
                    pArc2->setCenter(pc);
                    pArc2->setMiddle(midPt2);
                    pArc2->setCCW(ccw);
                    pArc2->setRadius(r);
                    pArc2->setPoints(qVec2);
                    pArc2->CalcRect();

                    pCurve->RemoveAllEleList();

                    pCurve->append(pArc1);
                    pCurve->append(pArc2);
                    pCurve->setDrawType(DRAWTYPE_CURVE);
                    return;
                }
            }

            // case 2
            if (pEle->getElementType() == ELEMENT_ARC)
            {
                auto pArc = dynamic_cast<ElementArc*>(pEle);
                if (!pArc)
                {
                    return;
                }

                int r = pArc->getRadius();
                auto pc = pArc->getCenter();
                auto ps = pArc->getStart();
                auto pe = pArc->getEnd();
                bool ccw = pArc->getCCW();

                if (GeoUtility::samePoint(ps, ptCatch))
                {
                    return;
                }

                if (GeoUtility::samePoint(pe, ptCatch))
                {
                    return;
                }

                std::vector<MxArcPtr> arcs = GeoUtility::splitArc_ont_point(pArc, ptCatch);
                if (arcs.size() > 0)
                {
                    pCurve->RemoveOneEleList(pEle);
                    int idx = elementIndex;
                    for (auto arc : arcs)
                    {
                        auto ps0 = arc->getStart();
                        auto pe0 = arc->getEnd();

                        arc->SetSelected(true);
                        arc->SetDrawPen(pEle->getColor().name(), pEle->getLayer());
                        auto pts = GeoUtility::arcToPointsByTol(pc.x(), pc.y(), r, ps0.x(), ps0.y(), pe0.x(), pe0.y(), ccw);
                        QVector<MPoint> qVec = QVector<MPoint>::fromStdVector(pts);
                        pArc->setPoints(qVec);

                        pCurve->insertEleListNode(idx, arc);
                        idx++;
                    }
                }
                //                foreach(auto ele,pCurve->GetEleList()){
                //                    qDebug()<<"ptFirst="<<ele->GetFirstPoint().toPoint()<<"  ptLast="<<ele->GetLastPoint().toPoint();
                //                }
                return;
            }

            // case 4
            if (pEle->getElementType() == ELEMENT_POLYLINE)
            {
                auto pPolyline = dynamic_cast<ElementPolyline*>(pEle);

                if (!pPolyline)
                {
                    return;
                }

                auto pt = pPolyline->GetPoint(nodeIndex);
                if (GeoUtility::samePoint(pt, ptCatch))
                {
                    return;
                }

                pPolyline->insertListNode(nodeIndex + 1, ptCatch);

                return;
            }

            pDraw->HighLightElement(-1, -1, QPoint(0, 0));//重置绘制状态
            m_source->AddNewDo(m_source->m_strCurSelCadId);
            m_source->update();
        }
    }

    return;
}

//手动排序
void DataOperate::OnLButtonDownSort(QMouseEvent* event) {
    CadPaintPara* paint_para = m_source->paint_para;
    QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());
    //记录鼠标点击次数，对于绘制图形，不同的点击次数下的绘制动作不同
    m_source->m_KeySts.InitSetMousePoint(logic_point);
    m_source->m_CrossPointList.clear();

    bool bNeedUpdate = false;
    //如果点在空白处则设置选中模式子模式为框选状态
    //m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_NULL);
    //如果点击位置是某个图标，则切换子模式状态

    //记录鼠标点击次数，对于绘制图形，不同的点击次数下的绘制动作不同
    m_source->m_KeySts.InitSetMousePoint(logic_point);

    QPoint dev_point = event->pos();
    m_source->m_rect_x = logic_point.x();
    m_source->m_rect_y = logic_point.y();
    m_source->m_rect_w = 1;
    m_source->m_rect_h = 1;

    m_source->m_move_x = 0;
    m_source->m_move_y = 0;

    QPoint ptLeftTop(dev_point.x() - 4, dev_point.y() - 4);
    QPoint ptRightBottom(dev_point.x() + 4, dev_point.y() + 4);
    QPoint ptLogicLeftTop = paint_para->m_transform.inverted().map(ptLeftTop);
    QPoint ptLogicRightBottom = paint_para->m_transform.inverted().map(ptRightBottom);
    CRectEx rcSel(ptLogicLeftTop, ptLogicRightBottom);

    m_source->m_ViewSelPoint = 0;
    //若图形已处于选中状态，先判断是否落在拖动点上
    int nSelPt = -1;

    bool bselNull = true;//如果点击或框选到空白处则清除选中
    foreach(auto pDraw, m_source->m_DrawList) {
        if (pDraw == nullptr) {
            continue;
        }

        //qDebug() << "鼠标点击耗时" << time.elapsed() << "毫秒";

        if ((m_source->IsRectSelDraw(rcSel, pDraw, m_source->m_nCalcRectWithoutTech)) != -1) {//点击有落在曲线上
            m_source->AddSortList(pDraw);
            //重新计算空走数据
            BusinessUtility::generateEmptyMoveEdges(m_source->m_SortList);

            //m_source->AddNewDo(m_source->m_strCurSelCadId);
        }
    }
    if (bselNull == true && nSelPt == -1) {
        bool bUpdate = false;
        if (m_source->m_SelList.size() > 0) {
            bUpdate = true;
        }
        m_source->ClearAllSelect();
        m_source->CalSelectRect();
        emit qml_FinishDraw();
    }
    update();
    m_source->TellQmlStateChange();

    return;
}

void DataOperate::OnHoverMoveSort(QHoverEvent* event) {
    CadPaintPara* paint_para = m_source->paint_para;
    QPoint logic_point = paint_para->m_transform.inverted().map(event->pos());//设备单位转逻辑单位
    m_source->m_KeySts.m_mouseMovePt = logic_point;
    m_source->m_rect_w = logic_point.x() - m_source->m_rect_x;
    m_source->m_rect_h = logic_point.y() - m_source->m_rect_y;

    QPoint dev_point = event->pos();
    QPoint ptLeftTop(dev_point.x() - 4, dev_point.y() - 4);
    QPoint ptRightBottom(dev_point.x() + 4, dev_point.y() + 4);
    QPoint ptLogicLeftTop = paint_para->m_transform.inverted().map(ptLeftTop);
    QPoint ptLogicRightBottom = paint_para->m_transform.inverted().map(ptRightBottom);
    CRectEx rcSel(ptLogicLeftTop, ptLogicRightBottom);
    bool blocksel = false;//此变量用于设置锁定只选中一个图形，当一个图形被设置为选中时，后面图形不管是被点中也不会变为选中状态

    int nLen = m_source->m_DrawList.size();
    m_nCurHoverIndex = -1;
    if (m_source->m_nMouseHoverEnable == 1)//从配置文件读上来，判断是否需要响应鼠标经过图形
    {
        for (int i = 0; i < nLen; i++) {
            CDraw* pDraw = m_source->m_DrawList[i];
            if (pDraw == nullptr) {
                continue;
            }

            if ((m_source->IsRectSelDraw(rcSel, pDraw, m_source->m_nCalcRectWithoutTech)) != -1 && blocksel == false) {//点击有落在曲线上
                if (pDraw->m_bMouseOver == false) {//增加此判断条件是为了减少刷新次数，当图形被鼠标经过状态发生变化时才刷新
                    pDraw->SetMouseOver(true);
                    update();
                    blocksel = true;
                }
                else {
                    pDraw->SetMouseOver(true);
                    blocksel = true;
                }
                m_nCurHoverIndex = i;
            }
            else {
                if (pDraw->m_bMouseOver == true) {
                    pDraw->SetMouseOver(false);
                    update();
                }
                else {
                    pDraw->SetMouseOver(false);
                }
            }

            if (ElementBase::GetShowPiece() == 1) {
                bool bRes = false;
                if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
                    if (pDraw->m_DrawRect.PtInRect(logic_point)) {//鼠标点在图形外框内才再去判断是否再图形内
                        bRes = pDraw->IsPtInCurve(logic_point);
                        if (bRes) {
                            if (pDraw->m_bMouseOver == false) {//增加此判断条件是为了减少刷新次数，当图形被鼠标经过状态发生变化时才刷新
                                pDraw->SetMouseOver(true);
                                update();
                                blocksel = true;
                            }
                            else {
                                pDraw->SetMouseOver(true);
                                blocksel = true;
                            }
                        }
                        else {
                            if (pDraw->m_bMouseOver == true) {
                                pDraw->SetMouseOver(false);
                                update();
                            }
                            else {
                                pDraw->SetMouseOver(false);
                            }
                        }
                    }
                    else {
                        if (pDraw->m_bMouseOver == true) {
                            pDraw->SetMouseOver(false);
                            update();
                        }
                        else {
                            pDraw->SetMouseOver(false);
                        }
                    }
                }
            }
        }
    }//从配置文件读上来，判断是否需要响应鼠标经过图形

    return;
}

void DataOperate::OnLButtonUpSort(QMouseEvent* event)
{
    return;
}

void DataOperate::OnRButtonDownSort(QMouseEvent* event)
{
    m_source->m_KeySts.nLButtonTimes = 0;
    m_source->ClearAllSelect();
    m_source->RemoveClipElement();
    //m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_NULL);
    //告诉QML状态发生变化
    m_source->TellQmlStateChange();
    update();

    return;
}

void DataOperate::OnDbLButtonDownSort(QMouseEvent* event) {
    return;
}

////////////////////////////////////////////////////////
//处理键盘按键操作，原点在不同方位时，图形移动方向需要对应调整 使感官上图形移动方向与键盘方向键一致
/** 对应方向键左
         * @brief CadMgr2D::OnKeyLeft
         */
void DataOperate::OnKeyLeft() {
    int nMoveLen = m_source->m_nKeyboardMoveLen;
    int nLen = m_source->m_SelList.size();
    if (m_ViewType == VIEWTYPE_SEL && nLen > 0 && nMoveLen != 0) {
        if (m_source->m_nOrigin == 0 || m_source->m_nOrigin == 3) {//
            nMoveLen *= -1;//表示左移坐标会减小，所以乘于-1
        }
        for (int i = 0; i < nLen; i++) {
            m_source->m_SelList[i]->TransMove(nMoveLen, 0);
        }
        m_source->CalSelectRect();
    }

    return;
}

/** 对应方向键右
         * @brief CadMgr2D::OnKeyRight
         */
void DataOperate::OnKeyRight() {
    int nMoveLen = m_source->m_nKeyboardMoveLen;
    int nLen = m_source->m_SelList.size();
    if (m_ViewType == VIEWTYPE_SEL && m_source->m_SelList.size() > 0 && nMoveLen != 0) {
        if (m_source->m_nOrigin == 1 || m_source->m_nOrigin == 2) {//
            nMoveLen *= -1;//表示右移坐标会减小，所以乘于-1
        }
        for (int i = 0; i < nLen; i++) {
            m_source->m_SelList[i]->TransMove(nMoveLen, 0);
        }
        m_source->CalSelectRect();
    }

    return;
}

/** 对应方向键上
         * @brief CadMgr2D::OnKeyUp
         */
void DataOperate::OnKeyUp() {
    int nMoveLen = m_source->m_nKeyboardMoveLen;
    int nLen = m_source->m_SelList.size();
    if (m_ViewType == VIEWTYPE_SEL && m_source->m_SelList.size() > 0 && nMoveLen != 0) {
        if (m_source->m_nOrigin == 0 || m_source->m_nOrigin == 1) {//
            nMoveLen *= -1;//表示上移坐标会减小，所以乘于-1
        }
        for (int i = 0; i < nLen; i++) {
            m_source->m_SelList[i]->TransMove(0, nMoveLen);
        }
        m_source->CalSelectRect();
    }

    return;
}
/** 对应方向键下
         * @brief CadMgr2D::OnKeyDown
         */
void DataOperate::OnKeyDown() {
    int nMoveLen = m_source->m_nKeyboardMoveLen;
    int nLen = m_source->m_SelList.size();
    if (m_ViewType == VIEWTYPE_SEL && m_source->m_SelList.size() > 0 && nMoveLen != 0) {
        if (m_source->m_nOrigin == 2 || m_source->m_nOrigin == 3) {//
            nMoveLen *= -1;//表示左移坐标会减小，所以乘于-1
        }
        for (int i = 0; i < nLen; i++) {
            m_source->m_SelList[i]->TransMove(0, nMoveLen);
        }
        m_source->CalSelectRect();
    }

    return;
}

//绘图方式修改，添加处理
void DataOperate::SetDrawStep(int iStep)
{
    //    if()
}

void DataOperate::CurrentDrawRightBtEnd()
{
    bool bNeedUpdate = false;
    if (m_ViewSubType == OP_SELECT_PROCESS)
    {
        LOG_WARNING(QString("m_ViewSubType == OP_SELECT_PROCESS").toStdString());
        emit createCutData(0, 0, 0, 0, 0, false);
        return;
    }

    if (m_source->m_pCurDraw == nullptr || m_source->m_tCurve == nullptr)
    {
        if (m_ViewSubType != OP_MEASURE_DIST &&
            m_ViewSubType != OP_SET_BRIDGE &&
            m_ViewSubType != OP_SET_BREAK_LINE &&
            m_ViewSubType != OP_MODIFY_START) {
            return;
        }
    }

    if (m_ViewSubType == OP_POLYLINE || m_ViewSubType == OP_LINE || m_ViewSubType == OP_SPLINE) {
        if (m_source->m_KeySts.nLButtonTimes == 1) {
            m_source->m_DrawList.takeLast();
            //            if (m_source->m_tCurve != nullptr) {
            //                delete (m_source->m_tCurve);
            //            }
            if (m_source->m_pCurDraw != nullptr) {
                delete (m_source->m_pCurDraw);
            }
            m_source->m_tCurve = nullptr;
            m_source->m_pCurDraw = nullptr;
            return;
        }
        if (2 == m_source->m_KeySts.nLButtonTimes)
        {
            if (m_source->m_tCurve != nullptr)
            {
                m_source->m_KeySts.bRButtonDown = true;
            }
        }
        m_source->m_tCurve->m_bFinished = true;
        if (m_source->m_pCurDraw->GetFirstPoint() == m_source->m_pCurDraw->GetLastPoint()) {
            m_source->m_pCurDraw->m_bClosed = true;
        }
        else {
            m_source->m_pCurDraw->m_bClosed = false;
        }
        QList<MPoint> ptlist;
        m_source->m_pCurDraw->GetAllPoint(ptlist);
        m_source->m_tCurve->m_elementRect.reset();

        if (ptlist.count() <= 1) {//还没绘制完成按esc中断
            m_source->m_DrawList.takeLast();
            delete m_source->m_pCurDraw;
            m_source->m_pCurDraw = nullptr;
            m_source->m_tCurve = nullptr;
        }

        bNeedUpdate = true;
        if (m_ViewSubType == OP_SPLINE && ptlist.count() >= 4) {
            ElementPolyline* pPolyline = new ElementPolyline();
            pPolyline->SetDrawPen(m_source->m_pCurDraw->getColor().name(), m_source->m_pCurDraw->getLayer());
            QList<MPoint> ptList;
            m_source->m_tCurve->GetAllPoint(ptList);
            foreach(auto pt, ptList) {
                pPolyline->AddPoint(pt);
            }
            Curve* tCurve = (Curve*)(m_source->m_pCurDraw);
            m_source->m_tCurve = pPolyline;
            tCurve->RemoveAllEleList();
            tCurve->append(pPolyline);
        }
        m_source->AddNewDo(m_source->m_strCurSelCadId);
    }
    else if (m_ViewSubType == OP_RECTANGLE || m_ViewSubType == OP_SQUARE || m_ViewSubType == OP_POLYGON ||
        m_ViewSubType == OP_CIRCLE || m_ViewSubType == OP_3PT_ARC || m_ViewSubType == OP_SCAN_ARC) {
        if (m_source->m_KeySts.nLButtonTimes == 1) {
            m_source->m_DrawList.takeLast();
            //            if (m_source->m_tCurve != nullptr) {
            //                delete (m_source->m_tCurve);
            //            }
            if (m_source->m_pCurDraw != nullptr) {
                delete (m_source->m_pCurDraw);
            }
            m_source->m_tCurve = nullptr;
            m_source->m_pCurDraw = nullptr;
        }
        bNeedUpdate = true;
        m_iDrawStep = -1;

        emit qml_FinishDraw();
        return;
    }

    else if (m_ViewSubType == OP_SINGLE_LINE) {
        if (m_source->m_KeySts.nLButtonTimes == 1) {
            m_source->m_DrawList.takeLast();
            //            if (m_source->m_tCurve != nullptr) {
            //                delete (m_source->m_tCurve);
            //            }
            if (m_source->m_pCurDraw != nullptr) {
                delete (m_source->m_pCurDraw);
            }
            m_source->m_tCurve = nullptr;
            m_source->m_pCurDraw = nullptr;
            m_source->AddNewDo(m_source->m_strCurSelCadId);
            return;
        }
        if (m_source->m_pCurDraw != nullptr) {
            m_source->m_DrawList.takeLast();
            delete m_source->m_pCurDraw;
            m_source->m_pCurDraw = nullptr;
            m_source->m_tCurve = nullptr;
        }
    }
    else if (m_ViewSubType == OP_POINT) {
        emit qml_FinishDraw();
        if (m_source->m_nDrawPointSerial == 1) {
            return;
        }
    }
    else if (m_ViewSubType == OP_ELLIPSE) {
        if (m_source->m_KeySts.nLButtonTimes == 1) {
            m_source->m_DrawList.takeLast();
            //            if (m_source->m_tCurve != nullptr) {
            //                delete (m_source->m_tCurve);
            //            }
            if (m_source->m_pCurDraw != nullptr) {
                delete (m_source->m_pCurDraw);
            }
            m_source->m_tCurve = nullptr;
            m_source->m_pCurDraw = nullptr;
            return;
        }

        ElementEllipse* pEllipse = (ElementEllipse*)m_source->m_tCurve;
        if (pEllipse->getElementType() != ELEMENT_ELLIPSE) {
            return;
        }

        double tol = 0.01; // mm
        std::vector<ElementBase*> edges;
        QList<ElementBase*> edgeQList;

        EllipseSplitor splitor;
        splitor.splitEllipseArc(pEllipse, tol, edges);

        int n = pEllipse->getArcCount();
        if (n != 0) {
            pEllipse->clearArcs();
        }

        for (auto e : edges)
        {
            edgeQList.push_back(e);
        }
        pEllipse->setArcList(edgeQList);

        m_source->m_pCurDraw->m_bClosed = true;
        bNeedUpdate = true;
        m_iDrawStep = -1;
    }
    else if (m_ViewSubType == OP_TEXT) {
        QStringList textList;
        QString str;
        textList.append(((ElementText*)m_source->m_tCurve)->m_strText);//0
        str.setNum(((ElementText*)m_source->m_tCurve)->m_nTextHeigth);
        textList.append(str);//1
        str.setNum(((ElementText*)m_source->m_tCurve)->m_nTextColumn);
        textList.append(str);//2
        textList.append(((ElementText*)m_source->m_tCurve)->m_strFont);//3
        str.setNum(((ElementText*)m_source->m_tCurve)->m_nFontIndex);
        textList.append(str);//4
        double dAngle = CadMath::RadianToAngle(((ElementText*)m_source->m_tCurve)->m_dAngle);
        str.setNum(dAngle);
        textList.append(str);//5
        str.setNum(((ElementText*)m_source->m_tCurve)->m_nFontPackIndex);
        textList.append(str);//6

        ElementText* pText = (ElementText*)m_source->m_tCurve;
        pText->m_elementRect.reset();

        emit set_text_by_cpp(textList);
    }
    else if (m_ViewSubType == OP_MEASURE_DIST) {
        CurrentDrawEnd_measureDist();

        return;
    }
    else if (m_ViewSubType == OP_SET_BRIDGE) {
        m_iDrawStep = -1;
    }
    else if (m_ViewSubType == OP_SET_BREAK_LINE) {//画线裁断
        m_iDrawStep = -1;
    }
    else if (m_ViewSubType == OP_SET_BREAK_POINT) {//打点裁断
    }
    else if (m_ViewSubType == OP_MODIFY_START) {
        //m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_NULL);
        m_source->m_bManualLeaderLine = false;
        foreach(auto tDraw, m_source->m_DrawList) {
            if (tDraw == nullptr) {
                continue;
            }

            tDraw->HighLightElement(-1, -1, QPoint(0, 0));//重置绘制状态
        }
    }

    if (m_source->m_tCurve != nullptr)
    {
        m_source->m_tCurve->m_bFinished = true;
    }
    if (m_source->m_pCurDraw != nullptr)
    {
        m_source->m_pCurDraw->m_bFinished = true;
    }

    m_source->m_pDrawCatch = nullptr;
    //恢复选择模式
    if (m_source->m_pCurDraw != nullptr) {
        m_source->m_pCurDraw->CalcRect();
        m_source->ClearAllSelect();

        m_source->AddSelectDraw(m_source->m_pCurDraw);
        m_source->CalSelectRect();
        m_source->m_pCurDraw = nullptr;
    }

    //绘制结束时点击右键，放到cad类里去修改鼠标模式
    if (!(m_ViewSubType == OP_POLYLINE || m_ViewSubType == OP_LINE || m_ViewSubType == OP_SPLINE || m_ViewSubType == OP_MODIFY_START)) {
        m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_NULL);
    }

    m_source->m_KeySts.nLButtonTimes = 0;
    SetCheckDrawType();

    m_source->updateLayerList();
    if (m_source->m_tCurve != nullptr) {
        m_source->m_tCurve->m_cDrawStep = -1;
        m_source->m_tCurve = nullptr;
    }

    emit qml_FinishDraw();
    //    if(bNeedUpdate)
    m_source->update();

    return;
}

/** 绘图模式下，鼠标右键弹起响应函数，用于设置绘图结束，鼠标操作时响应
         * @brief CadMgr2D::CurrentDrawEnd
         */
void DataOperate::CurrentDrawEnd()
{
    LOG_INFO(QString("m_ViewSubType = %1").arg(m_ViewSubType).toStdString());

    if (!m_source) {
        LOG_ERROR("m_source is null in CurrentDrawEnd");
        return;
    }

    bool bNeedUpdate = false;
    if (m_source->m_pCurDraw == nullptr || m_source->m_tCurve == nullptr)
    {
        if (m_ViewSubType != OP_MEASURE_DIST &&
            m_ViewSubType != OP_SET_BRIDGE &&
            m_ViewSubType != OP_SET_BREAK_LINE &&
            m_ViewSubType != OP_MODIFY_START) {
            return;
        }
    }

    if (m_ViewSubType == OP_POLYLINE || m_ViewSubType == OP_LINE || m_ViewSubType == OP_SPLINE) {
        if (2 == m_source->m_KeySts.nLButtonTimes)
        {
            if (m_source->m_tCurve != nullptr)
            {
                m_source->m_KeySts.bRButtonDown = true;
            }
        }
        m_source->m_tCurve->m_bFinished = true;
        if (m_source->m_pCurDraw->GetFirstPoint() == m_source->m_pCurDraw->GetLastPoint()) {
            m_source->m_pCurDraw->m_bClosed = true;
        }
        else {
            m_source->m_pCurDraw->m_bClosed = false;
        }
        QList<MPoint> ptlist;
        m_source->m_pCurDraw->GetAllPoint(ptlist);
        m_source->m_tCurve->m_elementRect.reset();

        if (ptlist.count() <= 1) {//还没绘制完成按esc中断
            m_source->m_DrawList.takeLast();
            delete m_source->m_pCurDraw;
            m_source->m_pCurDraw = nullptr;
            m_source->m_tCurve = nullptr;
        }

        bNeedUpdate = true;

        if (m_ViewSubType == OP_SPLINE) {
            ElementPolyline* pPolyline = new ElementPolyline();
            pPolyline->SetDrawPen(m_source->m_pCurDraw->getColor().name(), m_source->m_pCurDraw->getLayer());
            QList<MPoint> ptList;
            m_source->m_tCurve->GetAllPoint(ptList);
            foreach(auto pt, ptList) {
                pPolyline->AddPoint(pt);
            }
            Curve* tCurve = (Curve*)(m_source->m_pCurDraw);
            m_source->m_tCurve = pPolyline;
            tCurve->RemoveAllEleList();
            tCurve->append(pPolyline);
        }
    }
    else if (m_ViewSubType == OP_RECTANGLE) {
        m_source->m_pCurDraw->m_bClosed = true;
        bNeedUpdate = true;
        m_iDrawStep = -1;

        emit qml_FinishDraw();
    }
    else if (m_ViewSubType == OP_ARC_RECTANGLE) {
        m_source->m_pCurDraw->m_bClosed = true;
        bNeedUpdate = true;
        m_iDrawStep = -1;

        emit qml_FinishDraw();
    }
    else if (m_ViewSubType == OP_RUNWAY_RECTANGLE) {
        m_source->m_pCurDraw->m_bClosed = true;
        bNeedUpdate = true;
        m_iDrawStep = -1;

        emit qml_FinishDraw();
    }
    else if (m_ViewSubType == OP_SQUARE) {
        m_source->m_pCurDraw->m_bClosed = true;
        bNeedUpdate = true;
        m_iDrawStep = -1;
        emit qml_FinishDraw();
    }
    else if (m_ViewSubType == OP_POLYGON) {
        m_source->m_pCurDraw->m_bClosed = true;
        emit qml_FinishDraw();
        m_iDrawStep = -1;
    }
    else if (m_ViewSubType == OP_SINGLE_LINE) {
        if (m_source->m_pCurDraw != nullptr) {
            m_source->m_DrawList.takeLast();
            delete m_source->m_pCurDraw;
            m_source->m_pCurDraw = nullptr;
            m_source->m_tCurve = nullptr;
        }
    }
    else if (m_ViewSubType == OP_POINT) {
        emit qml_FinishDraw();
        if (m_source->m_nDrawPointSerial == 1) {
            if (m_source->m_tCurve != nullptr)
            {
                m_source->m_tCurve->m_bFinished = true;
            }
            if (m_source->m_pCurDraw != nullptr)
            {
                m_source->m_pCurDraw->m_bFinished = true;
            }
            m_source->updateLayerList();
            m_source->AddNewDo(m_source->m_strCurSelCadId);
            m_source->update();
            return;
        }
    }
    else if (m_ViewSubType == OP_CIRCLE) {
        //        ElementCircle * pCircle = (ElementCircle*)m_source->m_tCurve;
        //        pCircle->CircleToPolyline();
        //        m_source->m_pCurDraw->m_bIsClosed = true;
        //        bNeedUpdate =true;
        m_iDrawStep = -1;
    }
    else if (m_ViewSubType == OP_3PT_ARC) {
        m_iDrawStep = -1;
    }
    else if (m_ViewSubType == OP_SCAN_ARC)
    {
        m_iDrawStep = -1;
    }
    else if (m_ViewSubType == OP_ELLIPSE) {
        ElementEllipse* pEllipse = (ElementEllipse*)m_source->m_tCurve;
        if (pEllipse->getElementType() != ELEMENT_ELLIPSE) {
            return;
        }
        //pEllipse->EllipseToPolyline();

        double tol = 0.01; // mm
        std::vector<ElementBase*> edges;
        QList<ElementBase*> edgeQList;
        EllipseSplitor splitor;
        splitor.splitEllipseArc(pEllipse, tol, edges);

        int n = pEllipse->getArcCount();
        if (n != 0) {
            pEllipse->clearArcs();
        }

        for (auto e : edges)
        {
            edgeQList.push_back(e);
        }
        pEllipse->setArcList(edgeQList);

        m_source->m_pCurDraw->m_bClosed = true;
        bNeedUpdate = true;
        m_iDrawStep = -1;
    }
    else if (m_ViewSubType == OP_TEXT) {
        QStringList textList;
        QString str;
        textList.append(((ElementText*)m_source->m_tCurve)->m_strText);//0
        str.setNum(((ElementText*)m_source->m_tCurve)->m_nTextHeigth);
        textList.append(str);//1
        str.setNum(((ElementText*)m_source->m_tCurve)->m_nTextColumn);
        textList.append(str);//2
        textList.append(((ElementText*)m_source->m_tCurve)->m_strFont);//3
        str.setNum(((ElementText*)m_source->m_tCurve)->m_nFontIndex);
        textList.append(str);//4
        double dAngle = CadMath::RadianToAngle(((ElementText*)m_source->m_tCurve)->m_dAngle);
        str.setNum(dAngle);
        textList.append(str);//5
        str.setNum(((ElementText*)m_source->m_tCurve)->m_nFontPackIndex);
        textList.append(str);//6

        ElementText* pText = (ElementText*)m_source->m_tCurve;
        pText->m_elementRect.reset();

        emit set_text_by_cpp(textList);
    }
    else if (m_ViewSubType == OP_MEASURE_DIST) {
        CurrentDrawEnd_measureDist();

        return;
    }
    else if (m_ViewSubType == OP_SET_BRIDGE) {
        m_iDrawStep = -1;
    }
    else if (m_ViewSubType == OP_SET_BREAK_LINE) {//画线裁断
        m_iDrawStep = -1;
    }
    else if (m_ViewSubType == OP_SET_BREAK_POINT) {//打点裁断
    }
    else if (m_ViewSubType == OP_MODIFY_START) {
        //m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_NULL);
        m_source->m_bManualLeaderLine = false;
        QMutexLocker locker(&m_source->_sourct_mutex);
        //m_source->source_lock("OP_MODIFY_START");//lxz
        foreach(auto tDraw, m_source->m_DrawList) {
            if (tDraw == nullptr) {
                continue;
            }

            tDraw->HighLightElement(-1, -1, QPoint(0, 0));//重置绘制状态
        }
        //m_source->source_unlock("OP_MODIFY_START");//lxz
    }

    if (m_source->m_tCurve != nullptr)
    {
        m_source->m_tCurve->m_bFinished = true;
    }
    if (m_source->m_pCurDraw != nullptr)
    {
        m_source->m_pCurDraw->m_bFinished = true;
    }

    m_source->m_pDrawCatch = nullptr;
    if (m_ViewSubType == OP_ELLIPSE) {
        if (m_source->m_pCurDraw != nullptr) {
            if (m_source->m_pCurDraw->getDrawType() == DRAWTYPE_ELLIPSE) {
                Curve* tEllipse = (Curve*)(m_source->m_pCurDraw);
                auto rect = tEllipse->CalcRect();

                int maxSize = 5 * DATA_UNIT;
                if (rect.Width() > maxSize && rect.Height() > maxSize)
                {
                    QMutexLocker(&m_source->_sourct_mutex);
                    //m_source->source_lock("SimplifyNode");//lxz
                    m_source->SimplifyNode(tEllipse);
                    //m_source->source_unlock("SimplifyNode");//lxz
                }
            }
        }
    }
    //恢复选择模式
    if (m_source->m_pCurDraw != nullptr) {
        m_source->m_pCurDraw->CalcRect();
        m_source->ClearAllSelect();

        m_source->AddSelectDraw(m_source->m_pCurDraw);
        m_source->CalSelectRect();
        m_source->m_pCurDraw = nullptr;
    }
    if (!(m_ViewSubType == OP_POINT)) {
        m_source->AddNewDo(m_source->m_strCurSelCadId);
    }

    m_source->m_KeySts.nLButtonTimes = 0;
    SetCheckDrawType();

    m_source->updateLayerList();
    if (m_source->m_tCurve != nullptr) {
        m_source->m_tCurve->m_cDrawStep = -1;
        m_source->m_tCurve = nullptr;
    }


    m_source->update();
    //绘制结束时点击右键，放到cad类里去修改鼠标模式
    if (!(m_ViewSubType == OP_POLYLINE || m_ViewSubType == OP_LINE || m_ViewSubType == OP_SPLINE || m_ViewSubType == OP_MODIFY_START)) {
        m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_NULL);
    }

    emit qml_FinishDraw();
    //    if(bNeedUpdate)

    return;
}

/** 绘制模式下按中途Esc键盘按键
 * @brief DataOperate::CurrentDrawEsc
 */
void DataOperate::CurrentDrawEsc()
{
    LOG_INFO(QString("m_ViewSubType = %1").arg(m_ViewSubType).toStdString());

    if (!m_source) {
        LOG_ERROR("m_source is null in CurrentDrawEsc");
        return;
    }

    bool bNeedUpdate = false;
    if (m_source->m_pCurDraw == nullptr || m_source->m_tCurve == nullptr)
    {
        if (m_ViewSubType != OP_MEASURE_DIST &&
            m_ViewSubType != OP_SET_BRIDGE &&
            m_ViewSubType != OP_SET_BREAK_LINE) {
            return;
        }
    }
    if (m_ViewSubType == OP_POLYLINE || m_ViewSubType == OP_LINE || m_ViewSubType == OP_SPLINE) {
        if (2 == m_source->m_KeySts.nLButtonTimes)
        {
            if (m_source->m_tCurve != nullptr)
            {
                m_source->m_KeySts.bRButtonDown = true;
            }
        }
        m_source->m_tCurve->m_bFinished = true;
        if (m_source->m_pCurDraw->GetFirstPoint() == m_source->m_pCurDraw->GetLastPoint()) {
            m_source->m_pCurDraw->m_bClosed = true;
        }
        else {
            m_source->m_pCurDraw->m_bClosed = false;
        }
        QList<MPoint> ptlist;
        m_source->m_pCurDraw->GetAllPoint(ptlist);
        if (ptlist.count() <= 1) {//还没绘制完成按esc中断
            m_source->m_DrawList.takeLast();
            delete m_source->m_pCurDraw;
            m_source->m_pCurDraw = nullptr;
            m_source->m_tCurve = nullptr;
        }

        bNeedUpdate = true;
    }
    else if (m_ViewSubType == OP_RECTANGLE) {
        m_source->m_pCurDraw->m_bClosed = true;
        bNeedUpdate = true;
        m_iDrawStep = -1;

        m_source->m_DrawList.takeLast();
        delete m_source->m_pCurDraw;
        m_source->m_pCurDraw = nullptr;
        m_source->m_tCurve = nullptr;

        emit qml_FinishDraw();
    }
    else if (m_ViewSubType == OP_SQUARE) {
        m_source->m_pCurDraw->m_bClosed = true;
        bNeedUpdate = true;
        m_iDrawStep = -1;

        m_source->m_DrawList.takeLast();
        delete m_source->m_pCurDraw;
        m_source->m_pCurDraw = nullptr;
        m_source->m_tCurve = nullptr;

        emit qml_FinishDraw();
    }
    else if (m_ViewSubType == OP_POLYGON) {
        m_source->m_pCurDraw->m_bClosed = true;
        emit qml_FinishDraw();
        m_iDrawStep = -1;

        m_source->m_DrawList.takeLast();
        delete m_source->m_pCurDraw;
        m_source->m_pCurDraw = nullptr;
        m_source->m_tCurve = nullptr;
    }
    else if (m_ViewSubType == OP_SINGLE_LINE) {
        if (m_source->m_pCurDraw != nullptr) {
            m_source->m_DrawList.takeLast();
            delete m_source->m_pCurDraw;
            m_source->m_pCurDraw = nullptr;
            m_source->m_tCurve = nullptr;
        }
    }
    else if (m_ViewSubType == OP_POINT) {
        emit qml_FinishDraw();
        if (m_source->m_nDrawPointSerial == 1) {
            if (m_source->m_tCurve != nullptr)
            {
                m_source->m_tCurve->m_bFinished = true;
            }
            if (m_source->m_pCurDraw != nullptr)
            {
                m_source->m_pCurDraw->m_bFinished = true;
            }
            m_source->updateLayerList();
            //            m_source->AddNewDo(m_source->m_strCurSelCadId);
            m_source->update();
            return;
        }
    }
    else if (m_ViewSubType == OP_CIRCLE) {
        //        ElementCircle * pCircle = (ElementCircle*)m_source->m_tCurve;
        //        pCircle->CircleToPolyline();
        //        m_source->m_pCurDraw->m_bIsClosed = true;
        //        bNeedUpdate =true;
        m_iDrawStep = -1;
        m_source->m_DrawList.takeLast();
        delete m_source->m_pCurDraw;
        m_source->m_pCurDraw = nullptr;
        m_source->m_tCurve = nullptr;
    }
    else if (m_ViewSubType == OP_3PT_ARC) {
        m_iDrawStep = -1;

        m_source->m_DrawList.takeLast();
        delete m_source->m_pCurDraw;
        m_source->m_pCurDraw = nullptr;
        m_source->m_tCurve = nullptr;
    }
    else if (m_ViewSubType == OP_SCAN_ARC)
    {
        m_iDrawStep = -1;
        m_source->m_DrawList.takeLast();
        delete m_source->m_pCurDraw;
        m_source->m_pCurDraw = nullptr;
        m_source->m_tCurve = nullptr;
    }
    else if (m_ViewSubType == OP_ELLIPSE) {
        m_source->m_DrawList.takeLast();
        delete m_source->m_pCurDraw;
        m_source->m_pCurDraw = nullptr;
        m_source->m_tCurve = nullptr;

        bNeedUpdate = true;
        m_iDrawStep = -1;
    }
    else if (m_ViewSubType == OP_TEXT) {
        QStringList textList;
        QString str;
        textList.append(((ElementText*)m_source->m_tCurve)->m_strText);//0
        str.setNum(((ElementText*)m_source->m_tCurve)->m_nTextHeigth);
        textList.append(str);//1
        str.setNum(((ElementText*)m_source->m_tCurve)->m_nTextColumn);
        textList.append(str);//2
        textList.append(((ElementText*)m_source->m_tCurve)->m_strFont);//3
        str.setNum(((ElementText*)m_source->m_tCurve)->m_nFontIndex);
        textList.append(str);//4
        double dAngle = CadMath::RadianToAngle(((ElementText*)m_source->m_tCurve)->m_dAngle);
        str.setNum(dAngle);
        textList.append(str);//5
        str.setNum(((ElementText*)m_source->m_tCurve)->m_nFontPackIndex);
        textList.append(str);//6
        ElementText* pText = (ElementText*)m_source->m_tCurve;
        pText->m_elementRect.reset();

        emit set_text_by_cpp(textList);
    }
    else if (m_ViewSubType == OP_MEASURE_DIST) {
        CurrentDrawEnd_measureDist();

        return;
    }
    else if (m_ViewSubType == OP_SET_BRIDGE) {
        m_iDrawStep = -1;
    }
    else if (m_ViewSubType == OP_SET_BREAK_LINE) {//画线裁断
        m_iDrawStep = -1;
    }
    else if (m_ViewSubType == OP_SET_BREAK_POINT) {//打点裁断
    }

    if (m_source->m_tCurve != nullptr)
    {
        m_source->m_tCurve->m_bFinished = true;
    }
    if (m_source->m_pCurDraw != nullptr)
    {
        m_source->m_pCurDraw->m_bFinished = true;
    }

    if (m_ViewSubType == OP_POLYLINE
        || m_ViewSubType == OP_LINE
        || m_ViewSubType == OP_SPLINE) {
        m_source->AddNewDo(m_source->m_strCurSelCadId);
    }
    m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_NULL);
    m_source->m_pDrawCatch = nullptr;
    //恢复选择模式
    if (m_source->m_pCurDraw != nullptr) {
        m_source->m_pCurDraw->CalcRect();
        m_source->ClearAllSelect();

        m_source->AddSelectDraw(m_source->m_pCurDraw);
        m_source->CalSelectRect();
        m_source->m_pCurDraw = nullptr;
    }
    m_source->SetViewType(VIEWTYPE_SEL);
    m_source->m_KeySts.nLButtonTimes = 0;
    SetCheckDrawType();

    m_source->updateLayerList();

    if (m_source->m_tCurve != nullptr) {
        m_source->m_tCurve->m_cDrawStep = -1;
        m_source->m_tCurve = nullptr;
    }

    emit qml_FinishDraw();
    //    if(bNeedUpdate)
    m_source->update();

    return;
}

/** 绘制模式下中途按键盘Enter按键
 * @brief DataOperate::CurrentDrawEnter
 */
void DataOperate::CurrentDrawEnter()
{
    return;
}

void DataOperate::CurrentDrawEnd_measureDist()
{
    m_iDrawStep = -1;
    m_source->m_KeySts.nFlags = 1;//标记不绘制测量线
    m_source->m_pCurDraw = nullptr;
    m_source->SetViewType(VIEWTYPE_SEL);
    m_source->m_KeySts.nLButtonTimes = 0;
    m_source->SetViewType(VIEWTYPE_SEL, OP_SEL_NULL);
    m_source->m_pDrawCatch = nullptr;
    emit qml_FinishDraw();
    m_source->m_tCurve = nullptr;

    QString strLength = 0;
    QString strSide1 = 0;
    QString strSide2 = 0;
    QString strAngle = 0;

    QPoint ptMid;
    ptMid = QPoint(m_source->m_KeySts.m_mouseMovePt.x(), m_source->m_KeySts.m_FirstPoint.y());

    double fText = CadMath::ndist(m_source->m_KeySts.m_FirstPoint, m_source->m_KeySts.m_mouseMovePt) / DATA_UNIT;
    strLength = QString::number(fText, 'f', 3);

    fText = CadMath::ndist(m_source->m_KeySts.m_FirstPoint, ptMid) / DATA_UNIT;
    strSide1 = QString::number(fText, 'f', 3);

    fText = CadMath::ndist(ptMid, m_source->m_KeySts.m_mouseMovePt) / DATA_UNIT;
    strSide2 = QString::number(fText, 'f', 3);

    QPoint pt1 = m_source->m_KeySts.m_FirstPoint;
    QPoint pt2 = m_source->m_KeySts.m_mouseMovePt;
    double dAngle = CadMath::GetLineXangle(SDPoint(pt1.x() / DATA_UNIT, pt1.y() / DATA_UNIT), SDPoint(pt2.x() / DATA_UNIT, pt2.y() / DATA_UNIT));
    strAngle = QString::number(dAngle, 'f', 3);
    emit measure_dist_result(strLength + " mm\n", strSide1 + " mm\n", strSide2 + " mm\n", strAngle + tr(" 度"));

    return;
}

//告诉QML当前选中的图形类型
void DataOperate::SetCheckDrawType()
{
    if (m_source->m_SelList.isEmpty() == true) {
        if (m_ViewType != VIEWTYPE_SEL && m_ViewType != VIEWTYPE_VISION) {
            if (!(m_ViewType == VIEWTYPE_DRAW && (m_ViewSubType == OP_MODIFY_START/* || m_ViewSubType == OP_SPLINE*/))) {//绘图模式时，不是修改起点类型，就重置鼠标状态
                m_source->SetViewType(VIEWTYPE_SEL, m_ViewSubType);
                property_type("null");
            }
        }
        else if (m_ViewType == VIEWTYPE_VISION) {
            property_type("vision");
        }
        else {
            property_type("null");
        }
        return;
    }
    //查找选中图形的类别
    foreach(auto pDraw, m_source->m_SelList) {
        //矢量图

        if (pDraw->getDrawType() <= DRAWTYPE_PIECE) {
            //显示路径属性
            property_type("vector");
        }
        //位图
        else if (pDraw->getDrawType() == DRAWTYPE_DIB) {
            //显示位图属性
            property_type("bitmap");
            if (m_source->m_SelList.size() > 1) {
                property_type("vector");
            }
            else if (m_source->m_SelList.size() == 1) {
                //传递位图数据
                QImage* pImage = m_source->GetImageFromDraw(pDraw);//选中的图 我要的Mat 不是这个 我处理一下 稍等
                //框选的时候我把这个图传出来，稍等

                set_image(*pImage);
            }
        }
        //字体
        else if (pDraw->getDrawType() == DRAWTYPE_TEXT) {
            //显示字体属性
            property_type("text");

            ElementText* pText = (ElementText*)(((Curve*)pDraw)->GetEleListNode(0));
            QStringList textList;
            QString str;
            textList.append(pText->m_strText);//0
            str.setNum(pText->m_nTextHeigth);
            textList.append(str);//1
            str.setNum(pText->m_nTextColumn);
            textList.append(str);//2
            textList.append(pText->m_strFont);//3
            str.setNum(pText->m_nFontIndex);
            textList.append(str);//4
            double dAngle = CadMath::RadianToAngle(pText->m_dAngle);
            str.setNum(dAngle);
            textList.append(str);//5
            str.setNum(pText->m_nFontPackIndex);
            textList.append(str);//6

            emit set_text_by_cpp(textList);
        }
    }

    return;
}

int DataOperate::CatchElement(QPoint ptCur, int* pElementIndex, int* pNodeIndex, MPoint* ptCatch, bool catchEleWithTech)
{
    int tol = 4;
    QPoint ptLeftTop(ptCur.x() - tol, ptCur.y() - tol);
    QPoint ptRightBottom(ptCur.x() + tol, ptCur.y() + tol);
    QPoint ptLogicLeftTop = m_source->paint_para->m_transform.inverted().map(ptLeftTop);
    QPoint ptLogicRightBottom = m_source->paint_para->m_transform.inverted().map(ptRightBottom);
    CRectEx rcSel(ptLogicLeftTop, ptLogicRightBottom);
    QPoint ptLogicCenter{ (ptLogicLeftTop.x() + ptLogicRightBottom.x()) / 2, (ptLogicLeftTop.y() + ptLogicRightBottom.y()) / 2 };
    CRectEx tmpRect;

    int nLen = m_source->m_DrawList.size();
    for (int i = 0; i < nLen; i++)
    {
        CDraw* pDraw = m_source->m_DrawList[i];
        if (pDraw == nullptr)
        {
            continue;
        }

        auto rect = pDraw->CalcRect();

        if (!rect.IntersectRect(rcSel, tmpRect))
        {
            continue;
        }

        pDraw->HighLightElement(-1, -1, QPoint(0, 0));//重置绘制状态
        int iNodeIndex = -1;
        MPoint ptCatchOnElement(0, 0);
        int iElementIndex = m_source->CatchPoint(rcSel, pDraw, &ptCatchOnElement, &iNodeIndex, catchEleWithTech);

        if (iElementIndex >= 0)
        {
            pDraw->SetMouseOver(true);
            m_nCurHoverIndex = i;
            pDraw->HighLightElement(iElementIndex, iNodeIndex, ptCatchOnElement.toPoint());

            if (ptCatch != nullptr)
            {
                memcpy(ptCatch, &ptCatchOnElement, sizeof(MPoint));
            }

            if (pNodeIndex != nullptr)
            {
                *pNodeIndex = iNodeIndex;
            }

            if (pElementIndex != nullptr)
            {
                *pElementIndex = iElementIndex;
            }

            return i;
        }
        else
        {
            pDraw->SetMouseOver(false);
        }
    }

    return -1;
}

void DataOperate::clearCache()
{
    m_extMap.clear();

    m_subEleMap.clear();
}

// ============================================================================
// 新增：用于选中加工的函数，将嵌套结构展平为 Curve 列表
// ============================================================================

/**
 * @brief 递归展开 CDraw 为 Curve 列表（深度优先）
 * @param pDraw 要展开的绘图元素
 * @param outCurveList 输出的 Curve 列表
 */
void DataOperate::FlattenDrawToCurveList(CDraw* pDraw, QList<Curve*>& outCurveList)
{
    if (!pDraw)
    {
        return;
    }

    int drawType = pDraw->getDrawType();

    // 1. 如果是 CGroup，递归展开其内部元素
    if (drawType == DRAWTYPE_GROUP)
    {
        CGroup* pGroup = dynamic_cast<CGroup*>(pDraw);
        if (pGroup)
        {
            const auto& groupList = pGroup->getGroupList();
            for (const auto& childDraw : groupList)
            {
                FlattenDrawToCurveList(childDraw, outCurveList);
            }
        }
    }
    // 2. 如果是 Text，展开其内部的 CGroup 结构
    else if (drawType == DRAWTYPE_TEXT)
    {
        // 文字类型现在使用 m_TextPath 保存，不再支持此处理
    }
    // 3. 如果是 Curve、Piece、Circle、Ellipse 等，直接添加
    else if (drawType == DRAWTYPE_CURVE || drawType == DRAWTYPE_CIRCLE ||
        drawType == DRAWTYPE_ELLIPSE || drawType == DRAWTYPE_PIECE)
    {
        Curve* pCurve = dynamic_cast<Curve*>(pDraw);
        if (pCurve)
        {
            outCurveList.append(pCurve);
        }
    }
}

/**
 * @brief 根据点击位置，获取选中加工的 Curve 列表（从点击位置到末尾）
 * @param ptCur 鼠标点击位置（设备坐标）
 * @param outCurveList 输出：从点击位置开始的所有 Curve 列表
 * @param outStartCurveIndex 输出：起始 Curve 在列表中的索引
 * @param outStartElemIndex 输出：起始 Curve 内部的元素索引
 * @param outStartNodeIndex 输出：起始元素内部的节点索引
 * @param outStartPoint 输出：起始点的坐标
 * @return 成功返回 true，失败返回 false
 */
bool DataOperate::CatchElementForProcess(
    QPoint ptCur,
    QList<Curve*>& outCurveList,
    int* outStartCurveIndex,
    int* outStartElemIndex,
    int* outStartNodeIndex,
    MPoint* outStartPoint)
{
    // 清空输出
    outCurveList.clear();
    if (outStartCurveIndex) *outStartCurveIndex = 0;
    if (outStartElemIndex) *outStartElemIndex = 0;
    if (outStartNodeIndex) *outStartNodeIndex = 0;
    if (outStartPoint) *outStartPoint = MPoint(0, 0);

    // 1. 计算选择矩形
    int tol = 4;
    QPoint ptLeftTop(ptCur.x() - tol, ptCur.y() - tol);
    QPoint ptRightBottom(ptCur.x() + tol, ptCur.y() + tol);

    LOG_INFO(QString("CatchElementForProcess: Device coords: ptCur=(%1,%2), ptLeftTop=(%3,%4), ptRightBottom=(%5,%6)")
        .arg(ptCur.x()).arg(ptCur.y())
        .arg(ptLeftTop.x()).arg(ptLeftTop.y())
        .arg(ptRightBottom.x()).arg(ptRightBottom.y()).toStdString());

    QPoint ptLogicLeftTop = m_source->paint_para->m_transform.inverted().map(ptLeftTop);
    QPoint ptLogicRightBottom = m_source->paint_para->m_transform.inverted().map(ptRightBottom);

    LOG_INFO(QString("CatchElementForProcess: Logic coords: ptLogicLeftTop=(%1,%2), ptLogicRightBottom=(%3,%4)")
        .arg(ptLogicLeftTop.x()).arg(ptLogicLeftTop.y())
        .arg(ptLogicRightBottom.x()).arg(ptLogicRightBottom.y()).toStdString());

    CRectEx rcSel(ptLogicLeftTop, ptLogicRightBottom);

    MPoint ptMouse;
    ptMouse.setX(rcSel.Xmin + (rcSel.Xmax - rcSel.Xmin) / 2);
    ptMouse.setY(rcSel.Ymin + (rcSel.Ymax - rcSel.Ymin) / 2);

    LOG_INFO(QString("CatchElementForProcess: rcSel=(%1,%2,%3,%4), ptMouse=(%5,%6)")
        .arg(rcSel.Xmin).arg(rcSel.Ymin).arg(rcSel.Xmax).arg(rcSel.Ymax)
        .arg(ptMouse.x()).arg(ptMouse.y()).toStdString());

    // 2. 遍历 DrawList，找到被点击的 Draw
    int nLen = m_source->m_DrawList.size();
    for (int drawIdx = 0; drawIdx < nLen; drawIdx++)
    {
        CDraw* pDraw = m_source->m_DrawList[drawIdx];
        if (!pDraw)
        {
            continue;
        }

        // 检查边界
        auto rect = pDraw->CalcRect();
        CRectEx tmpRect;
        if (!rect.IntersectRect(rcSel, tmpRect))
        {
            continue;
        }

        // 3. 展开当前 Draw 为 Curve 列表
        QList<Curve*> allCurvesInDraw;
        FlattenDrawToCurveList(pDraw, allCurvesInDraw);

        if (allCurvesInDraw.isEmpty())
        {
            continue;
        }

        // 4. 遍历所有 Curve，找到距离点击位置最近的点
        double minDistGlobal = 1e10;
        int bestCurveIndex = -1;
        int bestElemIndex = -1;
        int bestNodeIndex = -1;
        MPoint bestPoint;

        for (int curveIdx = 0; curveIdx < allCurvesInDraw.size(); curveIdx++)
        {
            Curve* pCurve = allCurvesInDraw[curveIdx];
            if (!pCurve)
            {
                continue;
            }

            auto elements = pCurve->GetEleList();
            for (int elemIdx = 0; elemIdx < elements.size(); elemIdx++)
            {
                ElementBase* pElem = elements[elemIdx];
                if (!pElem)
                {
                    continue;
                }

                int elemType = pElem->getElementType();

                // 处理多段线
                if (elemType == ELEMENT_POLYLINE)
                {
                    ElementPolyline* pPolyline = (ElementPolyline*)pElem;
                    int ptCount = pPolyline->GetPtListCount();

                    // 策略改变：查找最近的线段，而不是最近的节点
                    // 这样可以在线段上的点击位置开始加工，而不是跳到最近的节点
                    for (int nodeIdx = 0; nodeIdx < ptCount - 1; nodeIdx++)
                    {
                        MPoint pt1 = pPolyline->GetPtListNode(nodeIdx);
                        MPoint pt2 = pPolyline->GetPtListNode(nodeIdx + 1);

                        // 计算点击位置到线段的最短距离和投影点
                        double x1 = pt1.x(), y1 = pt1.y();
                        double x2 = pt2.x(), y2 = pt2.y();
                        double px = ptMouse.x(), py = ptMouse.y();

                        // 向量 (x2-x1, y2-y1) 和 (px-x1, py-y1)
                        double dx = x2 - x1;
                        double dy = y2 - y1;
                        double segLenSq = dx * dx + dy * dy;

                        if (segLenSq < 1e-6) {
                            // 退化为点，跳过
                            continue;
                        }

                        // 计算投影参数 t: proj = pt1 + t * (pt2 - pt1)
                        double t = ((px - x1) * dx + (py - y1) * dy) / segLenSq;

                        // 限制 t 在 [0, 1] 范围内
                        if (t < 0.0) t = 0.0;
                        if (t > 1.0) t = 1.0;

                        // 计算投影点
                        double projX = x1 + t * dx;
                        double projY = y1 + t * dy;

                        // 计算点击位置到投影点的距离
                        double distX = px - projX;
                        double distY = py - projY;
                        double dist = sqrt(distX * distX + distY * distY);

                        if (dist < minDistGlobal)
                        {
                            minDistGlobal = dist;
                            bestCurveIndex = curveIdx;
                            bestElemIndex = elemIdx;
                            // bestNodeIndex 表示线段的起始节点索引
                            // 如果 t 接近 0，说明点击在节点附近，使用节点位置
                            // 如果 t 接近 1，说明点击在下一个节点附近
                            // 否则使用投影位置，但节点索引指向线段起点后的位置
                            if (t < 0.01) {
                                // 非常接近起始节点
                                bestNodeIndex = nodeIdx;
                                bestPoint = pt1;
                                LOG_INFO(QString("  POLYLINE: segment[%1-%2], click near START node, using node[%3]=(%4,%5), dist=%6")
                                    .arg(nodeIdx).arg(nodeIdx + 1).arg(nodeIdx)
                                    .arg(bestPoint.x()).arg(bestPoint.y()).arg(dist).toStdString());
                            }
                            else if (t > 0.99) {
                                // 非常接近结束节点
                                bestNodeIndex = nodeIdx + 1;
                                bestPoint = pt2;
                                LOG_INFO(QString("  POLYLINE: segment[%1-%2], click near END node, using node[%3]=(%4,%5), dist=%6")
                                    .arg(nodeIdx).arg(nodeIdx + 1).arg(nodeIdx + 1)
                                    .arg(bestPoint.x()).arg(bestPoint.y()).arg(dist).toStdString());
                            }
                            else {
                                // 在线段中间，使用投影位置
                                bestNodeIndex = nodeIdx + 1;  // 从下一个节点索引开始，但起点是投影位置
                                bestPoint.setX((int)projX);
                                bestPoint.setY((int)projY);
                                LOG_INFO(QString("  POLYLINE: segment[%1-%2], click ON segment t=%3, using projection=(%4,%5), nextNodeIdx=%6, dist=%7")
                                    .arg(nodeIdx).arg(nodeIdx + 1).arg(t)
                                    .arg(bestPoint.x()).arg(bestPoint.y()).arg(bestNodeIndex).arg(dist).toStdString());
                            }
                        }
                    }

                    // 检查最后一个点（如果是闭合曲线的闭合点）
                    if (ptCount > 0)
                    {
                        MPoint lastPt = pPolyline->GetPtListNode(ptCount - 1);
                        double dx = ptMouse.x() - lastPt.x();
                        double dy = ptMouse.y() - lastPt.y();
                        double dist = sqrt(dx * dx + dy * dy);

                        if (dist < minDistGlobal)
                        {
                            minDistGlobal = dist;
                            bestCurveIndex = curveIdx;
                            bestElemIndex = elemIdx;
                            bestNodeIndex = ptCount - 1;
                            bestPoint = lastPt;
                            LOG_INFO(QString("  POLYLINE: Found closer LAST node[%1]=(%2,%3), dist=%4")
                                .arg(ptCount - 1).arg(lastPt.x()).arg(lastPt.y()).arg(dist).toStdString());
                        }
                    }
                }
                // 处理圆形
                else if (elemType == ELEMENT_CIRCLE)
                {
                    ElementCircle* pCircle = (ElementCircle*)pElem;
                    MPoint center = pCircle->getCenter();
                    int radius = pCircle->getRadius();

                    // 计算鼠标点到圆心的距离
                    double dx = ptMouse.x() - center.x();
                    double dy = ptMouse.y() - center.y();
                    double distToCenter = sqrt(dx * dx + dy * dy);

                    // 计算鼠标点到圆周的距离
                    double distToCircle = fabs(distToCenter - radius);

                    if (distToCircle < minDistGlobal)
                    {
                        minDistGlobal = distToCircle;
                        bestCurveIndex = curveIdx;
                        bestElemIndex = elemIdx;
                        bestNodeIndex = 0;  // 圆形没有节点索引，设为0
                        bestPoint = ptMouse;  // 使用实际点击位置
                    }
                }
                // 处理圆弧
                else if (elemType == ELEMENT_ARC)
                {
                    ElementArc* pArc = (ElementArc*)pElem;
                    MPoint center = pArc->getCenter();
                    int radius = pArc->getRadius();

                    // 计算鼠标点到圆心的距离
                    double dx = ptMouse.x() - center.x();
                    double dy = ptMouse.y() - center.y();
                    double distToCenter = sqrt(dx * dx + dy * dy);

                    // 计算鼠标点到圆弧的距离
                    double distToArc = fabs(distToCenter - radius);

                    // 简单判断：如果距离足够近，就认为点击在圆弧上
                    if (distToArc < minDistGlobal)
                    {
                        minDistGlobal = distToArc;
                        bestCurveIndex = curveIdx;
                        bestElemIndex = elemIdx;
                        bestNodeIndex = 0;  // 圆弧没有节点索引，设为0
                        bestPoint = ptMouse;  // 使用实际点击位置
                    }
                }
            }
        }

        // 5. 如果找到了，返回从该位置开始的所有 Curve
        if (bestCurveIndex >= 0)
        {
            // 将从 bestCurveIndex 开始的所有 Curve 添加到输出列表
            for (int i = bestCurveIndex; i < allCurvesInDraw.size(); i++)
            {
                outCurveList.append(allCurvesInDraw[i]);
            }

            // 添加 DrawList 中后续的所有 Draw
            for (int nextDrawIdx = drawIdx + 1; nextDrawIdx < nLen; nextDrawIdx++)
            {
                CDraw* pNextDraw = m_source->m_DrawList[nextDrawIdx];
                if (pNextDraw)
                {
                    FlattenDrawToCurveList(pNextDraw, outCurveList);
                }
            }

            // 设置输出参数
            if (outStartCurveIndex) *outStartCurveIndex = 0; // 在返回的列表中，起始是第0个
            if (outStartElemIndex) *outStartElemIndex = bestElemIndex;
            if (outStartNodeIndex) *outStartNodeIndex = bestNodeIndex;
            if (outStartPoint) *outStartPoint = bestPoint;

            LOG_INFO(QString("CatchElementForProcess: Found! totalCurves=%1, startElemId=%2, startNodeId=%3, clickPos=(%4,%5), minDist=%6")
                .arg(outCurveList.size()).arg(bestElemIndex).arg(bestNodeIndex)
                .arg(ptMouse.x()).arg(ptMouse.y()).arg(minDistGlobal).toStdString());

            return true;
        }
    }

    LOG_WARNING("CatchElementForProcess: Nothing caught");
    return false;
}
