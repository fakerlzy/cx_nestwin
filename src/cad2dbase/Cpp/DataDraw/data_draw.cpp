#include "data_draw.h"

#include <qmath.h>
#include <qstringlist.h>
#include <qtimer.h>
#include <QTime>
#include <QThread>

#include "DataBasic/ColorInit.h"
#include "DataBasic/BaseGeoUtil.h"
#include "DataBasic/ElementBase.h"
#include "DataBasic/ElementSpline.h"
#include "DataAlgorithm/GeoUtility.h"
#include "DataBasic/global.h"
#include "enhanced_logging.h"

DataDraw::DataDraw(QString id, QString module_id)
{
    _id = id;

    qDebug() << "DataDraw Construct" << _id;
    m_timer = new QTimer();
    connect(m_timer, &QTimer::timeout, this, &DataDraw::update_timer);
}

DataDraw::~DataDraw()
{
    qDebug() << "DataDraw Release" << _id;
    if (m_timer != nullptr) {
        m_timer->stop();
        delete m_timer;
        m_timer = nullptr;
    }
}

void DataDraw::handle_cmd(QString cmd)
{
    QStringList list = cmd.split("##");
    if (list.at(0) == "") {
    }

    return;
}

void DataDraw::init()
{
}

//进行初始幅面的计算（通过缩放平移，将幅面放到正中间）
void DataDraw::init_breadth()
{
    //vlog("初始化幅面");
    if (!m_source) {
        LOG_ERROR("m_source is null in init_breadth");
        return;
    }

    CadPaintPara* paint_para = m_source->paint_para;
    if (!paint_para) {
        LOG_ERROR("paint_para is null");
        return;
    }
    CRectEx rc(0, 0, paint_para->machine_width_um, paint_para->machine_height_um);
    rc.NormalizeRect();
    QPoint ptCen = rc.CenterPoint();
    // 计算比例
    double x_ratio = (_width - 75) / paint_para->machine_width_mm;
    double y_ratio = (_height - 105) / paint_para->machine_height_mm;
    double ratio = x_ratio < y_ratio ? x_ratio : y_ratio;
    // 设置比例
    paint_para->m_scale = ratio / DATA_UNIT;
    paint_para->machine_width_dev = _width;
    paint_para->machine_height_dev = _height;
    paint_para->m_transform.reset();
    paint_para->m_transform.scale(paint_para->m_scale, paint_para->m_scale);
    paint_para->m_pen.setWidthF(1 / paint_para->m_scale);
    qDebug() << "setWidthF" << (1 / paint_para->m_scale);
    // 计算偏移
    double x_offset = (DATA_UNIT / 2) * (_width + 15) / ratio - ptCen.x();
    double y_offset = (DATA_UNIT / 2) * (_height - 15) / ratio - ptCen.y();
    paint_para->m_transform.translate(x_offset, y_offset);

    paint_para->m_mirror = m_source->m_nOrigin;
    // 进行CAD镜像，决定原点位置 0：左上角； 1：右上角； 2：右下角； 3：左下角
    if (paint_para->m_mirror == 1) { // 原点在右上角
        paint_para->m_transform.rotate(180, Qt::YAxis);
        paint_para->m_transform.translate(-paint_para->machine_width_um, 0);
    }
    else if (paint_para->m_mirror == 2) { //原点在右下角
        paint_para->m_transform.rotate(180, Qt::XAxis);
        paint_para->m_transform.rotate(180, Qt::YAxis);
        paint_para->m_transform.translate(-paint_para->machine_width_um, -paint_para->machine_height_um);
    }
    else if (paint_para->m_mirror == 3) { //原点在左下角
        paint_para->m_transform.rotate(180, Qt::XAxis);
        paint_para->m_transform.translate(0, -paint_para->machine_height_um);
    }

    m_source->m_nEnableCreatGridPt = 1;

    return;
}

/** 显示所有cad数据范围
 * @brief DataDraw::init_drawView
 */
void DataDraw::init_drawView() {
    if (!m_source) {
        LOG_ERROR("m_source is null in init_drawView");
        return;
    }

    CadPaintPara* paint_para = m_source->paint_para;
    if (!paint_para) {
        LOG_ERROR("paint_para is null");
        return;
    }

    if (m_source->GetDrawListCount() == 0)
    {
        init_breadth();
        return;
    }
    m_source->CalDrawRect();
    QPoint ptCen = m_source->m_DrawRect.CenterPoint();
    double nPageX = double(m_source->m_DrawRect.Width()) / DATA_UNIT;
    double nPageY = double(m_source->m_DrawRect.Height()) / DATA_UNIT;
    // 计算比例
    double x_ratio = (_width - 75) / nPageX;
    double y_ratio = (_height - 105) / nPageY;//像素与毫米的比例
    double ratio = x_ratio < y_ratio ? x_ratio : y_ratio;
    // 设置比例
    paint_para->m_scale = ratio / DATA_UNIT;
    paint_para->m_transform.reset();
    paint_para->m_transform.scale(paint_para->m_scale, paint_para->m_scale);
    paint_para->m_pen.setWidthF(1 / paint_para->m_scale);

    // 计算偏移
    double x_offset = (DATA_UNIT / 2) * (_width + 15) / ratio - ptCen.x();
    double y_offset = (DATA_UNIT / 2) * (_height - 25) / ratio - ptCen.y();

    // 进行CAD镜像，决定原点位置 0：左上角； 1：右上角； 2：右下角； 3：左下角
    if (paint_para->m_mirror == 0) { // 原点在左上角
        paint_para->m_transform.translate(x_offset, y_offset);
    }
    if (paint_para->m_mirror == 1) { // 原点在右上角
        paint_para->m_transform.translate(-x_offset, y_offset);
        paint_para->m_transform.rotate(180, Qt::YAxis);
        paint_para->m_transform.translate(-_width / paint_para->m_scale, 0);
    }
    else if (paint_para->m_mirror == 2) { //原点在右下角
        paint_para->m_transform.translate(-x_offset, -y_offset);
        paint_para->m_transform.rotate(180, Qt::XAxis);
        paint_para->m_transform.rotate(180, Qt::YAxis);
        paint_para->m_transform.translate(-_width / paint_para->m_scale, -_height / paint_para->m_scale);
    }
    else if (paint_para->m_mirror == 3) { //原点在左下角
        paint_para->m_transform.translate(x_offset, -y_offset);
        paint_para->m_transform.rotate(180, Qt::XAxis);
        paint_para->m_transform.translate(0, -_height / paint_para->m_scale);
    }

    return;
}

/** 将已选择的图形显示到中间
 * @brief DataDraw::init_selectView
 */
void DataDraw::init_selectView() {
    CadPaintPara* paint_para = m_source->paint_para;
    if (m_source->GetSelListCount() == 0) {
        init_drawView();
        return;
    }
    m_source->CalSelectRect();
    QPoint ptCen = m_source->m_SelRect.CenterPoint();
    double nPageX = double(m_source->m_SelRect.Width()) / DATA_UNIT;
    double nPageY = double(m_source->m_SelRect.Height()) / DATA_UNIT;
    // 计算比例
    double x_ratio = (_width - 75) / nPageX;
    double y_ratio = (_height - 105) / nPageY;
    double ratio = x_ratio < y_ratio ? x_ratio : y_ratio;
    // 设置比例
    paint_para->m_scale = ratio / DATA_UNIT;
    paint_para->m_transform.reset();
    paint_para->m_transform.scale(paint_para->m_scale, paint_para->m_scale);
    paint_para->m_pen.setWidthF(1 / paint_para->m_scale);

    // 计算偏移
    double x_offset = (DATA_UNIT / 2) * (_width + 15) / ratio - ptCen.x();
    double y_offset = (DATA_UNIT / 2) * (_height - 25) / ratio - ptCen.y();

    // 进行CAD镜像，决定原点位置 0：左上角； 1：右上角； 2：右下角； 3：左下角
    if (paint_para->m_mirror == 0) { // 原点在左上角
        paint_para->m_transform.translate(x_offset, y_offset);
    }
    if (paint_para->m_mirror == 1) { // 原点在右上角
        paint_para->m_transform.translate(-x_offset, y_offset);
        paint_para->m_transform.rotate(180, Qt::YAxis);
        paint_para->m_transform.translate(-_width / paint_para->m_scale, 0);
    }
    else if (paint_para->m_mirror == 2) { //原点在右下角
        paint_para->m_transform.translate(-x_offset, -y_offset);
        paint_para->m_transform.rotate(180, Qt::XAxis);
        paint_para->m_transform.rotate(180, Qt::YAxis);
        paint_para->m_transform.translate(-_width / paint_para->m_scale, -_height / paint_para->m_scale);
    }
    else if (paint_para->m_mirror == 3) { //原点在左下角
        paint_para->m_transform.translate(x_offset, -y_offset);
        paint_para->m_transform.rotate(180, Qt::XAxis);
        paint_para->m_transform.translate(0, -_height / paint_para->m_scale);
    }

    return;
}

/** 鼠标框选范围 显示到中间
 * @brief DataDraw::init_rectView
 */
void DataDraw::init_rectView() {
    CadPaintPara* paint_para = m_source->paint_para;
    CRectEx rc(m_source->m_rect_x, m_source->m_rect_y, m_source->m_rect_w + m_source->m_rect_x, m_source->m_rect_h + m_source->m_rect_y);
    rc.NormalizeRect();
    QPoint ptCen = rc.CenterPoint();
    double nPageX = double(rc.Width()) / DATA_UNIT;
    double nPageY = double(rc.Height()) / DATA_UNIT;

    // 计算比例
    double x_ratio = (_width - 75) / nPageX;
    double y_ratio = (_height - 105) / nPageY;
    double ratio = x_ratio < y_ratio ? x_ratio : y_ratio;
    // 设置比例
    paint_para->m_scale = ratio / DATA_UNIT;
    paint_para->m_transform.reset();
    paint_para->m_transform.scale(paint_para->m_scale, paint_para->m_scale);
    paint_para->m_pen.setWidthF(1 / paint_para->m_scale);

    // 计算偏移
    double x_offset = (DATA_UNIT / 2) * (_width + 15) / ratio - ptCen.x();
    double y_offset = (DATA_UNIT / 2) * (_height - 25) / ratio - ptCen.y();

    // 进行CAD镜像，决定原点位置 0：左上角； 1：右上角； 2：右下角； 3：左下角
    if (paint_para->m_mirror == 0) { // 原点在左上角
        paint_para->m_transform.translate(x_offset, y_offset);
    }
    if (paint_para->m_mirror == 1) { // 原点在右上角
        paint_para->m_transform.translate(-x_offset, y_offset);
        paint_para->m_transform.rotate(180, Qt::YAxis);
        paint_para->m_transform.translate(-_width / paint_para->m_scale, 0);
    }
    else if (paint_para->m_mirror == 2) { //原点在右下角
        paint_para->m_transform.translate(-x_offset, -y_offset);
        paint_para->m_transform.rotate(180, Qt::XAxis);
        paint_para->m_transform.rotate(180, Qt::YAxis);
        paint_para->m_transform.translate(-_width / paint_para->m_scale, -_height / paint_para->m_scale);
    }
    else if (paint_para->m_mirror == 3) { //原点在左下角
        paint_para->m_transform.translate(x_offset, -y_offset);
        paint_para->m_transform.rotate(180, Qt::XAxis);
        paint_para->m_transform.translate(0, -_height / paint_para->m_scale);
    }

    return;
}

void DataDraw::paint_front(QPainter* painter, CadPaintPara* pPara)
{
}

void DataDraw::paint_after(QPainter* painter, CadPaintPara* pPara)
{
}

/** 交给子类去绘制的函数
 * @brief DataDraw::paint_data
 */
void DataDraw::paint(QPainter* painter)
{
    if (true == ElementBase::GetAlgorithmRunStd()) return;

    int nIndex = 0;
    QTime time;
    time.start();
    // 设置字体
    QFont tFont = QFont("Tahoma", 13);
    CadPaintPara* paint_para = m_source->paint_para;

    paint_front(painter, paint_para);
    // 绘制网板
    paint_ruler(painter);

    painter->setPen(paint_para->m_pen);
    painter->setTransform(paint_para->m_transform);

    // 将所有图元绘制出来
    QPen pen = paint_para->m_pen;
    //int nLen = m_source->GetDrawListCount();
    painter->setFont(tFont);
    pen.setColor(ElementBase::GetClrCadInfo());

    ElementBase::SetCurveNumIndex(0);
    ElementBase::SetPieceNumIndex(0);
    // 绘制数据
    nIndex = 0;
    // 尝试获取锁，如果失败（ReadDataFile正在持有锁）则跳过绘制，避免黑屏
    if (!m_source->source_try_lock("paint")) {//lxz
        return;  // 无法获取锁，直接返回，避免阻塞UI线程//lxz
    }
    for (const auto& pDraw : m_source->GetDrawList_unlock()) {

        if (pDraw == nullptr && m_source->GetDrawListCount() == 0) {
            nIndex++;
            continue;
        }
        QPen tpen = paint_para->m_pen;
        pDraw->SetPaintPara(m_source->paint_para);
        painter->setPen(tpen);
        DrawCurve(painter, pDraw);

        if (paint_para->m_scale > ElementBase::GetScale() && pDraw->m_bVisible == 1) {
            if (ElementBase::GetShowNum() == 1) {
                pDraw->m_nSortIndex = nIndex;
                pDraw->m_strSortIndex = QString("%1").arg(pDraw->m_nSortIndex + 1);
                painter->setPen(pen);
                pDraw->DrawNumber(painter, paint_para, pDraw->m_strSortIndex);
            }
            else if (ElementBase::GetShowPieceNum()) {
                painter->setPen(pen);
                if (pDraw->getDrawType() == DRAWTYPE_PIECE || pDraw->getDrawType() == DRAWTYPE_GROUP || pDraw->getDrawType() == DRAWTYPE_LAYER) {
                    pDraw->DrawNumber(painter, paint_para, "");
                }
                else if (pDraw->getDrawType() == DRAWTYPE_TEXT) {//单独字体，按照群组同样方式处理零件序号
                    pDraw->DrawNumber(painter, paint_para, "");
                }
                else {
                    int nPieceNumIndex = ElementBase::GetPieceNumIndex();
                    nPieceNumIndex++;
                    ElementBase::SetPieceNumIndex(nPieceNumIndex);
                    QString strNum = QString("%1").arg(nPieceNumIndex);
                    pDraw->DrawNumber(painter, paint_para, strNum);
                }
            }
            else if (ElementBase::GetShowCurveNum() == 1) {
                painter->setPen(pen);
                pDraw->DrawNumber(painter, paint_para, "");
            }
        }

        if (GluePoint::GetSimulateState() == 1) {
            pDraw->DrawGluePoint(painter, paint_para);
        }
        if (ElementBase::GetShowEquidisPoint() == 1) {
            pDraw->DrawEquidisPoint(painter, paint_para);
        }
        nIndex++;
    }
    m_source->source_unlock("paint");
    //nLen = m_source->GetSortListCount();
    ElementBase::SetCurveNumIndex_sort(0);
    ElementBase::SetPieceNumIndex_sort(0);
    nIndex = 0;
    // 尝试获取锁，如果失败（ReadDataFile正在持有锁）则跳过绘制，避免黑屏
    if (!m_source->source_try_lock("paint")) {
        return;  // 无法获取锁，直接返回，避免阻塞UI线程
    }
    for (const auto& pDraw : m_source->GetSortList_unlock()) {
        if (pDraw == nullptr && m_source->GetSortListCount() == 0) {
            nIndex++;
            continue;
        }
        QPen tpen = paint_para->m_pen;
        tpen.setStyle(Qt::DashLine);
        pDraw->SetPaintPara(m_source->paint_para);
        painter->setPen(tpen);
        DrawCurve(painter, pDraw);
        if (paint_para->m_scale > ElementBase::GetScale() && pDraw->m_bVisible == 1) {
            if (ElementBase::GetShowNum() == 1) {
                pDraw->m_nSortIndex = nIndex;
                pDraw->m_strSortIndex = QString("%1").arg(pDraw->m_nSortIndex + 1);
                painter->setPen(pen);
                pDraw->DrawNumber_sort(painter, paint_para, pDraw->m_strSortIndex);
            }
            else if (ElementBase::GetShowPieceNum()) {
                painter->setPen(pen);
                if (pDraw->getDrawType() == DRAWTYPE_PIECE || pDraw->getDrawType() == DRAWTYPE_GROUP || pDraw->getDrawType() == DRAWTYPE_LAYER) {
                    pDraw->DrawNumber_sort(painter, paint_para, "");
                }
                else if (pDraw->getDrawType() == DRAWTYPE_TEXT) {//单独字体，按照群组同样方式处理零件序号
                    pDraw->DrawNumber_sort(painter, paint_para, "");
                }
                else {
                    int nPieceNumIndex_sort = ElementBase::GetPieceNumIndex_sort();
                    nPieceNumIndex_sort++;
                    ElementBase::SetPieceNumIndex_sort(nPieceNumIndex_sort);
                    QString strNum = QString("%1").arg(nPieceNumIndex_sort);
                    QPen pen1 = painter->pen();
                    pen1.setColor(QColor("red"));
                    painter->setPen(pen1);
                    pDraw->DrawNumber_sort(painter, paint_para, strNum);
                }
            }
            else if (ElementBase::GetShowCurveNum() == 1) {
                QPen pen1 = painter->pen();
                pen1.setColor(QColor("red"));
                painter->setPen(pen1);
                pDraw->DrawNumber_sort(painter, paint_para, "");
            }
        }

        if (GluePoint::GetSimulateState() == 1) {
            pDraw->DrawGluePoint(painter, paint_para);
        }
        if (ElementBase::GetShowEquidisPoint() == 1) {
            pDraw->DrawEquidisPoint(painter, paint_para);
        }
        nIndex++;
    }
    m_source->source_unlock("paint");

    DrawSelCurveRect(painter);

    paint_append(painter);

    paint_cross(painter, m_source->paint_para);
    //    DrawMeasureCurve(painter);

    //qDebug() << "paint刷新耗时" << time.elapsed() << "毫秒";
    paint_after(painter, paint_para);
    //m_source->source_unlock();
}

/** 绘制辅助图像
 * @brief DataDraw::paint_append
 * @param painter
 */
void DataDraw::paint_append(QPainter* painter) {
    // 设置画刷和矩阵
    CadPaintPara* paint_para = m_source->paint_para;
    painter->setPen(paint_para->m_pen);
    painter->setTransform(paint_para->m_transform);
    // 设置字体
    QFont tFont = QFont("Tahoma", 16);//
    painter->setFont(tFont);

    // 绘制临时虚线选中框
    DrawSelectRect(painter);
    // 绘制临时显示图形，比如挪动图形、绘制图形的示意图
    DrawTempCurve(painter);

    // 当图形被选中时，绘制选中的外框图标
    DrawSelCurveRect(painter);

    //绘制辅助显示图标
    DrawAssistImage(painter);

    DrawMousePos(painter, paint_para);
    return;
}

void DataDraw::paint_cross(QPainter* painter, CadPaintPara* pPara)
{
    QColor rect_color = painter->pen().color();     //让 painter 用新的画笔来绘制
    int    rect_width = painter->pen().width() * 4;

    //    QPainterPath path;
    int nLen = m_source->m_CrossPointList.count();
    QBrush brush = pPara->m_brush;
    brush.setStyle(Qt::SolidPattern);
    brush.setColor("red");
    for (int i = 0; i < nLen; i++) {
        MPoint pt = m_source->m_CrossPointList[i];
        painter->fillRect(ElementBase::PointToRect(pt.toPoint(), rect_width), brush);
        //        path.addEllipse(ElementBase::PointToRect(pt, rect_width));
    }
    //    painter->setBrush(brush);
    //    painter->drawPath(path);

    brush.setColor(QColor("#00000000"));
    painter->setBrush(brush);

    return;
}

void DataDraw::paint_ruler(QPainter* painter)
{
    CadPaintPara* paint_para = m_source->paint_para;
    // 获取网版幅面的标志点（并将数据坐标转为屏幕显示坐标）
    QPoint ptLeftTop(0, 0);
    QPoint ptRightBottom(paint_para->machine_width_um, paint_para->machine_height_um);
    ptLeftTop = paint_para->m_transform.map(ptLeftTop);
    ptRightBottom = paint_para->m_transform.map(ptRightBottom);//逻辑单位转设备单位

    int nZeroX = ptLeftTop.x();
    int nZeroY = ptLeftTop.y();
    double nPageX = ptRightBottom.x();
    double nPageY = ptRightBottom.y();

    // 绘制幅面的框
    QPen pen;
    pen.setWidth(2);
    pen.setColor(ElementBase::GetClrRulerText());
    painter->setPen(pen);
    int nMinX = nZeroX < nPageX ? nZeroX : nPageX;
    int nMinY = nZeroY < nPageY ? nZeroY : nPageY;
    QRect breadth_rect(nMinX, nMinY, qAbs(int(nPageX - nZeroX)), qAbs(int(nPageY - nZeroY)));
    painter->fillRect(0, 0, int(_width), int(_height), ElementBase::GetClrCadBkFram());//cad外边界底色
    painter->fillRect(breadth_rect, ElementBase::GetClrCadBk());

    nZeroX += 2; nZeroY += 2; nPageX -= 2; nPageY -= 2;
    // 设置刻度尺从多少像素开始绘制
    int nRulerWidth = 24;
    // 添加刻度尺的背景色

    if (m_source->m_nHideRuler == 0) {
        //    painter->fillRect(0,0,_width,nRulerWidth, QColor("#e4e5e7"));
        //    painter->fillRect(0,0,nRulerWidth,_height, QColor("#e4e5e7"));
        painter->fillRect(0, 0, _width + 1, nRulerWidth + 1, ElementBase::GetClrRulerBkFram());
        painter->fillRect(0, 0, nRulerWidth + 1, _height + 1, ElementBase::GetClrRulerBkFram());
        painter->fillRect(0, 0, _width, nRulerWidth, ElementBase::GetClrRulerBk());
        painter->fillRect(0, 0, nRulerWidth, _height, ElementBase::GetClrRulerBk());
    }
    else {
        nRulerWidth = 0;
    }

    // 计算间距
    int exp = QString::number(50 / paint_para->m_scale, 'e', 0).split("e").at(1).toInt(); //修改里面的50，可以修改最小间距
    double seg = qPow(10, exp);
    double seg5 = seg * 5;
    double seg10 = seg * 10;
    // 设置画笔
    pen.setWidth(1);
    QPen pen2;
    pen2.setColor(ElementBase::GetClrCadGrid());
    pen2.setStyle(Qt::DashLine);
    painter->setPen(pen);

    QPointF ptX1, ptX2, ptY1, ptY2;
    // 处理X轴坐标尺
    if (paint_para->m_mirror == 0 || paint_para->m_mirror == 3) {
        ptX1 = paint_para->m_transform.inverted().map(QPointF(nRulerWidth, 0));
        ptX2 = paint_para->m_transform.inverted().map(QPointF(_width, 0));
    }
    else {
        ptX2 = paint_para->m_transform.inverted().map(QPointF(nRulerWidth, 0));
        ptX1 = paint_para->m_transform.inverted().map(QPointF(_width, 0));
        int tt = nZeroX;
        nZeroX = nPageX;
        nPageX = tt;
    }
    double x1 = seg + int(ptX1.x() / seg) * seg; //数据坐标
    double x2 = ptX2.x();
    double x = x1;
    int nXnum = (x2 - x) / seg;
    while (x <= x2) {
        ptX1 = paint_para->m_transform.map(QPointF(x, 0)); //把图形桌面转化为显示坐标
        int xz = ptX1.x();
        if (qAbs(x / seg5 - int(x / seg5)) < 0.1) {
            // 绘制整形网格线
            if (m_source->m_nShowGrid != 2) {
                if ((nZeroX + 5) < xz && xz < (nPageX - 5) && m_source->m_nShowGrid == 1) {
                    painter->setPen(pen2);
                    painter->drawLine(xz, nZeroY, xz, nPageY);
                }
                else if (m_source->m_nShowGrid == 0) {
                    painter->setPen(pen2);
                    painter->drawLine(xz, nRulerWidth + 1, xz, _height);
                }
            }

            if (qAbs(x / seg10 - int(x / seg10)) < 0.05) {
                if (m_source->m_nHideRuler == 0) {
                    //绘制文字
                    painter->setPen(pen);
                    painter->drawText(xz + 2, 16, QString("%1").arg(x / DATA_UNIT));
                    //绘制长线条
                    painter->drawLine(xz, 0, xz, nRulerWidth);
                }
            }
            else {
                if (m_source->m_nHideRuler == 0) {
                    //绘制中线条
                    painter->setPen(pen);
                    painter->drawLine(xz, 12, xz, 25);
                }
            }
        }
        else {
            if (m_source->m_nHideRuler == 0) {
                //绘制短线条
                painter->setPen(pen);
                painter->drawLine(xz, 18, xz, nRulerWidth);
            }
        }
        //刷新数据
        x += seg;
    }

    painter->save();
    //处理Y轴坐标尺
    QTransform tf;
    tf.rotate(-90);
    painter->setTransform(tf);
    if (paint_para->m_mirror == 0 || paint_para->m_mirror == 1) {
        ptY1 = paint_para->m_transform.inverted().map(QPoint(0, nRulerWidth));
        ptY2 = paint_para->m_transform.inverted().map(QPoint(0, _height));
    }
    else {
        ptY2 = paint_para->m_transform.inverted().map(QPoint(0, nRulerWidth));
        ptY1 = paint_para->m_transform.inverted().map(QPoint(0, _height));

        int tt = nZeroY;
        nZeroY = nPageY;
        nPageY = tt;
    }
    double y1 = seg + int(ptY1.y() / seg) * seg; //数据坐标
    double y2 = ptY2.y();
    double y = y1;
    int nYnum = (y2 - y) / seg;

    while (y <= y2) {
        ptY1 = paint_para->m_transform.map(QPointF(0, y));
        int yz = -ptY1.y();
        if (qAbs(y / seg5 - int(y / seg5)) < 0.1) {
            //绘制网格线
            if (m_source->m_nShowGrid != 2) {
                if (nZeroY < -yz && -yz < nPageY && m_source->m_nShowGrid == 1) {
                    painter->setPen(pen2);
                    painter->drawLine(yz, nZeroX + 5, yz, nPageX - 5);
                }
                else if (m_source->m_nShowGrid == 0) {
                    painter->setPen(pen2);
                    painter->drawLine(yz, nRulerWidth + 1, yz, _width);
                }
            }
            if (qAbs(y / seg10 - int(y / seg10)) < 0.05) {
                if (m_source->m_nHideRuler == 0) {
                    painter->setPen(pen);
                    //绘制文字
                    painter->drawText(yz + 2, 16, QString("%1").arg(y / DATA_UNIT));
                    //绘制长线条
                    painter->drawLine(yz, 0, yz, nRulerWidth);
                }
            }
            else {
                if (m_source->m_nHideRuler == 0) {
                    painter->setPen(pen);
                    //绘制长线条
                    painter->drawLine(yz, 12, yz, 25);
                }
            }
        }
        else {
            if (m_source->m_nHideRuler == 0) {
                painter->setPen(pen);
                //绘制短线条
                painter->drawLine(yz, 18, yz, nRulerWidth);
            }
        }
        //刷新数据
        y += seg;
    }

    if (m_source->m_nEnableCreatGridPt == 1 && m_source->m_nEnableCatchGridPt == 1) {
        int nIndex = 0;
        // 尝试获取锁，如果失败（ReadDataFile正在持有锁）则跳过网格点创建
        if (m_source->source_try_lock("paint_ruler")) {
            m_source->m_ptGrid.resize((nXnum + 1) * (nYnum + 1));
            x = x1;
            while (x <= x2) {
                y = y1;
                while (y <= y2) {
                    m_source->m_ptGrid[nIndex] = MPoint(x, y);
                    nIndex++;
                    y += seg;
                }
                x += seg;
            }
            m_source->source_unlock("paint_ruler");//lxz
            m_source->m_nEnableCreatGridPt = 0;
        }
    }

    painter->restore();
    //绘制工作幅面外框
    pen.setWidth(2);
    pen.setColor(ElementBase::GetClrCadWorkFrame());
    painter->setPen(pen);
    painter->drawRect(breadth_rect);
}

void DataDraw::DrawCurve(QPainter* painter, CDraw* pDraw, unsigned char groupType)
{
    if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
        CGroup* pGroup = (CGroup*)pDraw;
        groupType = pGroup->getGroupType();

        int nLen = pGroup->m_GroupList.count();
        if (nLen != 0) {
            pGroup->setLayer(pGroup->m_GroupList[0]->getLayer());
        }

        foreach(auto tDraw, pGroup->m_GroupList) {
            DrawCurve(painter, tDraw, groupType);
        }
    }
    else if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
        CPiece* pPiece = (CPiece*)pDraw;
        CadPaintPara* paint_para = m_source->paint_para;
        pPiece->Draw(painter, paint_para);
    }
    else {
        int nLayer = pDraw->getLayer();
        int nShow = 0;
        CadPaintPara* paint_para = m_source->paint_para;
        //pDraw->Draw(painter, paint_para);

        foreach(auto tNode, m_source->m_pLayerInfo->m_LayerList) {
            if (nLayer == tNode->m_nLayer) {
                nShow = tNode->m_nVisible;
                pDraw->m_bVisible = nShow;
                break;
            }
        }

        if (nShow == 1) {
            if (ElementBase::GetShowRect() == 1) {
                QPen pen = paint_para->m_pen;
                pen.setColor(pDraw->getColor());
                pen.setWidthF(1 / paint_para->m_scale);
                pen.setStyle(Qt::DotLine);
                painter->setPen(pen);
                QRect rc(pDraw->m_DrawRect.Xmin, pDraw->m_DrawRect.Ymin, pDraw->m_DrawRect.Width(), pDraw->m_DrawRect.Height());
                painter->drawRect(rc);
            }
            if (ElementBase::GetShowNoClose() == 1)
            {
                // don't show fly cut shape as unclosed (red)
                if (groupType == GT_NONE && pDraw->IsClosed(0.001) == false) {
                    pDraw->SetDrawPen(ElementBase::GetClrUnCloseBorder().name(), pDraw->getLayer());
                }
                else {
                    pDraw->SetDrawPen(ElementBase::get_cad_color()->GetCadColor(pDraw->getLayer()).name(), pDraw->getLayer());
                }
            }
            else {
                if (pDraw->getColor() != ElementBase::get_cad_color()->GetCadColor(pDraw->getLayer())) {
                    pDraw->SetDrawPen(ElementBase::get_cad_color()->GetCadColor(pDraw->getLayer()).name(), pDraw->getLayer());
                }
            }
            pDraw->Draw(painter, paint_para);
        }
    }

    return;
}

void DataDraw::paint_clipdata(QPainter* painter)
{
    // 绘制网板
    //paint_ruler(painter);

    CadPaintPara* paint_para = m_source->paint_para;
    painter->setPen(paint_para->m_pen);
    painter->setTransform(paint_para->m_transform);
    // 绘制数据

    int nLen = DataSource::GetClipListCount();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = DataSource::GetClipNode(i);
        pDraw->Draw(painter, m_source->paint_para);
    }
    return;
}

void DataDraw::paint_seldata(QPainter* painter)
{
    // 绘制网板
    //paint_ruler(painter);

    CadPaintPara* paint_para = m_source->paint_para;
    painter->setPen(paint_para->m_pen);
    painter->setTransform(paint_para->m_transform);
    // 绘制数据
    foreach(CDraw * cdraw, m_source->m_SelList) {
        cdraw->Draw(painter, m_source->paint_para);
    }

    return;
}

/** 绘制被选图形边框
 * @brief CadMgr2D::DrawSelCurveRect
 * @param painter
 */
void DataDraw::DrawSelCurveRect(QPainter* painter)
{
    if (m_source->m_nEnableSelCurveIcon == 0) {
        return;
    }
    if (m_source->m_SelList.isEmpty() == true)
    {
        return;
    }
    CadPaintPara* paint_para = m_source->paint_para;

    int w = 12 / paint_para->m_scale;
    //int w2 = 4;
    QPoint pt;
    QRect DragRect[9];
    //也可以让 painter 用心的矩阵来绘制
    //    QBrush brush = paint_para->m_brush;
    //    brush.setColor(Qt::black);
    //    brush.setStyle(Qt::SolidPattern);

    //    painter->save();               //如果需要改变painter的画笔，或矩阵，先调用下save()，下面再改画笔或矩阵
    //    painter->setBrush(brush);

    int width = m_source->m_SelRect.Width();
    int height = m_source->m_SelRect.Height();

    QPoint ptLeftTop(m_source->m_SelRect.Xmin, m_source->m_SelRect.Ymin);
    QPoint ptRightBottom(m_source->m_SelRect.Xmax, m_source->m_SelRect.Ymax);
    QPoint ptDevLeftTop = paint_para->m_transform.map(ptLeftTop);
    QPoint ptDevRightBottom = paint_para->m_transform.map(ptRightBottom);
    CRectEx rcSel(ptLeftTop, ptRightBottom);
    CRectEx rcSelDev(ptDevLeftTop, ptDevRightBottom);
    if (rcSelDev.Width() < 20 && rcSelDev.Height() < 20) {
        return;
    }
    QPen fram_pen = m_source->paint_para->m_pen;  //先将CAD控件里面的pen复制过来

    fram_pen.setStyle(Qt::DashDotDotLine); //改变画笔的形状：点画线、虚线、实线等等
    fram_pen.setColor(ElementBase::GetClrCadWorkFrame());         //设置画笔的颜色
    fram_pen.setWidthF(fram_pen.widthF() * 2); //设置画笔的宽度 pen.widthF() 可以实现在任意缩放下宽度为1像素，*2就是两倍

    painter->save();               //如果需要改变painter的画笔，或矩阵，先调用下save()，下面再改画笔或矩阵

    painter->setPen(fram_pen);          //让 painter 用新的画笔来绘制
    //也可以让 painter 用心的矩阵来绘制

    painter->drawRect(rcSel.Xmin, rcSel.Ymin, rcSel.Width(), rcSel.Height()); //这时 painter 就可以基于新画笔，新矩阵来绘图了

    painter->restore();            //调用 restore(), painter就会自动恢复成之前的画笔和矩阵

    //画刷与画笔定义需要写成QT代码#############################################################################################
    QPen pen = paint_para->m_pen;  //先将CAD控件里面的pen复制过来

    painter->save();

    pen.setStyle(Qt::SolidLine); //改变画笔的形状：点画线、虚线、实线等等
    pen.setColor(Qt::black);         //设置画笔的颜色
    pen.setWidth(5 / paint_para->m_scale);
    painter->setPen(pen);          //让 painter 用新的画笔来绘制

    if (m_ViewType == VIEWTYPE_SEL)
    {
        if (true)///////画选中状态方框
        {
            if ((width > 0) || (height > 0))
            {
                for (int i = 0; i < 9; i++)
                {
                    if (true)
                    {
                        QPoint DragPoint = m_source->m_SelRect.GetDragPoint(i, 10 / paint_para->m_scale);
                        //逻辑坐标转换为设备坐标
                        //                        QPoint pt = paint_para->m_transform.map(DragPoint);
                        QPoint pt = DragPoint;
                        QPoint lt;
                        QPoint rb;
                        switch (i)
                        {
                        case 0: {
                            lt = QPoint(pt.x() - w, pt.y() - w);
                            rb = QPoint(pt.x() + w, pt.y() + w);
                            DragRect[i] = QRect(lt, rb);
                            m_source->m_SelPtPicture[i] = CRectEx(lt, rb);

                            break;
                        }
                        case 1:
                            lt = QPoint(pt.x() - w, pt.y() - w);
                            rb = QPoint(pt.x() + w, pt.y() + w);
                            DragRect[i] = QRect(lt, rb);
                            m_source->m_SelPtPicture[i] = CRectEx(lt, rb);
                            break;
                        case 2:
                            lt = QPoint(pt.x() - w, pt.y() - w);
                            rb = QPoint(pt.x() + w, pt.y() + w);
                            DragRect[i] = QRect(lt, rb);
                            m_source->m_SelPtPicture[i] = CRectEx(lt, rb);
                            break;
                        case 3:
                            lt = QPoint(pt.x() - w, pt.y() - w);
                            rb = QPoint(pt.x() + w, pt.y() + w);
                            DragRect[i] = QRect(lt, rb);
                            m_source->m_SelPtPicture[i] = CRectEx(lt, rb);
                            break;
                        case 4:
                            lt = QPoint(pt.x() - w, pt.y() - w);
                            rb = QPoint(pt.x() + w, pt.y() + w);
                            DragRect[i] = QRect(lt, rb);
                            m_source->m_SelPtPicture[i] = CRectEx(lt, rb);
                            break;
                        case 5:
                            lt = QPoint(pt.x() - w, pt.y() - w);
                            rb = QPoint(pt.x() + w, pt.y() + w);
                            DragRect[i] = QRect(lt, rb);
                            m_source->m_SelPtPicture[i] = CRectEx(lt, rb);
                            break;
                        case 6:
                            lt = QPoint(pt.x() - w, pt.y() - w);
                            rb = QPoint(pt.x() + w, pt.y() + w);
                            DragRect[i] = QRect(lt, rb);
                            m_source->m_SelPtPicture[i] = CRectEx(lt, rb);
                            break;
                        case 7:
                            lt = QPoint(pt.x() - w, pt.y() - w);
                            rb = QPoint(pt.x() + w, pt.y() + w);
                            DragRect[i] = QRect(lt, rb);
                            m_source->m_SelPtPicture[i] = CRectEx(lt, rb);
                            break;
                        case 8:
                            lt = QPoint(pt.x() - w, pt.y() - w);
                            rb = QPoint(pt.x() + w, pt.y() + w);
                            DragRect[i] = QRect(lt, rb);
                            m_source->m_SelPtPicture[i] = CRectEx(lt, rb);
                            break;
                        default:break;
                        }

                        //画实心方框需要写成QT版本代码#############################################################################
                        if (/*((width > 0) && (height > 0)) && */(rcSel.Height() > MIN_OPERATE_ICON && rcSel.Width() > MIN_OPERATE_ICON))
                        {
                            //pMemDC->Rectangle(DragRect[i]);//画实心方框
                            //painter->drawRect(DragRect[i]); //
                            if (i == 4)
                            {
                                if (m_source->m_nDefaultColorType == 0) {
                                    painter->drawPixmap(DragRect[i], QPixmap(":/Image/cad/black_bk/s_lock.png"));
                                }
                                else if (m_source->m_nDefaultColorType == 1) {
                                    painter->drawPixmap(DragRect[i], QPixmap(":/Image/cad/white_bk/s_lock.png"));
                                }
                            }
                            else if (i == 2)
                            {
                                if (m_source->m_nDefaultColorType == 0) {
                                    painter->drawPixmap(DragRect[i], QPixmap(":/Image/cad/black_bk/s_scale.png"));
                                }
                                else if (m_source->m_nDefaultColorType == 1) {
                                    painter->drawPixmap(DragRect[i], QPixmap(":/Image/cad/white_bk/s_scale.png"));
                                }
                            }
                            else if (i == 0) {
                                if (m_source->m_SelList.size() == 1 && (m_source->m_SelList[0]->getDrawType() == DRAWTYPE_GROUP || m_source->m_SelList[0]->getDrawType() == DRAWTYPE_PIECE))
                                {
                                    if (m_source->m_nDefaultColorType == 0) {
                                        painter->drawPixmap(DragRect[i], QPixmap(":/Image/cad/black_bk/s_ungroup.png"));
                                    }
                                    else if (m_source->m_nDefaultColorType == 1) {
                                        painter->drawPixmap(DragRect[i], QPixmap(":/Image/cad/white_bk/s_ungroup.png"));
                                    }
                                }
                                else
                                {
                                    if (m_source->m_nDefaultColorType == 0) {
                                        painter->drawPixmap(DragRect[i], QPixmap(":/Image/cad/black_bk/s_group.png"));
                                    }
                                    else if (m_source->m_nDefaultColorType == 1) {
                                        painter->drawPixmap(DragRect[i], QPixmap(":/Image/cad/white_bk/s_group.png"));
                                    }
                                }
                            }
                            else if (i == 6) {
                                if (m_source->m_nDefaultColorType == 0) {
                                    painter->drawPixmap(DragRect[i], QPixmap(":/Image/cad/black_bk/s_delete.png"));
                                }
                                else if (m_source->m_nDefaultColorType == 1) {
                                    painter->drawPixmap(DragRect[i], QPixmap(":/Image/cad/white_bk/s_delete.png"));
                                }
                            }
                            else if (i == 8) {
                                if (m_source->m_nDefaultColorType == 0) {
                                    painter->drawPixmap(DragRect[i], QPixmap(":/Image/cad/black_bk/s_rotate.png"));
                                }
                                else if (m_source->m_nDefaultColorType == 1) {
                                    painter->drawPixmap(DragRect[i], QPixmap(":/Image/cad/white_bk/s_rotate.png"));
                                }
                            }
                        }
                        else if (0 == width)//选中物体是横向或纵向的直线
                        {
                            if ((1 == i) || (7 == i))
                            {
                                //                                painter->drawRect(DragRect[i]); //
                            }
                        }
                        else if (0 == height)
                        {
                            if ((3 == i) || (5 == i))
                            {
                                //                                painter->drawRect(DragRect[i]); //
                            }
                        }
                    }
                }
            }
        }
    }

    //画选中的图中心图标##############################################################################################
    /*
        SDPoint DragPoint = m_SelRect.GetDragPoint(4);
        pt = CPoint((LONG)(DragPoint.x*UNIT), (LONG)(DragPoint.y*UNIT));
        pDC->LPtoDP(&pt);

        DragRect[4] = CRect(pt, pt);
        DragRect[4].InflateRect(w2, w2);

        CPen m_pen;
        m_pen.CreatePen(PS_SOLID, 2, RGB(255, 0, 255));

        CPen *pOldPen = pMemDC->SelectObject(&m_pen);

        pMemDC->MoveTo(DragRect[4].left, DragRect[4].top);
        pMemDC->LineTo(DragRect[4].right, DragRect[4].bottom);
        pMemDC->MoveTo(DragRect[4].right, DragRect[4].top);
        pMemDC->LineTo(DragRect[4].left, DragRect[4].bottom);

        pMemDC->SelectObject(pOldPen);
        m_pen.DeleteObject();
    */

    painter->restore();            //调用 restore(), painter就会自动恢复成之前的画笔和矩阵

    return;
}

/** 绘制CAD上面辅助图标
 * @brief CadMgr2D::DrawAssistImage
 * @param painter
 */
void DataDraw::DrawAssistImage(QPainter* painter) {
    int w = int(50 / m_source->paint_para->m_scale);
    int w2 = int(12 / m_source->paint_para->m_scale);
    QRect rcOrigin;
    QRect rcCurPos;
    QRect rcLocation;//定位点
    QRect rcStopPos;//停靠点

    QPoint ptLogOri;
    QPoint ptDevOri;
    if (m_source->m_nOrigin == 1) {
        ptDevOri = QPoint(m_source->paint_para->machine_width_dev - 40, 60);
    }
    else if (m_source->m_nOrigin == 0) {
        ptDevOri = QPoint(60, 60);
    }
    else if (m_source->m_nOrigin == 2) {
        ptDevOri = QPoint(m_source->paint_para->machine_width_dev - 40, m_source->paint_para->machine_height_dev - 60);
    }
    else if (m_source->m_nOrigin == 3) {
        ptDevOri = QPoint(60, m_source->paint_para->machine_height_dev - 50);
    }
    ptLogOri = m_source->paint_para->m_transform.inverted().map(ptDevOri);
    QPoint pt = ptLogOri;//QPoint(0,0);
    QPoint lt;
    QPoint rb;
    lt = QPoint(pt.x() - w, pt.y() - w);
    rb = QPoint(pt.x() + w, pt.y() + w);
    rcOrigin = QRect(lt, rb);
    QString str;
    str.setNum(m_source->m_nOrigin);
    str = "origin" + str + ".png";
    if (m_source->m_nCursorType == 0) {
        str = ":/Image/cad/black_bk/" + str;
    }
    else if (m_source->m_nCursorType == 1) {
        str = ":/Image/cad/white_bk/" + str;
    }

    //    qDebug()<<"str1"<<str;
    painter->drawPixmap(rcOrigin, QPixmap(str));

    lt = QPoint(m_ptCurCoorPos[0].x() - w, m_ptCurCoorPos[0].y() - w);
    rb = QPoint(m_ptCurCoorPos[0].x() + w, m_ptCurCoorPos[0].y() + w);
    rcCurPos = QRect(lt, rb);
    str.setNum(0);
    str = "laserpos" + str + ".png";
    str = ":/Image/cad/" + str;
    //    qDebug()<<"str2"<<str;
    painter->drawPixmap(rcCurPos, QPixmap(":/Image/cad/laserpos1.png"));

    double dOffset = 0.6;
    //绘制定位图标
    lt = QPoint(m_ptLocation.x() - w2 * dOffset, m_ptLocation.y() - w2 * dOffset);
    rb = QPoint(m_ptLocation.x() + w2 * dOffset, m_ptLocation.y() + w2 * dOffset);
    rcLocation = QRect(lt, rb);
    if (m_source->m_nCursorType == 0) {
        painter->drawPixmap(rcLocation, QPixmap(":/Image/cad/black_bk/location_at.png"));
    }
    else if (m_source->m_nCursorType == 1) {
        painter->drawPixmap(rcLocation, QPixmap(":/Image/cad/white_bk/location_at.png"));
    }

    //绘制停靠点图标
    lt = QPoint(m_ptStopPos.x() - w2 * dOffset, m_ptStopPos.y() - w2 * dOffset);
    rb = QPoint(m_ptStopPos.x() + w2 * dOffset, m_ptStopPos.y() + w2 * dOffset);
    rcStopPos = QRect(lt, rb);
    if (m_source->m_nCursorType == 0) {
        painter->drawPixmap(rcStopPos, QPixmap(":/Image/cad/black_bk/stop_at.png"));
    }
    else if (m_source->m_nCursorType == 1) {
        painter->drawPixmap(rcStopPos, QPixmap(":/Image/cad/white_bk/stop_at.png"));
    }

    return;
}

/** 绘制鼠标选择模式下框选动作的虚线的矩形框
 * @brief CadMgr2D::DrawSelectRect
 * @param painter
 */
void DataDraw::DrawSelectRect(QPainter* painter) {
    //正常框选cad图形
    if (m_ViewType == VIEWTYPE_SEL && m_ViewSubType == "SelNull" && isDrawSelectRect == true) {
        QPen pen = m_source->paint_para->m_pen;  //先将CAD控件里面的pen复制过来

        pen.setStyle(Qt::DashDotLine); //改变画笔的形状：点画线、虚线、实线等等
        pen.setColor(ElementBase::GetClrCadWorkFrame());         //设置画笔的颜色
        pen.setWidthF(pen.widthF() * 2); //设置画笔的宽度 pen.widthF() 可以实现在任意缩放下宽度为1像素，*2就是两倍

        painter->save();               //如果需要改变painter的画笔，或矩阵，先调用下save()，下面再改画笔或矩阵

        painter->setPen(pen);          //让 painter 用新的画笔来绘制
        //也可以让 painter 用心的矩阵来绘制

        painter->drawRect(m_source->m_rect_x, m_source->m_rect_y, m_source->m_rect_w, m_source->m_rect_h); //这时 painter 就可以基于新画笔，新矩阵来绘图了

        painter->restore();            //调用 restore(), painter就会自动恢复成之前的画笔和矩阵
    }
    //框选CAD放大范围
    else if (m_ViewType == VIEWTYPE_SEL && m_ViewSubType == "Viewrect" && isDrawSelectRect == true) {
        QPen pen = m_source->paint_para->m_pen;  //先将CAD控件里面的pen复制过来

        pen.setStyle(Qt::DashDotLine); //改变画笔的形状：点画线、虚线、实线等等
        pen.setColor(ElementBase::get_cad_color()->GetCadColor(9));         //设置画笔的颜色
        pen.setWidthF(pen.widthF() * 2); //设置画笔的宽度 pen.widthF() 可以实现在任意缩放下宽度为1像素，*2就是两倍

        painter->save();               //如果需要改变painter的画笔，或矩阵，先调用下save()，下面再改画笔或矩阵

        painter->setPen(pen);          //让 painter 用新的画笔来绘制
        //也可以让 painter 用心的矩阵来绘制

        painter->drawRect(m_source->m_rect_x, m_source->m_rect_y, m_source->m_rect_w, m_source->m_rect_h); //这时 painter 就可以基于新画笔，新矩阵来绘图了

        painter->restore();            //调用 restore(), painter就会自动恢复成之前的画笔和矩阵
    }
    else if (m_ViewType == VIEWTYPE_VISION && m_ViewSubType == "SelNull" && isDrawSelectRect == true) {
        QPen pen = m_source->paint_para->m_pen;  //先将CAD控件里面的pen复制过来

        pen.setStyle(Qt::DashDotLine); //改变画笔的形状：点画线、虚线、实线等等
        pen.setColor(ElementBase::get_cad_color()->GetCadColor(7));         //设置画笔的颜色
        pen.setWidthF(pen.widthF() * 2); //设置画笔的宽度 pen.widthF() 可以实现在任意缩放下宽度为1像素，*2就是两倍

        painter->save();               //如果需要改变painter的画笔，或矩阵，先调用下save()，下面再改画笔或矩阵

        painter->setPen(pen);          //让 painter 用新的画笔来绘制
        //也可以让 painter 用心的矩阵来绘制

        painter->drawRect(m_source->m_rect_x, m_source->m_rect_y, m_source->m_rect_w, m_source->m_rect_h); //这时 painter 就可以基于新画笔，新矩阵来绘图了

        painter->restore();            //调用 restore(), painter就会自动恢复成之前的画笔和矩阵
    }
    else if (m_ViewType == VIEWTYPE_VISION && m_ViewSubType == "SelDelete" && isDrawSelectRect == true) {
        QPen pen = m_source->paint_para->m_pen;  //先将CAD控件里面的pen复制过来

        pen.setStyle(Qt::DashDotLine); //改变画笔的形状：点画线、虚线、实线等等
        pen.setColor(ElementBase::get_cad_color()->GetCadColor(2));         //设置画笔的颜色
        pen.setWidthF(pen.widthF() * 2); //设置画笔的宽度 pen.widthF() 可以实现在任意缩放下宽度为1像素，*2就是两倍

        painter->save();               //如果需要改变painter的画笔，或矩阵，先调用下save()，下面再改画笔或矩阵

        painter->setPen(pen);          //让 painter 用新的画笔来绘制
        //也可以让 painter 用心的矩阵来绘制

        painter->drawRect(m_source->m_rect_x, m_source->m_rect_y, m_source->m_rect_w, m_source->m_rect_h); //这时 painter 就可以基于新画笔，新矩阵来绘图了

        painter->restore();            //调用 restore(), painter就会自动恢复成之前的画笔和矩阵
    }
    else if (m_ViewType == VIEWTYPE_PTEDIT && m_ViewSubType == "SelNull" && isDrawSelectRect == true) {
        return;
        QPen pen = m_source->paint_para->m_pen;  //先将CAD控件里面的pen复制过来

        pen.setStyle(Qt::DashDotLine); //改变画笔的形状：点画线、虚线、实线等等
        pen.setColor(ElementBase::get_cad_color()->GetCadColor(1));         //设置画笔的颜色
        pen.setWidthF(pen.widthF() * 2); //设置画笔的宽度 pen.widthF() 可以实现在任意缩放下宽度为1像素，*2就是两倍

        painter->save();               //如果需要改变painter的画笔，或矩阵，先调用下save()，下面再改画笔或矩阵

        painter->setPen(pen);          //让 painter 用新的画笔来绘制
        //也可以让 painter 用心的矩阵来绘制

        painter->drawRect(m_source->m_rect_x, m_source->m_rect_y, m_source->m_rect_w, m_source->m_rect_h); //这时 painter 就可以基于新画笔，新矩阵来绘图了

        painter->restore();            //调用 restore(), painter就会自动恢复成之前的画笔和矩阵
    }

    return;
}

/** 绘制临时显示曲线 例如：拖动、旋转、缩放图形时会有一个临时显示的图元虚线外观
 * @brief CadMgr2D::DrawTempCurve
 * @param painter
 */
void DataDraw::DrawTempCurve(QPainter* painter)
{
    CadPaintPara* paint_para = m_source->paint_para;
    if (m_ViewType == VIEWTYPE_DRAW) {
        int nCurLayer = m_source->m_nCurLayer;
        if (m_source->m_nDrawUseLargeLayer == 1) {
            nCurLayer = 1;
        }

        if ((m_ViewSubType == "Rectangle" || m_ViewSubType == "Square") && m_source->m_KeySts.nLButtonTimes >= 1)
        {
            QPen pen = paint_para->m_pen;  //先将CAD控件里面的pen复制过来

            pen.setStyle(Qt::SolidLine); //改变画笔的形状：点画线、虚线、实线等等
            pen.setColor(ElementBase::get_cad_color()->GetCadColor(nCurLayer));         //设置画笔的颜色
            pen.setWidthF(pen.widthF()); //设置画笔的宽度 pen.widthF() 可以实现在任意缩放下宽度为1像素，*2就是两倍

            painter->save();               //如果需要改变painter的画笔，或矩阵，先调用下save()，下面再改画笔或矩阵

            painter->setPen(pen);          //让 painter 用新的画笔来绘制
            //也可以让 painter 用心的矩阵来绘制

            painter->drawRect(m_source->m_rect_x, m_source->m_rect_y, m_source->m_rect_w, m_source->m_rect_h); //这时 painter 就可以基于新画笔，新矩阵来绘图了

            painter->restore();            //调用 restore(), painter就会自动恢复成之前的画笔和矩阵
        }
        else if ((m_ViewSubType == "Polyline" || m_ViewSubType == "Line" || m_ViewSubType == "Singleline") && m_source->m_KeySts.nLButtonTimes >= 1)//值大于1 再配合划线状态下鼠标抬起+1解决按下鼠标就出现0点到当前点虚线的问题
        {
            QPen pen = paint_para->m_pen;  //先将CAD控件里面的pen复制过来

            pen.setStyle(Qt::DashLine); //改变画笔的形状：点画线、虚线、实线等等
            pen.setColor(ElementBase::get_cad_color()->GetCadColor(nCurLayer));         //设置画笔的颜色
            pen.setWidthF(pen.widthF()); //设置画笔的宽度 pen.widthF() 可以实现在任意缩放下宽度为1像素，*2就是两倍

            painter->save();               //如果需要改变painter的画笔，或矩阵，先调用下save()，下面再改画笔或矩阵

            painter->setPen(pen);          //让 painter 用新的画笔来绘制
            //也可以让 painter 用心的矩阵来绘制

            painter->drawLine(m_source->m_KeySts.m_SecondPoint, m_source->m_KeySts.m_mouseMovePt);

            painter->restore();            //调用 restore(), painter就会自动恢复成之前的画笔和矩阵
        }
        else if ((m_ViewSubType == "Spline") && m_source->m_KeySts.nLButtonTimes >= 1)//值大于1 再配合划线状态下鼠标抬起+1解决按下鼠标就出现0点到当前点虚线的问题
        {
            QPen pen = paint_para->m_pen;  //先将CAD控件里面的pen复制过来

            pen.setStyle(Qt::DashLine); //改变画笔的形状：点画线、虚线、实线等等
            pen.setColor(ElementBase::get_cad_color()->GetCadColor(nCurLayer));         //设置画笔的颜色
            pen.setWidthF(pen.widthF()); //设置画笔的宽度 pen.widthF() 可以实现在任意缩放下宽度为1像素，*2就是两倍

            painter->save();               //如果需要改变painter的画笔，或矩阵，先调用下save()，下面再改画笔或矩阵

            painter->setPen(pen);          //让 painter 用新的画笔来绘制
            //也可以让 painter 用心的矩阵来绘制
            if (m_source->m_KeySts.nLButtonTimes < 3)
                painter->drawLine(m_source->m_KeySts.m_SecondPoint, m_source->m_KeySts.m_mouseMovePt);
            else if (m_source->m_KeySts.nLButtonTimes >= 3) {
                ElementSpline* tSpline = (ElementSpline*)m_source->m_tCurve;
                if (tSpline != nullptr) {
                    tSpline->m_TempMouseClkList.clear();
                    tSpline->m_TempCurveSegmentNodes.clear();
                    int nLen = tSpline->m_MouseClkList.size();

                    for (int i = 0; i < nLen; i++) {
                        tSpline->m_TempMouseClkList.append(tSpline->m_MouseClkList[i]);
                    }

                    tSpline->m_TempMouseClkList.append(tSpline->toMPoint(m_source->m_KeySts.m_mouseMovePt));
                    tSpline->CreateTempSegmentNodes();
                    nLen = tSpline->m_TempCurveSegmentNodes.count();
                    QVector<QPoint> tmpList;
                    tmpList.resize(nLen);
                    for (int i = 0; i < nLen; i++) {
                        tmpList[i] = tSpline->m_TempCurveSegmentNodes[i].toPoint();
                    }
                    painter->drawPolyline(tmpList.data(), nLen);
                }
            }

            painter->restore();            //调用 restore(), painter就会自动恢复成之前的画笔和矩阵
        }
        else if (m_ViewSubType == "MeasureCurve")
        {
            DrawMeasureCurve(painter);
        }
        else if (m_ViewSubType == "MeasureDist") {
            DrawMeasureDist(painter, paint_para);
        }
        else if (m_ViewSubType == "SetBridge") {
            if (m_source->m_KeySts.nLButtonTimes >= 1)
            {
                DrawBridge(painter, paint_para);
            }
        }
        else if (m_ViewSubType == "SetBreakLine") {
            if (m_source->m_KeySts.nLButtonTimes >= 1)
            {
                DrawBreakLine(painter, paint_para);
            }
        }
    }
    else if (m_ViewType == VIEWTYPE_SEL)
    {
        if (m_ViewSubType == "SelMove") {
            DrawMove(painter, m_source->m_move_x, m_source->m_move_y);
        }
        else if (m_ViewSubType == "SelRotate") {
            DrawRotate(painter, m_source->m_KeySts.m_FirstPoint, m_source->m_KeySts.m_mouseMovePt, m_source->m_KeySts.m_PrePoint);
        }
        else if (m_ViewSubType == "SelDrag") {
            DrawDrag(painter, m_source->m_KeySts.m_FirstPoint, m_source->m_KeySts.m_mouseMovePt);
        }
        else if (m_ViewSubType == "Copy") {
            //            DrawClipMove(painter, m_source->m_KeySts.m_mouseMovePt.x(), m_source->m_KeySts.m_mouseMovePt.y());
            QList<CDraw*> tClipList = DataSource::GetClipList();
            foreach(auto pDraw, tClipList) {
                pDraw->SetPaintPara(m_source->paint_para);
            }

            DrawListMove(painter, tClipList, m_source->m_KeySts.m_mouseMovePt.x(), m_source->m_KeySts.m_mouseMovePt.y());
        }
        else if (m_ViewSubType == "CopyImport") {
            QList<CDraw*> tClipList = DataSource::GetClipList();
            foreach(auto pDraw, tClipList) {
                pDraw->SetPaintPara(m_source->paint_para);
            }

            DrawClipMove(painter, m_source->m_KeySts.m_mouseMovePt.x(), m_source->m_KeySts.m_mouseMovePt.y());
        }

        m_source->m_KeySts.m_PrePoint = m_source->m_KeySts.m_mouseMovePt;
    }
    else if (m_ViewType == VIEWTYPE_PTEDIT) {
    }

    if (m_ViewType == VIEWTYPE_DRAW || m_ViewType == VIEWTYPE_SEL || m_ViewType == VIEWTYPE_PTEDIT)
    {
        if (m_source->m_bIsGridNode == true)
        {
            QPoint pt = m_source->m_ptCatchGridNode;
            QPoint lt;
            QPoint rb;
            int w = m_source->m_nGridCatchWidth / paint_para->m_scale;
            lt = QPoint(pt.x() - w, pt.y() - w);
            rb = QPoint(pt.x() + w, pt.y() + w);
            QRect ShowRect = QRect(lt, rb);

            QPen pen = paint_para->m_pen;  //先将CAD控件里面的pen复制过来
            pen.setStyle(Qt::SolidLine); //改变画笔的形状：点画线、虚线、实线等等
            pen.setColor(ElementBase::GetClrGridCatch());         //设置画笔的颜色
            pen.setWidthF(pen.widthF() * 2); //设置画笔的宽度 pen.widthF() 可以实现在任意缩放下宽度为1像素，*2就是两倍
            painter->save();               //如果需要改变painter的画笔，或矩阵，先调用下save()，下面再改画笔或矩阵
            painter->setPen(pen);          //让 painter 用新的画笔来绘制

            painter->drawRect(ShowRect);
            painter->restore();            //调用 restore(), painter就会自动恢复成之前的画笔和矩阵
        }
        if (m_source->m_bIsDrawNode == true)
        {
            QPoint pt = m_source->m_ptCatchDrawNode;
            QPoint lt;
            QPoint rb;
            int w = m_source->m_nDrawCatchWidth / paint_para->m_scale;
            lt = QPoint(pt.x() - w, pt.y() - w);
            rb = QPoint(pt.x() + w, pt.y() + w);
            QRect ShowRect = QRect(lt, rb);

            QPen pen = paint_para->m_pen;  //先将CAD控件里面的pen复制过来
            pen.setStyle(Qt::SolidLine); //改变画笔的形状：点画线、虚线、实线等等
            pen.setColor(ElementBase::GetClrDrawCatch());         //设置画笔的颜色
            pen.setWidthF(pen.widthF() * 2); //设置画笔的宽度 pen.widthF() 可以实现在任意缩放下宽度为1像素，*2就是两倍
            painter->save();               //如果需要改变painter的画笔，或矩阵，先调用下save()，下面再改画笔或矩阵
            painter->setPen(pen);          //让 painter 用新的画笔来绘制

            painter->drawRect(ShowRect);
            painter->restore();            //调用 restore(), painter就会自动恢复成之前的画笔和矩阵
        }
        if (m_source->m_bIsDrawAxisX == true)
        {
            QLine tline = QLine(QPoint(-100000 * DATA_UNIT, m_source->m_ptLastLogic.y()), QPoint(100000 * DATA_UNIT, m_source->m_ptLastLogic.y()));
            QPen pen = paint_para->m_pen;  //先将CAD控件里面的pen复制过来
            pen.setStyle(Qt::DotLine); //改变画笔的形状：点画线、虚线、实线等等
            pen.setColor(ElementBase::GetClrAxisLine());         //设置画笔的颜色
            pen.setWidthF(pen.widthF() * 1); //设置画笔的宽度 pen.widthF() 可以实现在任意缩放下宽度为1像素，*2就是两倍
            painter->save();               //如果需要改变painter的画笔，或矩阵，先调用下save()，下面再改画笔或矩阵
            painter->setPen(pen);          //让 painter 用新的画笔来绘制

            painter->drawLine(tline);
            painter->restore();            //调用 restore(), painter就会自动恢复成之前的画笔和矩阵
        }
        if (m_source->m_bIsDrawAxisY == true)
        {
            QLine tline = QLine(QPoint(m_source->m_ptLastLogic.x(), -100000 * DATA_UNIT), QPoint(m_source->m_ptLastLogic.x(), 100000 * DATA_UNIT));

            QPen pen = paint_para->m_pen;  //先将CAD控件里面的pen复制过来
            pen.setStyle(Qt::DotLine); //改变画笔的形状：点画线、虚线、实线等等
            pen.setColor(ElementBase::GetClrAxisLine());         //设置画笔的颜色
            pen.setWidthF(pen.widthF() * 1); //设置画笔的宽度 pen.widthF() 可以实现在任意缩放下宽度为1像素，*2就是两倍
            painter->save();               //如果需要改变painter的画笔，或矩阵，先调用下save()，下面再改画笔或矩阵
            painter->setPen(pen);          //让 painter 用新的画笔来绘制

            painter->drawLine(tline);
            painter->restore();            //调用 restore(), painter就会自动恢复成之前的画笔和矩阵
        }
        if (m_source->m_bManualLeaderLine == true) {
            QPen pen = paint_para->m_pen;  //先将CAD控件里面的pen复制过来

            pen.setStyle(Qt::DashLine); //改变画笔的形状：点画线、虚线、实线等等
            pen.setColor(ElementBase::GetClrLeaderLine());         //设置画笔的颜色
            pen.setWidthF(pen.widthF()); //设置画笔的宽度 pen.widthF() 可以实现在任意缩放下宽度为1像素，*2就是两倍

            painter->save();               //如果需要改变painter的画笔，或矩阵，先调用下save()，下面再改画笔或矩阵

            painter->setPen(pen);          //让 painter 用新的画笔来绘制
            //也可以让 painter 用心的矩阵来绘制

            painter->drawLine(m_source->m_ptLeaderLineStartPos.toPoint(), m_source->m_KeySts.m_mouseMovePt);

            painter->restore();            //调用 restore(), painter就会自动恢复成之前的画笔和矩阵
        }
    }
}
/** 移动图形时，移动过程中动态显示图形移动状态，虚线显示图元线条
 * @brief CadMgr2D::DrawMove
 * @param painter
 * @param offsetx 目标点X坐标 um单位
 * @param offsety 目标点Y坐标 um单位
 */
void DataDraw::DrawMove(QPainter* painter, int offsetx, int offsety) {
    // 将所有图元绘制出来
    CadPaintPara* paint_para = m_source->paint_para;
    foreach(auto pDraw, m_source->m_SelList) {
        QPen pen = paint_para->m_pen;
        //pen.setColor(pDraw->m_crColor);
        pen.setColor(QColor("#aaaaaa"));
        pen.setStyle(Qt::DotLine);
        painter->setPen(pen);
        pDraw->SetPaintPara(paint_para);
        pDraw->DrawMove(painter, offsetx, offsety);
    }
}
/** 复制时临时拷贝的图元存放在剪切板链表，能够动态显示复制的内容跟随鼠标移动
 * @brief CadMgr2D::DrawClipMove
 * @param painter
 * @param offsetx 目标点X坐标 um单位
 * @param offsety 目标点Y坐标 um单位
 */
void DataDraw::DrawClipMove(QPainter* painter, int offsetx, int offsety) {
    // 将所有图元绘制出来
    CadPaintPara* paint_para = m_source->paint_para;
    int nLen = DataSource::GetClipListCount();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = DataSource::GetClipNode(i);
        if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
            CGroup* pGroup = (CGroup*)pDraw;
            DrawListMove(painter, pGroup->m_GroupList, offsetx, offsety);
        }
        else if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
            CPiece* pPiece = (CPiece*)pDraw;
            DrawListMove(painter, pPiece->m_CurveList, offsetx, offsety);
        }
        else {
            QPen pen = paint_para->m_pen;
            pen.setColor(pDraw->getColor());
            pen.setWidthF(2 / paint_para->m_scale);
            pen.setStyle(Qt::DotLine);
            painter->setPen(pen);
            pDraw->SetPaintPara(paint_para);
            pDraw->DrawMove(painter, offsetx, offsety);
        }
    }
    return;
}

void DataDraw::DrawListMove(QPainter* painter, QList<CDraw*>& tDrawList, int offsetx, int offsety)
{
    CadPaintPara* paint_para = m_source->paint_para;
    foreach(auto pDraw, tDrawList) {
        if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
            CGroup* pGroup = (CGroup*)pDraw;
            DrawListMove(painter, pGroup->m_GroupList, offsetx, offsety);
        }
        else if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
            CPiece* pPiece = (CPiece*)pDraw;
            DrawListMove(painter, pPiece->m_CurveList, offsetx, offsety);
        }
        else {
            QPen pen = paint_para->m_pen;
            pen.setColor(pDraw->getColor());
            pen.setWidthF(2 / paint_para->m_scale);
            pen.setStyle(Qt::DotLine);
            painter->setPen(pen);
            pDraw->SetPaintPara(paint_para);
            pDraw->DrawMove(painter, offsetx, offsety);
        }
    }
}

/** 旋转绘制 旋转过程中动态显示图形移动状态，虚线显示图元线条
 * @brief CadMgr2D::DrawRotate
 * @param painter
 * @param ptFirst 旋转起点坐标 um单位
 * @param ptMouseMove 旋转终点坐标 um单位
 */
void DataDraw::DrawRotate(QPainter* painter, QPoint ptFirst, QPoint ptCur, QPoint ptPre)
{
    int cx;
    int cy;
    double angle = 0.0;
    double zero = 1e-6;

    CadPaintPara* paint_para = m_source->paint_para;

    MPoint center = GeoUtility::toMPoint(m_source->m_SelRect.CenterPoint());

    cx = center.x();
    cy = center.y();
    bool bCCW = false;
    if (ptFirst != ptCur)
    {
        bCCW = GeoUtility::isCCW(center, GeoUtility::toMPoint(ptFirst), GeoUtility::toMPoint(ptCur), GeoUtility::toMPoint(ptPre));

        //angle = CadMath::CalAngle(center, ptFirst, ptCur);
        angle = GeoUtility::calcSweepAngle(GeoUtility::toMPoint(ptFirst), GeoUtility::toMPoint(ptCur), (center), bCCW);
    }

    //qDebug() << "sel angle:" << angle;

    if (abs(angle) > zero)
    {
        foreach(auto pDraw, m_source->m_SelList)
        {
            QPen pen = paint_para->m_pen;
            pen.setColor(pDraw->getColor());
            pen.setStyle(Qt::DotLine);
            painter->setPen(pen);
            pDraw->DrawRotate(painter, cx, cy, angle, bCCW);
        }
    }
}

/** 绘制拖拽 缩放图元尺寸 拖拽过程中使用虚线动态显示图元状态
 * @brief CadMgr2D::DrawDrag
 * @param painter
 * @param ptFirst  拖拽缩放起点坐标
 * @param ptMouseMove 拖拽缩放终点坐标
 */
void DataDraw::DrawDrag(QPainter* painter, QPoint ptFirst, QPoint ptMouseMove) {
    int   x = 0;
    int   y = 0;
    short dirx = 1;
    short diry = 1;
    CadPaintPara* paint_para = m_source->paint_para;

    int nOrigin = m_source->m_nOrigin;

    switch (nOrigin)
    {
    case 0:
    {
        //左上角
        x = m_source->m_SelRect.Xmin;
        y = m_source->m_SelRect.Ymin;
        dirx = 1;
        diry = 1;
        break;
    }
    case 1:
    {
        //原点再右上角
        x = m_source->m_SelRect.Xmin;
        y = m_source->m_SelRect.Ymin;
        dirx = 1;
        diry = 1;
        break;
    }
    case 2:
    {
        //右下角
        x = m_source->m_SelRect.Xmax;
        y = m_source->m_SelRect.Ymax;
        dirx = -1;
        diry = -1;
        break;
    }
    case 3:
    {
        //左下角
        x = m_source->m_SelRect.Xmin;
        y = m_source->m_SelRect.Ymax;
        dirx = 1;
        diry = -1;
        break;
    }
    default:break;
    }

    x = m_source->m_SelRect.Xmin;
    y = m_source->m_SelRect.Ymin;
    dirx = 1;
    diry = 1;

    double xratio1 = 1;
    double yratio1 = 1;
    double xratio2 = 1;
    double yratio2 = 1;

    double width = m_source->m_SelRect.Width();
    if (0.0 != width)
    {
        xratio1 = (ptFirst.x() - x) / width;
        xratio2 = (ptMouseMove.x() - x) / width;
    }

    double height = m_source->m_SelRect.Height();
    if (0.0 != height)
    {
        yratio1 = (ptFirst.y() - y) / height;
        yratio2 = (ptMouseMove.y() - y) / height;
    }

    xratio1 = xratio1 * dirx;
    xratio2 = xratio2 * dirx;
    yratio1 = yratio1 * diry;
    yratio2 = yratio2 * diry;

    double ratio = qMin(qFabs(xratio1), qFabs(yratio1));

    ratio = qMin(qFabs(xratio2), qFabs(yratio2));
    xratio2 = ratio * SIGN(xratio2);
    yratio2 = ratio * SIGN(yratio2);

    foreach(auto pDraw, m_source->m_SelList) {
        QPen pen = paint_para->m_pen;
        pen.setColor(pDraw->getColor());
        pen.setStyle(Qt::DotLine);
        painter->setPen(pen);
        pDraw->DrawDrag(painter, xratio2, yratio2, x, y);
    }

    return;
}

/** 绘制空走路径 显示箭头方向，cad参数设置显示外观状态里边的 显示空走路径，绘图时会调用此函数
 * @brief CadMgr2D::DrawJumpArrow
 * @param painter
 * @param pt1 空走路径起点 也就是上一图形的终点
 * @param pt2 空走路径终点 也就是下一图形的起点
 * @param pPara
 */
void DataDraw::DrawJumpArrow(QPainter* painter, QPoint pt1, QPoint pt2, CadPaintPara* pPara)
{
    CLineEx m_Line(pt1, pt2);

    SDPoint apt1, apt2, apt3;
    short signx, signy;
    double kp;
    SDPoint point, point1, point2;

    double L = 12 / pPara->m_scale;//箭头长度(像素点数)

    //画箭头
    double tx = (m_Line.pt1.x + m_Line.pt2.x) * 0.5;
    double ty = (m_Line.pt1.y + m_Line.pt2.y) * 0.5;
    apt1 = SDPoint((tx), (ty));

    //        apt1 = m_Line.pt1;
    apt2 = m_Line.pt2;

    signx = signy = 1;
    if (apt2.x < apt1.x)	signx = -1;
    if (apt2.y < apt1.y)	signy = -1;

    apt3 = apt1;

    if (apt1.X_um() == apt2.X_um()) {
    }
    else {
        double angle;
        kp = fabs((apt2.y - apt1.y) / (apt2.x - apt1.x));//求斜率

        point = apt3;

        if (kp <= 1)
        {
            if (apt2.x == apt1.x)
            {
                if (apt2.y >= apt1.y)
                {
                    if (apt2.y == apt1.y)
                        angle = 0;
                    else
                        angle = PI / 2;
                }
                else
                    angle = -PI / 2;
            }
            else
                angle = atan(kp);

            point1 = SDPoint(((apt3.x - signx * L * qCos(PI / 6 - angle) / DATA_UNIT)), ((apt3.y + signy * L * qSin(PI / 6 - angle) / DATA_UNIT)));
            point2 = SDPoint(((apt3.x - signx * L * qCos(PI / 6 + angle) / DATA_UNIT)), ((apt3.y - signy * L * qSin(PI / 6 + angle) / DATA_UNIT)));

            painter->drawLine(QPoint(point.X_um(), point.Y_um()), QPoint(point1.X_um(), point1.Y_um()));
            painter->drawLine(QPoint(point.X_um(), point.Y_um()), QPoint(point2.X_um(), point2.Y_um()));
        }
        else
        {
            kp = fabs((double)(apt2.x - apt1.x) / (double)(apt2.y - apt1.y));

            if (apt2.Y_um() == apt1.Y_um())
            {
                if (apt2.x >= apt1.x)
                    angle = 0;
                else
                    angle = PI;
            }
            else
                angle = atan(kp);

            point1 = SDPoint(((apt3.x - signx * L * qSin(angle + PI / 6) / DATA_UNIT)), ((apt3.y - signy * L * qCos(angle + PI / 6) / DATA_UNIT)));
            point2 = SDPoint(((apt3.x + signx * L * qSin(PI / 6 - angle) / DATA_UNIT)), ((apt3.y - signy * L * qCos(PI / 6 - angle) / DATA_UNIT)));
            painter->drawLine(QPoint(point.X_um(), point.Y_um()), QPoint(point1.X_um(), point1.Y_um()));
            painter->drawLine(QPoint(point.X_um(), point.Y_um()), QPoint(point2.X_um(), point2.Y_um()));
        }
    }

    return;
}

void DataDraw::AddNewTemplate(CDraw* pDraw, int nNum)
{
    //更新零件数据
    pDraw->SetSelected(false);

    TemplateLibrary* pTemplateLibary = CPiece::get_template_library();
    pTemplateLibary->append_draw(pDraw);
    //修改新增零件的编号，数值为最末尾零件的索引号加1
    int nCount = pTemplateLibary->m_TemplateList.count();
    if (nCount == 1) {
        pTemplateLibary->m_TemplateList[0]->set_template_index(0);
    }
    else if (nCount > 1) {
        int nPreIndex = pTemplateLibary->m_TemplateList[nCount - 2]->get_template_index();
        int nNextIndex = nPreIndex + 1;
        pTemplateLibary->m_TemplateList[nCount - 1]->set_template_index(nNextIndex);
    }

    CDraw* tDraw = pTemplateLibary->m_TemplateList[nCount - 1]->get_template_draw();
    //更新缩略图数据
    ImageProviderTemplate* pImageTemplate = CDraw::get_vision_img_provider();
    QImage img = get_part_image(tDraw, 140, 110);
    pImageTemplate->m_imgTemplateList.append(img);
    //通知刷新界面
    emit template_clearall();
    int nLen = pImageTemplate->m_imgTemplateList.count();
    for (int i = 0; i < nLen; i++) {
        CDraw* tDraw = pTemplateLibary->m_TemplateList[i]->get_template_draw();
        TemplateNode* pNode = pTemplateLibary->m_TemplateList[i];
        bool bSelect = pNode->get_select_std();//是否选中，0.未选中 1.选中 用于判断是否用于排版
        int nTemplateIndex = pNode->get_template_index();//零件编号
        QString strTemplateName = pNode->get_template_name();//零件名称
        int nEnableProcess = pNode->get_template_process();//是否加工
        int nEnableAllMirror = pNode->get_template_all_mirror();//是否需要左右镜像
        int nChangeShape = pNode->get_template_shape();//启用微变形
        int nMustMirror = pNode->get_template_mirror();//强制镜像
        int nLimitAngle = pNode->get_template_lmt_angle();//启用匹配角度限制
        tDraw->CalcRect();
        QString strSize = QString("%1*%2").arg(tDraw->m_DrawRect.Width() / DATA_UNIT).arg(tDraw->m_DrawRect.Height() / DATA_UNIT);
        emit template_add(nEnableProcess, nEnableAllMirror, nMustMirror, nChangeShape, strTemplateName, nTemplateIndex, nLimitAngle, bSelect, -1);
    }
}

void DataDraw::updateQmlTemplatePage()
{
    TemplateLibrary* pTemplateLibary = CPiece::get_template_library();

    //更新缩略图数据
    ImageProviderTemplate* pImageTemplate = CDraw::get_vision_img_provider();
    //通知刷新界面
    emit template_clearall();
    int nLen = pImageTemplate->m_imgTemplateList.count();
    for (int i = 0; i < nLen; i++) {
        CDraw* tDraw = pTemplateLibary->m_TemplateList[i]->get_template_draw();
        TemplateNode* pNode = pTemplateLibary->m_TemplateList[i];
        bool bSelect = pNode->get_select_std();//是否选中，0.未选中 1.选中 用于判断是否用于排版
        int nTemplateIndex = pNode->get_template_index();//零件编号
        QString strTemplateName = pNode->get_template_name();//零件名称
        int nEnableProcess = pNode->get_template_process();//是否加工
        int nEnableAllMirror = pNode->get_template_all_mirror();//是否需要左右镜像
        int nChangeShape = pNode->get_template_shape();//启用微变形
        int nMustMirror = pNode->get_template_mirror();//强制镜像
        int nLimitAngle = pNode->get_template_lmt_angle();//启用匹配角度限制
        tDraw->CalcRect();
        QString strSize = QString("%1*%2").arg(tDraw->m_DrawRect.Width() / DATA_UNIT).arg(tDraw->m_DrawRect.Height() / DATA_UNIT);
        emit template_add(nEnableProcess, nEnableAllMirror, nMustMirror, nChangeShape, strTemplateName, nTemplateIndex, nLimitAngle, bSelect, -1);
    }
}

void DataDraw::showTemplateScalePicture(int nIndex)
{
    TemplateLibrary* pTemplateLibary = CPiece::get_template_library();
    //更新缩略图数据
    ImageProviderTemplate* pImageTemplate = CDraw::get_vision_img_provider();
    int nCount = pTemplateLibary->m_TemplateList.count();
    if (nIndex >= nCount) {
        return;
    }
    CDraw* tDraw = pTemplateLibary->m_TemplateList[nIndex]->get_template_draw();
    QImage img = get_part_image(tDraw, m_source->m_nScalePictureSize, m_source->m_nScalePictureSize);
    pImageTemplate->thumbnali = img;
}

/**
 * @brief DataDraw::AddNewPart
 * @param pDraw
 * @param nNum 零件数量
 */
void DataDraw::AddNewPart(CDraw* pDraw, int nNum)
{
    //更新零件数据
    pDraw->SetSelected(false);

    PartsLibrary* pPartsLibary = CPiece::get_parts_library();
    pPartsLibary->append_draw(pDraw, nNum);
    //修改新增零件的编号，数值为最末尾零件的索引号加1
    int nCount = pPartsLibary->m_PartList.count();
    if (nCount == 1) {
        pPartsLibary->m_PartList[0]->set_part_index(0);
    }
    else if (nCount > 1) {
        int nPreIndex = pPartsLibary->m_PartList[nCount - 2]->get_part_index();
        int nNextIndex = nPreIndex + 1;
        pPartsLibary->m_PartList[nCount - 1]->set_part_index(nNextIndex);
    }

    CDraw* tDraw = pPartsLibary->m_PartList[nCount - 1]->get_part_draw();
    //更新缩略图数据
    ImageProviderNest* pImageNest = CDraw::get_nest_img_provider();
    QImage img = get_part_image(tDraw, 60, 60);
    pImageNest->m_imgPartList.append(img);
    //通知刷新界面
    emit part_clearall();
    int nLen = pImageNest->m_imgPartList.count();
    for (int i = 0; i < nLen; i++) {
        CDraw* tDraw = pPartsLibary->m_PartList[i]->get_part_draw();
        PartNode* pNode = pPartsLibary->m_PartList[i];
        bool bSelect = pNode->get_select_std();//是否选中，0.未选中 1.选中 用于判断是否用于排版
        int nPartIndex = pNode->get_part_index();//零件编号
        int nNestTotalNum = pNode->get_nest_total_num();//用于排版的零件总数量
        int nNestRemainNum = pNode->get_nest_remain_num();//剩余数量
        QString strPartName = pNode->get_part_name();//零件名称
        tDraw->CalcRect();
        QString strSize = QString("%1*%2").arg(tDraw->m_DrawRect.Width() / DATA_UNIT).arg(tDraw->m_DrawRect.Height() / DATA_UNIT);
        emit part_add(nNestTotalNum, nNestRemainNum, nPartIndex, strPartName, strSize, bSelect);
    }
}
void DataDraw::updateQmlPartPage()
{
    PartsLibrary* pPartsLibary = CPiece::get_parts_library();

    //更新缩略图数据
    ImageProviderNest* pImageNest = CDraw::get_nest_img_provider();
    //通知刷新界面
    emit part_clearall();
    int nLen = pImageNest->m_imgPartList.count();
    for (int i = 0; i < nLen; i++) {
        CDraw* tDraw = pPartsLibary->m_PartList[i]->get_part_draw();
        PartNode* pNode = pPartsLibary->m_PartList[i];
        bool bSelect = pNode->get_select_std();//是否选中，0.未选中 1.选中 用于判断是否用于排版
        int nPartIndex = pNode->get_part_index();//零件编号
        int nNestTotalNum = pNode->get_nest_total_num();//用于排版的零件总数量
        int nNestRemainNum = pNode->get_nest_remain_num();//剩余数量
        QString strPartName = pNode->get_part_name();//零件名称
        QString strSize = QString("%1*%2").arg(tDraw->m_DrawRect.Width() / DATA_UNIT).arg(tDraw->m_DrawRect.Height() / DATA_UNIT);
        emit part_add(nNestTotalNum, nNestRemainNum, nPartIndex, strPartName, strSize, bSelect);
    }
}

/**
 * @brief DataDraw::AddNewBoard
 * @param pDraw
 * @param nNum 零件数量
 */
void DataDraw::AddNewBoard(CDraw* pDraw, int nNum)
{
    //更新零件数据
    pDraw->SetSelected(false);

    BoardLibrary* pBoardLibary = CPiece::get_board_library();
    pBoardLibary->append_draw(pDraw, nNum);
    //修改新增零件的编号，数值为最末尾零件的索引号加1
    int nCount = pBoardLibary->m_BoardList.count();
    if (nCount == 1) {
        pBoardLibary->m_BoardList[0]->set_board_index(0);
    }
    else if (nCount > 1) {
        int nPreIndex = pBoardLibary->m_BoardList[nCount - 2]->get_board_index();
        int nNextIndex = nPreIndex + 1;
        pBoardLibary->m_BoardList[nCount - 1]->set_board_index(nNextIndex);
    }

    //更新缩略图数据
    ImageProviderNest* pImageNest = CDraw::get_nest_img_provider();
    QImage img = get_board_image(pDraw, 60, 60);
    pImageNest->m_imgBoardList.append(img);
    //通知刷新界面
    emit board_clearall();
    int nLen = pImageNest->m_imgBoardList.count();
    for (int i = 0; i < nLen; i++) {
        CDraw* tDraw = pBoardLibary->m_BoardList[i]->get_board_draw();
        BoardNode* pNode = pBoardLibary->m_BoardList[i];
        bool bSelect = pNode->get_select_std();//是否选中，0.未选中 1.选中 用于判断是否用于排版
        int nPartIndex = pNode->get_board_index();//零件编号
        int nNestTotalNum = pNode->get_nest_total_num();//用于排版的零件总数量
        int nNestRemainNum = pNode->get_nest_remain_num();//剩余数量
        QString strPartName = pNode->get_board_name();//零件名称
        tDraw->CalcRect();
        QString strSize = QString("%1*%2").arg(tDraw->m_DrawRect.Width() / DATA_UNIT).arg(tDraw->m_DrawRect.Height() / DATA_UNIT);
        emit board_add(nNestTotalNum, nNestRemainNum, nPartIndex, strPartName, strSize, bSelect);
    }
}
void DataDraw::updateQmlBoardPage()
{
    BoardLibrary* pBoardLibary = CPiece::get_board_library();

    //更新缩略图数据
    ImageProviderNest* pImageNest = CDraw::get_nest_img_provider();
    //通知刷新界面
    emit board_clearall();
    int nLen = pImageNest->m_imgBoardList.count();
    for (int i = 0; i < nLen; i++) {
        CDraw* tDraw = pBoardLibary->m_BoardList[i]->get_board_draw();
        BoardNode* pNode = pBoardLibary->m_BoardList[i];
        bool bSelect = pNode->get_select_std();//是否选中，0.未选中 1.选中 用于判断是否用于排版
        int nPartIndex = pNode->get_board_index();//零件编号
        int nNestTotalNum = pNode->get_nest_total_num();//用于排版的零件总数量
        int nNestRemainNum = pNode->get_nest_remain_num();//剩余数量
        QString strPartName = pNode->get_board_name();//零件名称
        QString strSize = QString("%1*%2").arg(tDraw->m_DrawRect.Width() / DATA_UNIT).arg(tDraw->m_DrawRect.Height() / DATA_UNIT);
        emit board_add(nNestTotalNum, nNestRemainNum, nPartIndex, strPartName, strSize, bSelect);
    }
}

/** 覆盖底图
 * @brief DataDraw::AddResultBaseDrawList
 * @param tDrawList
 * @param nNum
 */
void DataDraw::AddResultBaseDrawList(QList<CDraw*>& tDrawList, int nNum)
{
    NestResult* pNestResultLibrary = CPiece::get_nest_result();
    ImageProviderNest* pImageNest = CDraw::get_nest_img_provider();
    QImage img = get_nest_image(tDrawList, 60, 60);
    int nLen = pNestResultLibrary->m_NestResultList.count();
    if (nLen == 0) {
        //创建一个新底图
        pNestResultLibrary->append_draw_list(tDrawList);
        NestResultNode* pNode = pNestResultLibrary->m_NestResultList[0];

        QString strName = tr("底图");
        pNode->set_result_name(strName);
        pImageNest->m_imgResultList.append(img);
    }
    else {
        NestResultNode* pNode = pNestResultLibrary->m_NestResultList[0];
        pNode->delete_draw_list();
        pNode->copy_draw_list(tDrawList);
        QString strName = tr("底图");
        pNode->set_result_name(strName);
        pImageNest->m_imgResultList[0] = img;
    }

    emit result_clearall();
    nLen = pImageNest->m_imgResultList.count();
    for (int i = 0; i < nLen; i++) {
        NestResultNode* pNode = pNestResultLibrary->m_NestResultList[i];
        bool bSelect = pNode->get_select_std();//是否选中，0.未选中 1.选中 用于判断是否用于排版
        int nResultIndex = pNode->get_result_index();//零件编号
        int nNestExportTimes = pNode->get_export_times();//用于排版的零件总数量
        QString strResultName = pNode->get_result_name();//零件名称
        CRectEx trc = m_source->CalDrawListRect(tDrawList);
        QString strSize = QString("%1*%2").arg(trc.Width() / DATA_UNIT).arg(trc.Height() / DATA_UNIT);
        emit result_add(nNestExportTimes, 0, nResultIndex, strResultName, strSize, bSelect);
    }
}

/** 增加排样结果
 * @brief DataDraw::AddNewNestResult
 * @param tDrawList
 * @param nNum
 */
void DataDraw::AddNewNestResult(QList<CDraw*>& tDrawList, int nNum)
{
    NestResult* pNestResultLibrary = CPiece::get_nest_result();
    pNestResultLibrary->append_draw_list(tDrawList);
    ImageProviderNest* pImageNest = CDraw::get_nest_img_provider();
    QImage img = get_nest_image(tDrawList, 60, 60);
    pImageNest->m_imgResultList.append(img);
    emit result_clearall();
    int nLen = pImageNest->m_imgResultList.count();
    for (int i = 0; i < nLen; i++) {
        NestResultNode* pNode = pNestResultLibrary->m_NestResultList[i];
        bool bSelect = pNode->get_select_std();//是否选中，0.未选中 1.选中 用于判断是否用于排版
        int nResultIndex = pNode->get_result_index();//零件编号
        int nNestExportTimes = pNode->get_export_times();//用于排版的零件总数量
        QString strResultName = pNode->get_result_name();//零件名称
        CRectEx trc = m_source->CalDrawListRect(tDrawList);
        QString strSize = QString("%1*%2").arg(trc.Width() / DATA_UNIT).arg(trc.Height() / DATA_UNIT);
        emit result_add(nNestExportTimes, 0, nResultIndex, strResultName, strSize, bSelect);
    }
}

void DataDraw::updateQmlResultPage()
{
    NestResult* pNestResultLibrary = CPiece::get_nest_result();
    ImageProviderNest* pImageNest = CDraw::get_nest_img_provider();
    QList<CDraw*> tDrawList;
    int nLen = pImageNest->m_imgResultList.count();
    emit result_clearall();
    for (int i = 0; i < nLen; i++) {
        NestResultNode* pNode = pNestResultLibrary->m_NestResultList[i];
        pNode->get_draw_list(tDrawList, 2);
        bool bSelect = pNode->get_select_std();//是否选中，0.未选中 1.选中 用于判断是否用于排版
        int nResultIndex = pNode->get_result_index();//零件编号
        int nNestExportTimes = pNode->get_export_times();//用于排版的零件总数量
        QString strResultName = pNode->get_result_name();//零件名称
        CRectEx trc = m_source->CalDrawListRect(tDrawList);
        tDrawList.clear();
        QString strSize = QString("%1*%2").arg(trc.Width() / DATA_UNIT).arg(trc.Height() / DATA_UNIT);
        emit result_add(nNestExportTimes, 0, nResultIndex, strResultName, strSize, bSelect);
    }
}

/***************************** 区域1：QML绘制部分 ******************************/
/** 更新CAD界面的尺寸
 * @brief DataDraw::resize
 * @param w  宽度
 * @param h  高度
 */
void DataDraw::resize(qreal w, qreal h)
{
    _width = w;
    _height = h;
    m_source->_width = w;
    m_source->_height = h;
    init_breadth();
    emit m_source->update(); //刷新显示
}

void DataDraw::change_size(qreal w, qreal h)
{
    _width += w;
    _height += h;
    m_source->_width += w;
    m_source->_height += h;
    init_breadth();
    emit m_source->update(); //刷新显示
}

/** 真正的绘制函数，在子线程绘制
 * @brief DataDraw::paint_all
 */
void DataDraw::paint_all()
{
    //[1] 将所有的数据都绘制在一张图片上
    QMutexLocker locker(&m_paint_mutex);//lxz
    //m_paint_mutex.lock();
    m_paint_pic = QPixmap(_width, _height);
    QPainter* painter = new QPainter();
    painter->begin(&m_paint_pic);
    //[2] 正式地去绘制子类的数据
    paint(painter);
    //[3] 通知QML部分的CAD将图片绘制出来
    painter->end();
    //m_paint_mutex.unlock();
    delete painter;
    emit show_pic();
    //[4] 查看是否需要重绘
    //    if (get_ini_para("repaint").toString() == "1") {
    //        emit m_source->update();
    //    }

    return;
}

/***************************** 自身部分 ******************************/
/** 架构调用的绘制槽函数
 * @brief DataDraw::draw_all
 */
void DataDraw::draw_all()
{
    //    if(_draw_state.isFinished()){ //当前空闲，直接启动绘制
    //        //[1] 清空标志
    //        set_ini_para("repaint", "0");
    //        //[2] 开启子线程绘制
    //        _draw_state = QtConcurrent::run(this, &DataDraw::paint_all);
    //    }
    //    else { //当前繁忙，标记下来，空闲时再画
    //        set_ini_para("repaint", "1");
    //    }

    paint_all();
}

void DataDraw::draw_all_region(QRegion tRegion)
{
    if (!m_source) {
        LOG_ERROR("m_source is null in draw_all_region");
        return;
    }

    //[1] 将所有的数据都绘制在一张图片上
    QMutexLocker locker(&m_paint_mutex);//lxz
    //m_paint_mutex.lock();
    m_paint_pic = QPixmap(_width, _height);
    QPainter* painter = new QPainter();

    if (painter->isActive()) {
        painter->setClipRegion(tRegion);
    }

    painter->begin(&m_paint_pic);
    //[2] 正式地去绘制子类的数据
    paint(painter);
    //[3] 通知QML部分的CAD将图片绘制出来
    painter->end();
    //m_paint_mutex.unlock();
    delete painter;
    emit show_pic();
    //[4] 查看是否需要重绘
    //    if (get_ini_para("repaint").toString() == "1") {
    //        emit m_source->update();
    //    }
}

/** 生成缩略图
         * @brief CadMgr2D::get_thumbnail_demo  获取缩略图
         * @param twidth   缩略图像素宽度
         * @param theight  缩略图像素高度
         * @param bClip    矢量图类型：0.cad所有图形 1.剪切板链表保存的图形 2.选中图形
         * @return         返回生产的QImage图片
         */
QImage DataDraw::get_thumbnail(int twidth, int theight, int bClip) {
    /******************** 关键位置1：设置缩略图范围 ************************/
    QPoint ptCen;            //单位为微米
    double nPageX;
    double nPageY;
    CadPaintPara* paint_para = m_source->paint_para;

    if (bClip == 1) {
        m_source->CalClipRect();
        m_source->m_ClipRect.InflateRect(3, 3);
        ptCen = m_source->m_ClipRect.CenterPoint();            //单位为微米
        nPageX = double(m_source->m_ClipRect.Width()) / DATA_UNIT;  //单位被转为了毫米
        nPageY = double(m_source->m_ClipRect.Height()) / DATA_UNIT;  //单位被转为了毫米
    }
    else if (bClip == 2) {
        m_source->CalSelectRect();
        ptCen = m_source->m_SelRect.CenterPoint();
        nPageX = double(m_source->m_SelRect.Width()) / DATA_UNIT;  //单位被转为了毫米
        nPageY = double(m_source->m_SelRect.Height()) / DATA_UNIT;  //单位被转为了毫米
    }
    /******************************************************************/

    // 缓存绘制参数
    QTransform ttransform = paint_para->m_transform;
    double     tscale = paint_para->m_scale;
    QPen       tpen = paint_para->m_pen;
    // 计算比例
    double x_ratio = twidth / nPageX;
    double y_ratio = theight / nPageY;//像素与毫米的比例
    double ratio = x_ratio < y_ratio ? x_ratio : y_ratio;
    // 设置比例
    QMutexLocker locker(&m_draw_mutex);//lxz
    //m_draw_mutex.lock();  //进行上锁
    paint_para->m_scale = ratio / DATA_UNIT;
    paint_para->m_transform.reset();
    paint_para->m_transform.scale(paint_para->m_scale, paint_para->m_scale);
    paint_para->m_pen.setWidthF(1 / paint_para->m_scale);
    paint_para->m_pen.setColor("white");

    // 计算偏移
    double x_offset = 0.5 * DATA_UNIT * twidth / ratio - ptCen.x();
    double y_offset = 0.5 * DATA_UNIT * theight / ratio - ptCen.y();
    // 进行CAD镜像，决定原点位置 0：左上角； 1：右上角； 2：右下角； 3：左下角
    if (paint_para->m_mirror == 0) { // 原点在左上角
        paint_para->m_transform.translate(x_offset, y_offset);
    }
    if (paint_para->m_mirror == 1) { // 原点在右上角
        paint_para->m_transform.translate(-x_offset, y_offset);
        paint_para->m_transform.rotate(180, Qt::YAxis);
        paint_para->m_transform.translate(-twidth / paint_para->m_scale, 0);
    }
    else if (paint_para->m_mirror == 2) { //原点在右下角
        paint_para->m_transform.translate(-x_offset, -y_offset);
        paint_para->m_transform.rotate(180, Qt::XAxis);
        paint_para->m_transform.rotate(180, Qt::YAxis);
        paint_para->m_transform.translate(-twidth / paint_para->m_scale, -theight / paint_para->m_scale);
    }
    else if (paint_para->m_mirror == 3) { //原点在左下角
        paint_para->m_transform.translate(x_offset, -y_offset);
        paint_para->m_transform.rotate(180, Qt::XAxis);
        paint_para->m_transform.translate(0, -theight / paint_para->m_scale);
    }

    // 开启绘制
    _painter = new QPainter();
    QImage pic = QImage(twidth, theight, QImage::Format_RGB32);
    pic.fill(QColor("black"));
    //pic.save("D:\\imgthumbnail.jpg");
    _painter->begin(&pic);

    paint_para->m_nCreatBmp = 1;
    /********************** 关键位置2：绘制缩略图的内容 **************************/
    // 绘制刻度尺，网板
    //paint_basic(_painter);
    // 绘制图形数据部分
    if (bClip == 0) {
        paint(_painter);
    }
    else if (bClip == 1) {
        paint_clipdata(_painter);
        paint_clipdata(_painter);//画两次实现圆弧离散成线段显示出来
    }
    else if (bClip == 2) {
        paint_seldata(_painter);
    }
    paint_para->m_nCreatBmp = 0;

    // 绘制追加特性
    //paint_append(_painter);
    /************************************************************************/

    // 结束绘制
    _painter->end();
    // 删除 画笔
    delete _painter;
    // 恢复之前的绘制参数
    paint_para->m_transform = ttransform;
    paint_para->m_scale = tscale;
    paint_para->m_pen = tpen;
    // 进行解锁，将painter释放给CAD控件使用
    //m_draw_mutex.unlock();
    // 将图像写入文件中
    // 返回图像
    return pic;
}
QImage DataDraw::get_thumbnail(int twidth, int theight, int bClip, double nPageX, double nPageY, QPoint ptCen) {
    /******************** 关键位置1：设置缩略图范围 ************************/
    CadPaintPara* paint_para = m_source->paint_para;

    m_source->CalDrawRect();
    /******************************************************************/

    // 缓存绘制参数
    QTransform ttransform = paint_para->m_transform;
    double     tscale = paint_para->m_scale;
    QPen       tpen = paint_para->m_pen;
    // 计算比例
    double x_ratio = twidth / nPageX;
    double y_ratio = theight / nPageY;//像素与毫米的比例
    double ratio = x_ratio < y_ratio ? x_ratio : y_ratio;
    // 设置比例
    QMutexLocker locker(&m_draw_mutex);//lxz
    //m_draw_mutex.lock();  //进行上锁
    paint_para->m_scale = ratio / DATA_UNIT;
    paint_para->m_transform.reset();
    paint_para->m_transform.scale(paint_para->m_scale, paint_para->m_scale);
    paint_para->m_pen.setWidthF(1 / paint_para->m_scale);
    paint_para->m_pen.setColor("white");

    // 计算偏移
    double x_offset = 500 * twidth / ratio - ptCen.x();
    double y_offset = 500 * theight / ratio - ptCen.y();
    // 进行CAD镜像，决定原点位置 0：左上角； 1：右上角； 2：右下角； 3：左下角
    if (paint_para->m_mirror == 0) { // 原点在左上角
        paint_para->m_transform.translate(x_offset, y_offset);
    }
    if (paint_para->m_mirror == 1) { // 原点在右上角
        paint_para->m_transform.translate(-x_offset, y_offset);
        paint_para->m_transform.rotate(180, Qt::YAxis);
        paint_para->m_transform.translate(-twidth / paint_para->m_scale, 0);
    }
    else if (paint_para->m_mirror == 2) { //原点在右下角
        paint_para->m_transform.translate(-x_offset, -y_offset);
        paint_para->m_transform.rotate(180, Qt::XAxis);
        paint_para->m_transform.rotate(180, Qt::YAxis);
        paint_para->m_transform.translate(-twidth / paint_para->m_scale, -theight / paint_para->m_scale);
    }
    else if (paint_para->m_mirror == 3) { //原点在左下角
        paint_para->m_transform.translate(x_offset, -y_offset);
        paint_para->m_transform.rotate(180, Qt::XAxis);
        paint_para->m_transform.translate(0, -theight / paint_para->m_scale);
    }

    // 开启绘制
    _painter = new QPainter();
    QImage pic = QImage(twidth, theight, QImage::Format_Mono);
    pic.fill(QColor("black"));
    _painter->begin(&pic);

    paint_para->m_nCreatBmp = 1;
    /********************** 关键位置2：绘制缩略图的内容 **************************/
    // 绘制刻度尺，网板
    //paint_basic(_painter);
    // 绘制图形数据部分
    if (bClip == 0) {
        paint(_painter);
    }
    else if (bClip == 1) {
        paint_clipdata(_painter);
    }
    else if (bClip == 2) {
        paint_seldata(_painter);
    }
    paint_para->m_nCreatBmp = 0;

    // 绘制追加特性
    //paint_append(_painter);
    /************************************************************************/

    // 结束绘制
    _painter->end();
    // 删除 画笔
    delete _painter;
    // 恢复之前的绘制参数
    paint_para->m_transform = ttransform;
    paint_para->m_scale = tscale;
    paint_para->m_pen = tpen;
    // 进行解锁，将painter释放给CAD控件使用
    //m_draw_mutex.unlock();
    // 将图像写入文件中
    //pic.save("thumbnail.png");
    // 返回图像
    return pic;
}

QImage DataDraw::get_part_image(CDraw* pDraw, int picW, int picH)
{
    DataSource::ClearClipList();
    DataSource::AppendClip(pDraw);
    QImage img = get_thumbnail(picW, picH, 1); //尺寸待改
    DataSource::ClearClipList();
    return img;
}

QImage DataDraw::get_board_image(CDraw* pDraw, int picW, int picH)
{
    DataSource::ClearClipList();
    DataSource::AppendClip(pDraw);
    QImage tmge = get_thumbnail(picW, picH, 1); //尺寸待改
    DataSource::ClearClipList();
    return tmge;
}

QImage DataDraw::get_nest_image(QList<CDraw*>& tDrawList, int picW, int picH)
{
    DataSource::ClearClipList();
    foreach(auto pDraw, tDrawList) {
        DataSource::AppendClip(pDraw);
    }
    QImage tmge = get_thumbnail(picW, picH, 1); //尺寸待改
    DataSource::ClearClipList();
    return tmge;
}

/** 生成喷墨机打印图
         * @brief CadMgr2D::get_thumbnail_Print  获取缩略图
         * @param twidth   缩略图像素宽度
         * @param theight  缩略图像素高度
         * @param bClip    矢量图类型：0.cad所有图形 1.剪切板链表保存的图形 2.选中图形
         * @return         返回生产的QImage图片
         */
QImage DataDraw::get_thumbnail_Print(int twidth, int theight, double lineWidth)
{
    /******************** 关键位置1：设置缩略图范围 ************************/
    QPoint ptCen;            //单位为微米
    double nPageX;
    double nPageY;
    CadPaintPara* paint_para = m_source->paint_para;

    m_source->CalDrawRect();                                // 获取所有图形外轮廓
    ptCen = m_source->m_DrawRect.CenterPoint();            //单位为微米
    nPageX = double(m_source->m_DrawRect.Width()) / DATA_UNIT;  //单位被转为了毫米
    nPageY = double(m_source->m_DrawRect.Height()) / DATA_UNIT; //单位被转为了毫米

    /******************************************************************/

    // 缓存绘制参数
    QTransform ttransform = paint_para->m_transform;
    double     tscale = paint_para->m_scale;
    QPen       tpen = paint_para->m_pen;
    // 计算比例
    //像素与毫米的比例
    double x_ratio = twidth / nPageX;
    double y_ratio = theight / nPageY;//像素与毫米的比例
    double ratio = x_ratio < y_ratio ? x_ratio : y_ratio;

    //    double ratio = 360/25.4;
    // 设置比例
    QMutexLocker locker(&m_draw_mutex);//lxz
    //m_draw_mutex.lock();  //进行上锁
    paint_para->m_scale = ratio;
    paint_para->m_transform.reset();
    paint_para->m_transform.scale(paint_para->m_scale, paint_para->m_scale);
    paint_para->m_pen.setWidthF(lineWidth * ratio);//(1/paint_para->m_scale);
    paint_para->m_pen.setColor("black");
    // 计算偏移
    double x_offset = 500 * twidth / ratio - ptCen.x();
    double y_offset = 500 * theight / ratio - ptCen.y();
    // 进行CAD镜像，决定原点位置 0：左上角； 1：右上角； 2：右下角； 3：左下角
    if (paint_para->m_mirror == 0) { // 原点在左上角
        paint_para->m_transform.translate(x_offset, y_offset);
    }
    if (paint_para->m_mirror == 1) { // 原点在右上角
        paint_para->m_transform.translate(-x_offset, y_offset);
        paint_para->m_transform.rotate(180, Qt::YAxis);
        paint_para->m_transform.translate(-twidth / paint_para->m_scale, 0);
    }
    else if (paint_para->m_mirror == 2) { //原点在右下角
        paint_para->m_transform.translate(-x_offset, -y_offset);
        paint_para->m_transform.rotate(180, Qt::XAxis);
        paint_para->m_transform.rotate(180, Qt::YAxis);
        paint_para->m_transform.translate(-twidth / paint_para->m_scale, -theight / paint_para->m_scale);
    }
    else if (paint_para->m_mirror == 3) { //原点在左下角
        paint_para->m_transform.translate(x_offset, -y_offset);
        paint_para->m_transform.rotate(180, Qt::XAxis);
        paint_para->m_transform.translate(0, -theight / paint_para->m_scale);
    }
    // 开启绘制
    _painter = new QPainter();
    QPixmap pic = QPixmap(twidth, theight);
    //    pic.fill(QColor("#ffffff"));
    pic.fill(QColor("gray")); //黑色背景
    _painter->begin(&pic);

    /********************** 关键位置2：绘制缩略图的内容 **************************/
    // 绘制刻度尺，网板
    //paint_basic(_painter);
    // 绘制图形数据部分
    //    if(lineWidth==0){
    paint(_painter);
    //    }
    //    else if(lineWidth==1){
    //        paint_clipdata(_painter);
    //    }
    //    else if(lineWidth==2){
    //        paint_seldata(_painter);
    //    }
    // 绘制追加特性
    //paint_append(_painter);
    /************************************************************************/

    // 结束绘制
    _painter->end();
    // 删除 画笔
    delete _painter;
    // 恢复之前的绘制参数
    paint_para->m_transform = ttransform;
    paint_para->m_scale = tscale;
    paint_para->m_pen = tpen;
    // 进行解锁，将painter释放给CAD控件使用
    //m_draw_mutex.unlock();
    // 将图像写入文件中
    //    pic.save("D://thumbnail.bmp");
    // 返回图像
    return pic.toImage();
}

//绘制整个CAD缩略图
/**
 * @brief DataDraw::GetCadImage
 * @param tRect 逻辑单位的宽度和长度
 * @return
 */
QImage DataDraw::GetCadImage(CRectEx& tRect) {
    tRect = m_source->CalDrawRect();
    return get_thumbnail(int(tRect.Width() / DATA_UNIT), int(tRect.Height() / DATA_UNIT));
}

//浏览dxf时绘制，把图形放入剪切区链表并绘制缩略图
QImage DataDraw::GetClipImage(CRectEx& tRect) {
    tRect = m_source->CalClipRect();
    return get_thumbnail(int(tRect.Width() / DATA_UNIT), int(tRect.Height() / DATA_UNIT), 1);
}

//图层管理器图形缩略图
QImage DataDraw::GetElementImage(CDraw* pDraw) {
    DataSource::ClearClipList();
    DataSource::AppendClip(pDraw);
    QImage tmge = get_thumbnail(60, 60, 1);
    DataSource::ClearClipList();
    return tmge;
}

QImage DataDraw::GetSelImage(CRectEx& tRect) {
    tRect = m_source->CalSelectRect();
    QImage tImage = get_thumbnail(int(tRect.Width() * 0.01), int(tRect.Height() * 0.01), 2);
    return tImage;
}

void DataDraw::DrawMeasureCurve(QPainter* pPainter)
{
    if (m_source->m_nCurveMeasure)
    {
        QPoint ptCatch = m_source->paint_para->m_transform.map(m_source->m_KeySts.m_mouseMovePt);
        if (m_source->m_nOrigin == 0) {
            ptCatch.setX(ptCatch.x() + 10);
            ptCatch.setY(ptCatch.y() - 10);
        }
        else if (m_source->m_nOrigin == 1) {
            ptCatch.setX(ptCatch.x() - 10);
            ptCatch.setY(ptCatch.y() - 10);
        }
        else if (m_source->m_nOrigin == 2) {
            ptCatch.setX(ptCatch.x() - 10);
            ptCatch.setY(ptCatch.y() + 10);
        }
        else if (m_source->m_nOrigin == 3) {
            ptCatch.setX(ptCatch.x() + 10);
            ptCatch.setY(ptCatch.y() + 10);
        }
        QFont tFont = QFont("Tahoma", 10);//
        QPen penOld = pPainter->pen();
        QPen pen = pPainter->pen();
        pen.setColor(ElementBase::GetClrCadWorkFrame());
        pen.setWidthF(pen.widthF()); //设置画笔的宽度 pen.widthF() 可以实现在任意缩放下宽度为1像素，*2就是两倍
        pPainter->save();        //缓存之前的缩放与平移效果
        pPainter->setFont(tFont);
        pPainter->setPen(pen);
        pPainter->resetMatrix(); //将当前的缩放平移矩阵恢复为单位矩阵（可以理解为从微米坐标变成了都是像素坐标）
        pPainter->drawText(ptCatch, QString::number(m_source->m_dMeasureLen)); //绘制字体
        pPainter->restore();     //重新使用之前的坐标系，即切换为微米坐标系
    }

    return;
}

void DataDraw::DrawMeasureDist(QPainter* pPainter, CadPaintPara* paint_para)
{
    if (m_source->m_KeySts.nFlags == 0) {//使用标记，控制只有在测量模式下点击一次左键之后才开始绘制
        QPen pen = paint_para->m_pen;  //先将CAD控件里面的pen复制过来
        QFont tFont = QFont("Tahoma", 10);//

        pen.setStyle(Qt::DashLine); //改变画笔的形状：点画线、虚线、实线等等
        pen.setColor(ElementBase::GetClrCadWorkFrame());         //设置画笔的颜色
        pen.setWidthF(pen.widthF()); //设置画笔的宽度 pen.widthF() 可以实现在任意缩放下宽度为1像素，*2就是两倍

        pPainter->save();               //如果需要改变painter的画笔，或矩阵，先调用下save()，下面再改画笔或矩阵
        pPainter->setFont(tFont);
        pPainter->setPen(pen);          //让 painter 用新的画笔来绘制
        //也可以让 painter 用心的矩阵来绘制

        QPoint ptMid;
        ptMid = QPoint(m_source->m_KeySts.m_mouseMovePt.x(), m_source->m_KeySts.m_FirstPoint.y());
        QLine tline = QLine(m_source->m_KeySts.m_FirstPoint, m_source->m_KeySts.m_mouseMovePt);
        pPainter->drawLine(tline);
        pPainter->drawLine(m_source->m_KeySts.m_FirstPoint, ptMid);
        pPainter->drawLine(ptMid, m_source->m_KeySts.m_mouseMovePt);

        pPainter->resetMatrix(); //将当前的缩放平移矩阵恢复为单位矩阵（可以理解为从微米坐标变成了都是像素坐标）
        tline = QLine(m_source->m_KeySts.m_FirstPoint, m_source->m_KeySts.m_mouseMovePt);
        float fText = CadMath::ndist(m_source->m_KeySts.m_FirstPoint, m_source->m_KeySts.m_mouseMovePt) / DATA_UNIT;
        QString strText = QString::number(fText, 'f', 3);
        QPoint ptCatch = m_source->paint_para->m_transform.map(tline.center());
        pPainter->drawText(ptCatch, strText); //绘制字体

        tline = QLine(m_source->m_KeySts.m_FirstPoint, ptMid);
        fText = CadMath::ndist(m_source->m_KeySts.m_FirstPoint, ptMid) / DATA_UNIT;
        strText = QString::number(fText, 'f', 3);
        ptCatch = m_source->paint_para->m_transform.map(tline.center());
        pPainter->drawText(ptCatch, strText); //绘制字体

        tline = QLine(ptMid, m_source->m_KeySts.m_mouseMovePt);
        fText = CadMath::ndist(ptMid, m_source->m_KeySts.m_mouseMovePt) / DATA_UNIT;
        strText = QString::number(fText, 'f', 3);
        ptCatch = m_source->paint_para->m_transform.map(tline.center());
        pPainter->drawText(ptCatch, strText); //绘制字体

        QPoint pt1 = m_source->m_KeySts.m_FirstPoint;
        QPoint pt2 = m_source->m_KeySts.m_mouseMovePt;
        double dAngle = CadMath::GetLineXangle(SDPoint(pt1.x() / DATA_UNIT, pt1.y() / DATA_UNIT), SDPoint(pt2.x() / DATA_UNIT, pt2.y() / DATA_UNIT));
        QString strAngle = QObject::tr("角度：");
        strAngle = tr("角度：") + QString::number(dAngle, 'f', 3) + tr(" 度");
        ptCatch = m_source->paint_para->m_transform.map(pt2);
        ptCatch.setY(ptCatch.y() + 20);
        pPainter->drawText(ptCatch, strAngle); //绘制字体

        pPainter->restore();     //重新使用之前的坐标系，即切换为微米坐标系
    }

    return;
}

void DataDraw::DrawMousePos(QPainter* pPainter, CadPaintPara* paint_para)
{
    QPen pen = paint_para->m_pen;  //先将CAD控件里面的pen复制过来
    QFont tFont = QFont("Tahoma", 10);//

    pen.setStyle(Qt::DashLine); //改变画笔的形状：点画线、虚线、实线等等
    pen.setColor(ElementBase::GetClrCadInfo());         //设置画笔的颜色
    pen.setWidthF(pen.widthF()); //设置画笔的宽度 pen.widthF() 可以实现在任意缩放下宽度为1像素，*2就是两倍

    pPainter->save();               //如果需要改变painter的画笔，或矩阵，先调用下save()，下面再改画笔或矩阵
    pPainter->setFont(tFont);
    pPainter->setPen(pen);          //让 painter 用新的画笔来绘制
    //也可以让 painter 用心的矩阵来绘制

    pPainter->resetMatrix(); //将当前的缩放平移矩阵恢复为单位矩阵（可以理解为从微米坐标变成了都是像素坐标）
    QString strTextX = QString::number(m_source->m_KeySts.m_mouseMovePt.x() / DATA_UNIT, 'f', 3);
    QString strTextY = QString::number(m_source->m_KeySts.m_mouseMovePt.y() / DATA_UNIT, 'f', 3);
    QString strText = strTextX + "," + strTextY;
    QPoint ptCatch = QPoint(_width - 125, _height - 10);
    pPainter->drawText(ptCatch, strText); //绘制字体

    pPainter->restore();     //重新使用之前的坐标系，即切换为微米坐标系
}

void DataDraw::DrawBridge(QPainter* pPainter, CadPaintPara* paint_para)
{
    if (m_source->m_KeySts.nFlags == 0) {//使用标记，控制只有在测量模式下点击一次左键之后才开始绘制
        QPen pen = paint_para->m_pen;  //先将CAD控件里面的pen复制过来
        QFont tFont = QFont("Tahoma", 10);//

        pen.setStyle(Qt::DashLine); //改变画笔的形状：点画线、虚线、实线等等
        pen.setColor(ElementBase::GetClrCadWorkFrame());         //设置画笔的颜色
        pen.setWidthF(pen.widthF()); //设置画笔的宽度 pen.widthF() 可以实现在任意缩放下宽度为1像素，*2就是两倍

        pPainter->save();               //如果需要改变painter的画笔，或矩阵，先调用下save()，下面再改画笔或矩阵
        pPainter->setFont(tFont);
        pPainter->setPen(pen);          //让 painter 用新的画笔来绘制
        //也可以让 painter 用心的矩阵来绘制

        QLine tline = QLine(m_source->m_KeySts.m_FirstPoint, m_source->m_KeySts.m_mouseMovePt);
        pPainter->drawLine(tline);

        pPainter->restore();     //重新使用之前的坐标系，即切换为微米坐标系
    }

    return;
}

void DataDraw::DrawBreakLine(QPainter* pPainter, CadPaintPara* paint_para)
{
    if (m_source->m_KeySts.nFlags == 0) {//使用标记，控制只有在测量模式下点击一次左键之后才开始绘制
        QPen pen = paint_para->m_pen;  //先将CAD控件里面的pen复制过来
        QFont tFont = QFont("Tahoma", 10);//

        pen.setStyle(Qt::DashLine); //改变画笔的形状：点画线、虚线、实线等等
        pen.setColor(QColor(255, 0, 0));         //设置画笔的颜色
        pen.setWidthF(pen.widthF()); //设置画笔的宽度 pen.widthF() 可以实现在任意缩放下宽度为1像素，*2就是两倍

        pPainter->save();               //如果需要改变painter的画笔，或矩阵，先调用下save()，下面再改画笔或矩阵
        pPainter->setFont(tFont);
        pPainter->setPen(pen);          //让 painter 用新的画笔来绘制
        //也可以让 painter 用心的矩阵来绘制

        QLine tline = QLine(m_source->m_KeySts.m_FirstPoint, m_source->m_KeySts.m_mouseMovePt);
        pPainter->drawLine(tline);

        pPainter->restore();     //重新使用之前的坐标系，即切换为微米坐标系
    }

    return;
}

/**
 * @brief DataDraw::SetProcessIndex
 * @param nCmdIndex 指令号
 * @param nCrdIndex 坐标系号 0 或者 1
 */
void DataDraw::SetProcessIndex(int nCmdIndex, int nCrdIndex)
{
}

void DataDraw::SetCurLaserPos(MPoint curPt)
{
    m_ptCurCoorPos[0] = (curPt);
    m_source->update();
}

MPoint DataDraw::GetCurLaserPos()
{
    return m_ptCurCoorPos[0];
}

void DataDraw::update_timer()
{
    m_ptCurCoorPos[0] = GluePoint::GetSimulatePoint(m_nTimerIndex);
    m_nTimerIndex += m_nSimulateSpeed;
    if (m_nTimerIndex > (m_nTotalGluePoint - 1)) {
        m_nTimerIndex = m_nTotalGluePoint - 1;
        m_ptCurCoorPos[0] = GluePoint::GetSimulatePoint(m_nTimerIndex);
        m_source->update();
        GluePoint::SetCurPointIndex(m_nTimerIndex);
        stop_timer();
        QThread::msleep(200);
    }
    GluePoint::SetCurPointIndex(m_nTimerIndex);

    //计算当前点的刷新区域
    QPoint devPt = m_source->paint_para->m_transform.map(m_ptCurCoorPos[0].toPoint());
    int nSize = 2;
    QRect devRect = QRect(devPt.x() - nSize, devPt.y() - nSize, nSize * 2, nSize * 2);
    QRegion devRegion = QRegion(devRect);
    m_source->update_region(devRegion);
    //m_source->update();
}

void DataDraw::start_timer(int nTimer, int nSimulateSpeedType)
{
    if (GluePoint::GetSimulateState() == 0) {
        m_nTotalGluePoint = GluePoint::GetAppendPointIndex();
        GluePoint::SetCurPointIndex(0);
        GluePoint::SetSimulateState(1);
        m_nTimerIndex = 0;
        m_nSimulateSpeed = 1 * (nSimulateSpeedType);
        m_timer->start(nTimer);
    }
}

void DataDraw::stop_timer()
{
    if (m_timer != nullptr) {
        m_timer->stop();
    }
    m_nTimerIndex = 0;
    m_nTotalGluePoint = 0;
    m_ptCurCoorPos[0] = MPoint(0, 0);
    GluePoint::SetSimulateState(0);
    m_source->ClearGluePoint();
}

void DataDraw::modify_speed(int nSimulateSpeedType)
{
    m_nSimulateSpeed = 1 * (nSimulateSpeedType);
}
