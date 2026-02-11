#include "./DataBasic/ElementArc.h"

#include "DataBasic/global.h"

#include "DataBasic/CadMath.h"
#include "DataBasic/BaseGeoUtil.h"

#define ZERO                            1e-6
#define Equal_Float(a,b)                ((bool)(fabs(((a)-(b)))<=ZERO))
#define DOUBLE_MIN                      (-1.79769E+308)

static const int superBigArcRadius = 1000 * DATA_UNIT;
static const int smallSpanAngle = 2;

static void adjustStartAngAndSpan(MPoint ps, MPoint pm, MPoint pe, MPoint pc,
    QRectF& rectangle, double& startAngle, double& spanAngle, bool& ccw)
{
    int r0 = 0;
    CRectEx rect = BaseGeoUtil::CalcRectCCWR(ps, pm, pe, pc, r0, ccw);

    double localStartAngle = BaseGeoUtil::calcPtToPtAngle(ps, pc);
    double localEndAngle = BaseGeoUtil::calcPtToPtAngle(pe, pc);
    double localSpanAngle = BaseGeoUtil::calcAngleSpan(localStartAngle, localEndAngle, ccw);

    localStartAngle = localStartAngle / M_PI * 180;
    localEndAngle = localEndAngle / M_PI * 180;
    localSpanAngle = localSpanAngle / M_PI * 180;

    startAngle = -localStartAngle;
    spanAngle = -localSpanAngle;

    return;
}

static void setPainter(QPainter* painter, CadPaintPara* pPara, QColor m_crColor, unsigned char m_cTechType)
{
    if (!painter || !pPara)
    {
        return;
    }

    if (m_cTechType == TECH_NONE || m_cTechType == TECH_MOVE) {
        QPen pen = painter->pen();
        pen.setColor(m_crColor);
        pen.setWidth(1 / pPara->m_scale);
        painter->setPen(pen);
    }
    else if (m_cTechType == TECH_FAST_MOVE) {
        QPen penFastMove = painter->pen();
        penFastMove.setColor(g_clrFastMove);
        penFastMove.setWidth(1 / pPara->m_scale);
        painter->setPen(penFastMove);
    }
    else if (m_cTechType == TECH_OVERCUT) {
        QPen penOvercut = painter->pen();
        penOvercut.setColor(g_clrOvercut);
        penOvercut.setWidth(1 / pPara->m_scale);
        painter->setPen(penOvercut);
    }
    else if (m_cTechType == TECH_UNDERCUT) {
        QPen penGapcut = painter->pen();
        penGapcut.setColor(g_clrGapcut);
        penGapcut.setWidth(1 / pPara->m_scale);
        painter->setPen(penGapcut);
    }
    else if (m_cTechType == TECH_RING_CUT) {
        QPen penGapcut = painter->pen();
        penGapcut.setColor(g_clrRingCut);
        penGapcut.setWidth(1 / pPara->m_scale);
        painter->setPen(penGapcut);
    }
    else if (m_cTechType == TECH_MICRO) {
        QPen penGapcut = painter->pen();
        penGapcut.setColor(g_clrMicro);
        penGapcut.setWidth(1 / pPara->m_scale);
        painter->setPen(penGapcut);
    }
    else if (m_cTechType == TECH_FLYCUT_OFF) {
        QPen penGapcut = painter->pen();
        penGapcut.setColor(g_clrFlycutOff);
        penGapcut.setWidth(1 / pPara->m_scale);
        painter->setPen(penGapcut);
    }
    else if (m_cTechType == TECH_LEADIN || m_cTechType == TECH_LEADOUT) {
        QPen penLeader = painter->pen();
        penLeader.setColor(g_clrLeaderLine);
        penLeader.setWidth(1 / pPara->m_scale);
        painter->setPen(penLeader);
    }

    return;
}

static void DrawArcByPts(QPainter* painter, CadPaintPara* pPara, QColor m_crColor, unsigned char m_cTechType,
    QVector<QPoint>& pts)
{
    //setPainter(painter, pPara, m_crColor, m_cTechType);

    int nLen = pts.count();
    painter->drawPolyline(pts.data(), nLen);

    return;
}

static void drawArc(QPainter* painter, const QRectF& rectangle, double startAngle, double spanAngle)
{
    painter->drawArc(rectangle, startAngle, spanAngle);
}

ElementArc::ElementArc()
{
    m_ElementType = ELEMENT_ARC;

    QVector<MPoint> basePointList{};
    m_basePointList = basePointList;

    m_bDirty = true;
}

ElementArc::~ElementArc() {
    DeleteElement();
}

void ElementArc::DeleteElement()
{
    m_basePointList.clear();
    ElementBase::DeleteElement();
}

MPoint CCamAlgorithm_Get3PtCircleCenter(MPoint ptStart, MPoint ptMid, MPoint ptEnd)
{
    MPoint ptCenter;
    //2条弦的垂径的交点为圆心
    //起点到中点中垂线   k * kv = -1;
    double dK1 = 0;
    if (ptStart.y() != ptMid.y())
        dK1 = -(double)(ptMid.x() - ptStart.x()) / (ptMid.y() - ptStart.y());
    double x1 = ptStart.x() + (ptMid.x() - ptStart.x()) / 2;
    double y1 = ptStart.y() + (ptMid.y() - ptStart.y()) / 2;
    double dB1 = y1 - dK1 * x1;
    //中点到终点中垂线
    double dK2 = 0;
    if (ptEnd.y() != ptMid.y())
        dK2 = -(double)(ptEnd.x() - ptMid.x()) / (ptEnd.y() - ptMid.y());
    double x2 = ptMid.x() + (ptEnd.x() - ptMid.x()) / 2;
    double y2 = ptMid.y() + (ptEnd.y() - ptMid.y()) / 2;
    double dB2 = y2 - dK2 * x2;
    if (ptStart.y() == ptMid.y())//线1平行X轴
    {
        ptCenter.setX(ptStart.x() + (ptMid.x() - ptStart.x()) / 2);
        if (ptEnd.y() == ptMid.y())//线1,线2平行X轴,且共线
        {
            //重新计算X(起点到哪个点距离长，就用哪个)
            if (ptStart.x() >= ptMid.x())//起点大于中点
            {
                if (ptStart.x() >= ptEnd.x())//起点大于终点
                {
                    if (ptMid.x() >= ptEnd.x())//终中起
                        ptCenter.setX(ptStart.x() + (ptEnd.x() - ptStart.x()) / 2);
                    else//中终起
                        ptCenter.setX(ptStart.x() + (ptMid.x() - ptStart.x()) / 2);
                }
                else//中起终
                    ptCenter.setX(ptMid.x() + (ptEnd.x() - ptMid.x()) / 2);
            }
            else//起点小于中点
            {
                if (ptStart.x() <= ptEnd.x())//起点小于终点
                {
                    if (ptMid.x() >= ptEnd.x())//起终中
                        ptCenter.setX(ptStart.x() + (ptMid.x() - ptStart.x()) / 2);
                    else//起中终
                        ptCenter.setX(ptStart.x() + (ptEnd.x() - ptStart.x()) / 2);
                }
                else//终起中
                    ptCenter.setX(ptMid.x() + (ptEnd.x() - ptMid.x()) / 2);
            }
            ptCenter.setY(ptEnd.y());
        }
        else if (ptEnd.x() == ptMid.x())//线1平行X轴,线2平行Y轴
            ptCenter.setY(ptMid.y() + (ptEnd.y() - ptMid.y()) / 2);
        else//正常线2
            ptCenter.setY(dK2 * ptCenter.x() + dB2);
    }
    else if (ptStart.x() == ptMid.x())//线1平行Y轴
    {
        ptCenter.setY(ptStart.y() + (ptMid.y() - ptStart.y()) / 2);
        if (ptEnd.y() == ptMid.y())//平行X轴
            ptCenter.setX(ptMid.x() + (ptEnd.x() - ptMid.x()) / 2);
        else if (ptEnd.x() == ptMid.x())//3点共Y轴平行线
        {
            //重新计算Y(起点到哪个点距离长，就用哪个)
            if (ptStart.y() >= ptMid.y())//起点大于中点
            {
                if (ptStart.y() >= ptEnd.y())//起点大于终点
                {
                    if (ptMid.y() >= ptEnd.y())//终中起
                        ptCenter.setY(ptStart.y() + (ptEnd.y() - ptStart.y()) / 2);
                    else//中终起
                        ptCenter.setY(ptStart.y() + (ptMid.y() - ptStart.y()) / 2);
                }
                else//中起终
                    ptCenter.setY(ptMid.y() + (ptEnd.y() - ptMid.y()) / 2);
            }
            else//起点小于中点
            {
                if (ptStart.y() <= ptEnd.y())//起点小于终点
                {
                    if (ptMid.y() >= ptEnd.y())//起终中
                        ptCenter.setY(ptStart.y() + (ptMid.y() - ptStart.y()) / 2);
                    else//起中终
                        ptCenter.setY(ptStart.y() + (ptEnd.y() - ptStart.y()) / 2);
                }
                else//终起中
                    ptCenter.setY(ptMid.y() + (ptEnd.y() - ptMid.y()) / 2);
            }
            ptCenter.setY(ptEnd.y());
        }
        else
            ptCenter.setX((ptCenter.y() - dB2) / dK2);
    }
    else//正常斜率
    {
        if (ptEnd.y() == ptMid.y())//平行X轴
        {
            ptCenter.setX(ptMid.x() + (ptEnd.x() - ptMid.x()) / 2);
            ptCenter.setY(dK1 * ptCenter.x() + dB1);
        }
        else if (ptEnd.x() == ptMid.x())//平行Y轴
        {
            ptCenter.setY(ptMid.y() + (ptEnd.y() - ptMid.y()) / 2);
            ptCenter.setX((ptCenter.y() - dB1) / dK1);
        }
        else
        {
            if (dK1 == dK2)
            {
                if (ptStart.x() >= ptMid.x())//起点大于中点
                {
                    if (ptStart.x() >= ptEnd.x())//起点大于终点
                    {
                        if (ptMid.x() >= ptEnd.x())//终中起
                            ptCenter.setX(ptStart.x() + (ptEnd.x() - ptStart.x()) / 2);
                        else//中终起
                            ptCenter.setX(ptStart.x() + (ptMid.x() - ptStart.x()) / 2);
                    }
                    else//中起终
                        ptCenter.setX(ptMid.x() + (ptEnd.x() - ptMid.x()) / 2);
                }
                else//起点小于中点
                {
                    if (ptStart.x() <= ptEnd.x())//起点小于终点
                    {
                        if (ptMid.x() >= ptEnd.x())//起终中
                            ptCenter.setX(ptStart.x() + (ptMid.x() - ptStart.x()) / 2);
                        else//起中终
                            ptCenter.setX(ptStart.x() + (ptEnd.x() - ptStart.x()) / 2);
                    }
                    else//终起中
                        ptCenter.setX(ptMid.x() + (ptEnd.x() - ptMid.x()) / 2);
                }
            }
            else
                ptCenter.setX((dB2 - dB1) / (dK1 - dK2));
            ptCenter.setY(dK1 * ptCenter.x() + dB1);
        }
    }
    return ptCenter;
}

void ElementArc::update_new_data()
{
    auto pm = getMiddle();
    auto pc = getCenter();
    auto ps = getStart();
    auto pe = getEnd();
    m_bFinished = true;
    if (m_iDrawArcType == 0)
    {
        setCenter(CCamAlgorithm_Get3PtCircleCenter(getStart(), pm, pe));

        int r = sqrt(pow(ps.x() - pc.x(), 2) + pow(ps.y() - pc.y(), 2));
        setRadius(r);
    }
    else
    {
        QPointF ptEnd = CadMath::cal_dest_pt(pc.toPoint(), pe.toPoint(), m_nRadius);
        MPoint end(ptEnd.x(), ptEnd.y());
        setEnd(end);
    }

    QRectF rectangle;
    double startAngle = 0.0;
    double spanAngle = 0.0;

    bool ccw = false;
    adjustStartAngAndSpan(ps, pm, pe, pc, rectangle, startAngle, spanAngle, ccw);
    setCCW(ccw);

    if (m_basePointList.size() == 0)
    {
        m_dAngleStart = startAngle;
        m_dAngleEnd = startAngle + spanAngle;

        if (spanAngle >= 359)
        {
            auto basePointList = BaseGeoUtil::arcToPoints(ps, pe, pc, getCCW(), M_PI / 50, m_samePtAsFullCircle);
            setPoints(basePointList);
        }
    }

    if (m_basePointList.size() > 0)
    {
        QVector<QPoint> qPts;
        for (int i = 0; i < m_basePointList.size(); i++) {
            auto pt = m_basePointList[i];

            qPts.push_back(QPoint(pt.x(), pt.y()));
        }
    }
    else
    {
        int r = getRadius();
        double d = r * 2.0;
        rectangle.setRect(pc.rx() - r, pc.ry() - r, d, d);
    }

    if (m_bFinished == true) {
        if (m_basePointList.count() != 0) {
            m_basePointList.clear();
        }
        if (m_basePointList.size() == 0)
        {
            auto basePointList = BaseGeoUtil::arcToPoints(ps, pe, pc, getCCW(), M_PI / 50, m_samePtAsFullCircle);
            setPoints(basePointList);

            m_elementRect.reset();
            CalcRect();
        }

        m_cDrawStep = -2;
    }
}

void ElementArc::Draw(QPainter* painter, CadPaintPara* pPara)
{
    auto pm = getMiddle();
    auto pc = getCenter();
    auto ps = getStart();
    auto pe = getEnd();
    paint_para = pPara;

    //qDebug()<<"m_cDrawStep"<<m_cDrawStep;
    if (m_cDrawStep == -2) {
        DrawPolyline(painter, pPara);
    }
    else if (m_cDrawStep == 0 || m_cDrawStep == 10)
    {
        m_bFinished = false;
        if (m_iDrawArcType == 0)
        {
            painter->drawLine(ps.toPoint(), pm.toPoint());
        }
        else
        {
            QPen curPen = painter->pen();
            curPen.setStyle(Qt::PenStyle::DashLine);
            painter->setPen(curPen);

            int r = sqrt(pow(pm.x() - pc.x(), 2) + pow(pm.y() - pc.y(), 2));
            setRadius(r);

            QRectF rectangle;
            double d = r * 2.0;
            rectangle.setRect(pc.rx() - r, pc.ry() - r, d, d);

            painter->drawLine(pc.toPoint(), pm.toPoint());
            drawArc(painter, rectangle, 0, DEGREE_FULL_CIECLE * PARTS_PER_DEGREE);
        }
    }
    else if (m_cDrawStep == 1)
    {
        QPen curPen = painter->pen();
        curPen.setStyle(Qt::PenStyle::DashLine);
        painter->setPen(curPen);

        if (m_iDrawArcType == 0)
        {
            painter->drawLine(pm.toPoint(), pe.toPoint());
            setCenter(CCamAlgorithm_Get3PtCircleCenter(ps, pm, pe));

            int r = sqrt(pow(ps.x() - pc.x(), 2) + pow(ps.y() - pc.y(), 2));
            setRadius(r);
        }
        else
        {
            QPointF ptEnd = CadMath::cal_dest_pt(pc.toPoint(), pe.toPoint(), m_nRadius);

            MPoint end(ptEnd.x(), ptEnd.y());
            setEnd(end);

            painter->drawLine(pc.toPoint(), pm.toPoint());
            painter->drawLine(pc.toPoint(), end.toPoint());
        }

        QRectF rectangle;
        double startAngle, spanAngle = 0.0;
        int r = getRadius();
        double d = r * 2.0;
        rectangle.setRect(pc.rx() - r, pc.ry() - r, d, d);

        bool ccw = getCCW();
        adjustStartAngAndSpan(ps, pm, pe, pc, rectangle, startAngle, spanAngle, ccw);

        m_dAngleStart = startAngle;
        m_dAngleEnd = startAngle + spanAngle;

        drawArc(painter, rectangle, startAngle * PARTS_PER_DEGREE, spanAngle * PARTS_PER_DEGREE);
    }
    else if (m_cDrawStep == -1)
    {
        QPen pen = painter->pen();
        pen.setColor(m_crColor);
        pen.setWidth(1 / pPara->m_scale);
        painter->setPen(pen);

        if (m_iDrawArcType == 0)
        {
            //setCenter(CCamAlgorithm_Get3PtCircleCenter(getStart(), pm, pe));

            //int r = sqrt(pow(ps.x() - pc.x(), 2) + pow(ps.y() - pc.y(), 2));
            //setRadius(r);
        }
        else
        {
            QPointF ptEnd = CadMath::cal_dest_pt(pc.toPoint(), pe.toPoint(), m_nRadius);
            MPoint end(ptEnd.x(), ptEnd.y());
            setEnd(end);
        }

        QRectF rectangle;
        double startAngle = 0.0;
        double spanAngle = 0.0;

        bool ccw = false;
        adjustStartAngAndSpan(ps, pm, pe, pc, rectangle, startAngle, spanAngle, ccw);
        setCCW(ccw);

        if (m_basePointList.size() == 0)
        {
            m_dAngleStart = startAngle;
            m_dAngleEnd = startAngle + spanAngle;

            if (spanAngle >= 359)
            {
                auto basePointList = BaseGeoUtil::arcToPoints(ps, pe, pc, getCCW(), M_PI / 50, m_samePtAsFullCircle);
                setPoints(basePointList);
            }
        }

        int nPts = m_basePointList.size();
        int maxPtAllowed = 10000;
        if (m_nRadius > superBigArcRadius && abs(spanAngle) < smallSpanAngle)
        {
            painter->drawLine(ps.toPoint(), pe.toPoint());
        }
        else if (nPts > 0 && nPts < maxPtAllowed)
        {
            QVector<QPoint> qPts;
            for (int i = 0; i < nPts; i++) {
                auto pt = m_basePointList[i];

                qPts.push_back(QPoint(pt.x(), pt.y()));
            }

            DrawArcByPts(painter, paint_para, m_crColor, m_cTechType, qPts);
        }
        else
        {
            int r = getRadius();
            double d = r * 2.0;
            rectangle.setRect(pc.rx() - r, pc.ry() - r, d, d);

            QPen oldPen = painter->pen();
            if (m_bHighLight)
            {
                QPen penRect = painter->pen();
                penRect.setColor(ElementBase::GetClrCadInfo());
                penRect.setWidth(1 / pPara->m_scale);
                penRect.setStyle(Qt::PenStyle::SolidLine);
                painter->setPen(penRect);
                int iSideLen = 6 / pPara->m_scale;
                QRect rectCatch(m_ptCatch.x() - iSideLen, m_ptCatch.y() - iSideLen, 2 * iSideLen, 2 * iSideLen);
                painter->drawRect(rectCatch);

                painter->setPen(oldPen);
            }
            else
            {
                if (m_bMeasure)
                {
                    QPen penHighLight = painter->pen();
                    penHighLight.setColor(QColor(245, 245, 50));
                    penHighLight.setWidth(2 / pPara->m_scale);
                    penHighLight.setStyle(Qt::PenStyle::SolidLine);
                    painter->setPen(penHighLight);
                }

                drawArc(painter, rectangle, startAngle * PARTS_PER_DEGREE, spanAngle * PARTS_PER_DEGREE);
            }
        }

        if (m_bFinished == true) {
            if (m_basePointList.count() != 0) {
                m_basePointList.clear();
            }
            if (m_basePointList.size() == 0)
            {
                auto basePointList = BaseGeoUtil::arcToPoints(ps, pe, pc, getCCW(), M_PI / 50, m_samePtAsFullCircle);
                setPoints(basePointList);

                m_elementRect.reset();
                CalcRect();
            }

            m_cDrawStep = -2;
        }
    }

    if (g_sShowNode == 1) {
        int    rect_width = 0;
        rect_width = painter->pen().width() * 2;
        if (rect_width < 6) {
            rect_width = 6;
        }
        int nDist = CadMath::ndist(ps.toPoint(), pe.toPoint());
        nDist *= pPara->m_scale;
        if (nDist > 6) {
            painter->drawRect(PointToRect(ps.toPoint(), rect_width));
            //painter->drawRect(PointToRect(pm, rect_width));
            painter->drawRect(PointToRect(pe.toPoint(), rect_width));
            //painter->drawRect(PointToRect(pc, rect_width));
        }
    }

    if (ElementBase::GetEnableEditPoint() == 1 && m_bSelected) {
        int nSelPtLen = m_listHoverPtIndex.count();
        int nPressPtLen = m_listPressPtIndex.count();

        for (int i = 0; i < 4; i++) {
            int rect_width;
            rect_width = painter->pen().width() * 4;
            if (rect_width < 12) {
                rect_width = 12;
            }
            QBrush brush = pPara->m_brush;
            brush.setStyle(Qt::SolidPattern);
            if (m_ptArcList[i].GetTechEnableStd() != -1) {
                brush.setColor(QColor("red"));
            }
            else {
                if (i == PT_ARC_MIDDLE) {
                    brush.setColor(QColor("lightgray"));
                }
                else if (i == PT_ARC_CENTER) {
                    brush.setColor(QColor("gray"));
                }
                else {
                    brush.setColor(m_crColor);
                }
            }
            painter->setBrush(brush);
            painter->fillRect(PointToRect(m_ptArcList[i].toPoint(), rect_width), brush);
            brush.setColor(QColor("#00000000"));
            painter->setBrush(brush);
            QPen tpen = painter->pen();
            tpen.setColor(ElementBase::GetClrCadWorkFrame());

            if (i == PT_ARC_CENTER) {
                continue;
            }

            for (int j = 0; j < nPressPtLen; j++) {
                if (i == m_listPressPtIndex[j] && i != PT_ARC_CENTER) {
                    if (m_cCurMouseHoverWidth != 0) {
                        rect_width = painter->pen().width() * m_cCurMouseHoverWidth;
                    }
                    QBrush brush = pPara->m_brush;
                    brush.setStyle(Qt::SolidPattern);
                    brush.setColor(QColor(0, 0, 255));
                    painter->setBrush(brush);
                    painter->fillRect(PointToRect(m_ptArcList[i].toPoint(), rect_width), brush);
                    brush.setColor(QColor("#00000000"));
                    painter->setBrush(brush);
                    tpen.setColor(QColor(255, 0, 0));
                }
            }

            for (int j = 0; j < nSelPtLen; j++) {
                if (i == m_listHoverPtIndex[j] && i != PT_ARC_CENTER) {
                    if (m_cCurMouseHoverWidth != 0) {
                        rect_width = painter->pen().width() * m_cCurMouseHoverWidth;
                    }

                    QBrush brush = pPara->m_brush;
                    brush.setStyle(Qt::SolidPattern);
                    brush.setColor(m_crColor);
                    painter->setBrush(brush);
                    painter->fillRect(PointToRect(m_ptArcList[i].toPoint(), rect_width), brush);
                    brush.setColor(QColor("#00000000"));
                    painter->setBrush(brush);
                }
            }
            painter->setPen(tpen);
            painter->drawRect(PointToRect(m_ptArcList[i].toPoint(), rect_width));
            tpen = painter->pen();
            tpen.setColor(m_crColor);
            painter->setPen(tpen);
        }
    }

    ElementBase::DrawBase(painter, pPara);
}

void ElementArc::DrawPolyline(QPainter* painter, CadPaintPara* pPara) {
    paint_para = pPara;
    if (m_nPolylineLen == 0) {
        m_nPolylineLen = GetLength();
    }
    //qDebug()<<"m_basePointList.count()"<<nLen;
    auto rect = CalcRect();

    QPoint ptLeftTop(rect.Xmin, rect.Ymin);
    QPoint ptRightBottom(rect.Xmax, rect.Ymax);

    // 获取网版幅面的标志点（将数据坐标转为屏幕显示坐标）
    ptLeftTop = pPara->m_transform.map(ptLeftTop);
    ptRightBottom = pPara->m_transform.map(ptRightBottom);
    CRectEx rcSel(ptLeftTop, ptRightBottom);
    if (pPara->m_mirror == 1)
    {
        std::swap(ptLeftTop.rx(), ptRightBottom.rx());
    }
    else if (pPara->m_mirror == 2)
    {
        std::swap(ptLeftTop, ptRightBottom);
    }
    else if (pPara->m_mirror == 3)
    {
        std::swap(ptLeftTop.ry(), ptRightBottom.ry());
    }

    int nDraw = 1;
    if (ptLeftTop.y() < 0 && ptRightBottom.y() < 0) {
        nDraw = 0;
    }
    else if (ptLeftTop.y() > pPara->machine_height_dev && ptRightBottom.y() > pPara->machine_height_dev) {
        nDraw = 0;
    }
    else if (ptLeftTop.x() < 0 && ptRightBottom.x() < 0) {
        nDraw = 0;
    }
    else if (ptLeftTop.x() > pPara->machine_width_dev && ptRightBottom.x() > pPara->machine_width_dev) {
        nDraw = 0;
    }
    if (nDraw == 1) {
        if (rcSel.Width() > 1 || rcSel.Height() > 1) {
            if (g_nSystemProcessStd == SYSTEM_PROCESS_STD_STOP) {//停止中的状态，显示图形原始颜色
                DrawPolylineNormal(painter, pPara);
            }
            else {
                //根据图形当前状态显示对应的加工状态
                if (m_cProcessStd[m_cCrdIndex] == CURVE_PROCESS_NORMAL) {//未加工图形
                    DrawPolylineNormal(painter, pPara);
                }
                else if (m_cProcessStd[m_cCrdIndex] == CURVE_PROCESS_FINISH) {
                    QPen oldPen = painter->pen();
                    QPen penFinish = painter->pen();
                    penFinish.setColor(ElementBase::GetClrFinishProcess());
                    penFinish.setWidth(1 / pPara->m_scale);
                    penFinish.setStyle(Qt::PenStyle::SolidLine);
                    painter->setPen(penFinish);

                    QVector<QPoint> tmpList;
                    int nLen = 0;
                    foreach(auto pt, m_basePointList) {
                        tmpList.append(pt.toPoint());
                        nLen++;
                    }
                    painter->drawPolyline(tmpList.data(), nLen);
                    tmpList.clear();
                }
                else if (m_cProcessStd[m_cCrdIndex] == CURVE_PROCESS_WORKING) {
                    DrawPolylineNormal(painter, pPara);
                }
                else if (m_cProcessStd[m_cCrdIndex] == CURVE_PROCESS_DISABLE) {
                    DrawPolylineNormal(painter, pPara, 1);//曲线以虚线显示
                }
            }
        }
        else {
            auto rect = CalcRect();
            QPoint centerPt = rect.CenterPoint();

            //            QPen pen = painter->pen();
            //            pen.setColor(m_crColor);
            //            pen.setWidth(1 / pPara->m_scale);
            //            painter->setPen(pen);
            painter->drawPoint(centerPt);
        }
    }
}

void ElementArc::DrawPolylineNormal(QPainter* painter, CadPaintPara* pPara, int nDisable)
{
    int nLen = m_basePointList.count();
    if (m_cTechType == TECH_NONE || m_cTechType == TECH_MOVE) {
        if (m_bSelected == false) {
            QPen pen = painter->pen();
            pen.setColor(m_crColor);
            pen.setWidth(1 / pPara->m_scale);
            painter->setPen(pen);
        }
        QVector<QPoint> tmpList;
        foreach(auto pt, m_basePointList) {
            tmpList.append(pt.toPoint());
        }
        painter->drawPolyline(tmpList.data(), nLen);
        tmpList.clear();
    }
    else {
        painter->save();
        if (m_cTechType == TECH_FAST_MOVE) {
            QPen penFastMove = painter->pen();
            penFastMove.setColor(g_clrFastMove);
            penFastMove.setWidth(1 / pPara->m_scale);

            penFastMove.setStyle(Qt::PenStyle::DashLine);
            painter->setPen(penFastMove);
        }
        else if (m_cTechType == TECH_OVERCUT) {
            QPen penOvercut = painter->pen();
            penOvercut.setColor(g_clrOvercut);
            penOvercut.setWidth(1 / pPara->m_scale);
            if (nDisable == 0) {
                penOvercut.setStyle(Qt::PenStyle::SolidLine);
            }
            else {
                penOvercut.setStyle(Qt::PenStyle::DotLine);
            }
            painter->setPen(penOvercut);
        }
        else if (m_cTechType == TECH_UNDERCUT) {
            QPen penGapcut = painter->pen();
            penGapcut.setColor(g_clrGapcut);
            penGapcut.setWidth(1 / pPara->m_scale);
            if (nDisable == 0) {
                penGapcut.setStyle(Qt::PenStyle::SolidLine);
            }
            else {
                penGapcut.setStyle(Qt::PenStyle::DotLine);
            }
            painter->setPen(penGapcut);
        }
        else if (m_cTechType == TECH_RING_CUT) {
            QPen penGapcut = painter->pen();
            penGapcut.setColor(g_clrRingCut);
            penGapcut.setWidth(1 / pPara->m_scale);
            if (nDisable == 0) {
                penGapcut.setStyle(Qt::PenStyle::SolidLine);
            }
            else {
                penGapcut.setStyle(Qt::PenStyle::DotLine);
            }
            painter->setPen(penGapcut);
        }
        else if (m_cTechType == TECH_MICRO) {
            QPen penGapcut = painter->pen();
            penGapcut.setColor(g_clrMicro);
            penGapcut.setWidth(1 / pPara->m_scale);
            if (nDisable == 0) {
                penGapcut.setStyle(Qt::PenStyle::SolidLine);
            }
            else {
                penGapcut.setStyle(Qt::PenStyle::DotLine);
            }
            painter->setPen(penGapcut);
        }
        else if (m_cTechType == TECH_FLYCUT_OFF) {
            QPen penGapcut = painter->pen();
            penGapcut.setColor(g_clrFlycutOff);
            penGapcut.setWidth(1 / pPara->m_scale);
            if (nDisable == 0) {
                penGapcut.setStyle(Qt::PenStyle::SolidLine);
            }
            else {
                penGapcut.setStyle(Qt::PenStyle::DotLine);
            }
            painter->setPen(penGapcut);
        }
        else if (m_cTechType == TECH_LEADIN || m_cTechType == TECH_LEADOUT) {
            QPen penLeader = painter->pen();
            penLeader.setColor(g_clrLeaderLine);
            penLeader.setWidth(1 / pPara->m_scale);
            if (nDisable == 0) {
                penLeader.setStyle(Qt::PenStyle::SolidLine);
            }
            else {
                penLeader.setStyle(Qt::PenStyle::DotLine);
            }
            painter->setPen(penLeader);
        }
        else if (m_cTechType == TECH_COMPENSATE) {
            QPen penLeader = painter->pen();
            penLeader.setColor(g_clrLeaderLine);
            penLeader.setWidth(1 / pPara->m_scale);
            if (nDisable == 0) {
                penLeader.setStyle(Qt::PenStyle::SolidLine);
            }
            else {
                penLeader.setStyle(Qt::PenStyle::DotLine);
            }
            painter->setPen(penLeader);
        }
        else {
            QPen penLeader = painter->pen();
            penLeader.setColor(g_clrLeaderLine);
            penLeader.setWidth(1 / pPara->m_scale);
            if (nDisable == 0) {
                penLeader.setStyle(Qt::PenStyle::SolidLine);
            }
            else {
                penLeader.setStyle(Qt::PenStyle::DotLine);
            }
            painter->setPen(penLeader);
        }
        QVector<QPoint> tmpList;
        foreach(auto pt, m_basePointList) {
            tmpList.append(pt.toPoint());
        }
        painter->drawPolyline(tmpList.data(), nLen);
        tmpList.clear();
        painter->restore();
    }

    if (m_bHighLight)
    {
        QPen oldPen = painter->pen();
        QPen penRect = painter->pen();
        penRect.setColor(ElementBase::GetClrCadInfo());
        penRect.setWidth(1 / pPara->m_scale);
        penRect.setStyle(Qt::PenStyle::SolidLine);
        painter->setPen(penRect);
        int iSideLen = 6 / pPara->m_scale;
        QRect rectCatch(m_ptCatch.x() - iSideLen, m_ptCatch.y() - iSideLen, 2 * iSideLen, 2 * iSideLen);
        painter->drawRect(rectCatch);

        painter->setPen(oldPen);
    }
}

void ElementArc::DrawArc(QPainter* painter, CadPaintPara* pPara, MoveType moveType, MPoint ptStart, MPoint ptCenter, MPoint ptEnd, MPoint ptMiddle)
{
    auto pm = ptMiddle;
    auto pc = ptCenter;
    auto ps = ptStart;
    auto pe = ptEnd;

    QMutexLocker lock(&this->_mutex);

    auto basePointList = BaseGeoUtil::arcToPoints(ps, pe, pc, getCCW(), M_PI / 50);

    int nLen = basePointList.count();
    QVector<QPoint> tmpList;
    foreach(auto pt, basePointList) {
        tmpList.append(pt.toPoint());
    }

    setPainter(painter, pPara, m_crColor, m_cTechType);
    painter->drawPolyline(tmpList.data(), nLen);

    tmpList.clear();
    basePointList.clear();

    return;
}

void ElementArc::WriteDataFile(QDataStream& dFile)
{
    ElementBase::WriteDataFile(dFile);

    if (g_nWriteVersion >= 1) {
        dFile << m_iDrawArcType;
        dFile << m_cDrawStep;
        m_ptArcList[PT_ARC_START].WriteDataFile(dFile);
        m_ptArcList[PT_ARC_END].WriteDataFile(dFile);
        m_ptArcList[PT_ARC_MIDDLE].WriteDataFile(dFile);
        m_ptArcList[PT_ARC_CENTER].WriteDataFile(dFile);
        dFile << m_nRadius;
        dFile << m_bCCW;
        dFile << m_dAngleStart;
        dFile << m_dAngleEnd;
        dFile << m_samePtAsFullCircle;
    }
}

void ElementArc::ReadDataFile(QDataStream& dFile)
{
    ElementBase::ReadDataFile(dFile);
    if (g_nReadVersion >= 1) {
        dFile >> m_iDrawArcType;
        dFile >> m_cDrawStep;
        m_ptArcList[PT_ARC_START].ReadDataFile(dFile);
        m_ptArcList[PT_ARC_END].ReadDataFile(dFile);
        m_ptArcList[PT_ARC_MIDDLE].ReadDataFile(dFile);
        m_ptArcList[PT_ARC_CENTER].ReadDataFile(dFile);
        dFile >> m_nRadius;
        dFile >> m_bCCW;
        dFile >> m_dAngleStart;
        dFile >> m_dAngleEnd;
        dFile >> m_samePtAsFullCircle;
        m_bFinished = true;
        m_cDrawStep = -1;
    }
}

void ElementArc::DrawTemplate(QPainter* painter, CadPaintPara* pPara)
{
}

void ElementArc::DrawFirstPoint(QPainter* painter) {
    QColor rect_color = painter->pen().color();     //让 painter 用新的画笔来绘制
    int    rect_width = painter->pen().width() * 3;

    QPainterPath path;
    MPoint ptStart = getStart();
    if (m_leaderInList.count() != 0) {
        ptStart = m_leaderInList[0]->GetFirstPoint();
    }

    path.addEllipse(ElementBase::PointToRect(ptStart.toPoint(), rect_width));
    QBrush brush = paint_para->m_brush;
    brush.setStyle(Qt::SolidPattern);
    brush.setColor(g_clrStartPoint);
    painter->setBrush(brush);
    painter->drawPath(path);

    brush.setColor(QColor("#00000000"));
    painter->setBrush(brush);
}

void ElementArc::DrawNumber(QPainter* painter, QString str, CadPaintPara* pPara) {
    QPoint ptStart = getStart().toPoint();
    if (m_leaderInList.count() != 0) {
        ptStart = m_leaderInList[0]->GetFirstPoint().toPoint();
    }
    QPoint pos = pPara->m_transform.map(ptStart);
    pos.setY(pos.y());
    pos.setX(pos.x());
    painter->save();        //缓存之前的缩放与平移效果
    painter->resetMatrix(); //将当前的缩放平移矩阵恢复为单位矩阵（可以理解为从微米坐标变成了都是像素坐标）
    painter->drawText(pos, str); //绘制字体
    painter->restore();     //重新使用之前的坐标系，即切换为微米坐标系
}

void ElementArc::DrawNumber_sort(QPainter* painter, QString str, CadPaintPara* pPara)
{
    QPoint ptStart = getStart().toPoint();
    if (m_leaderInList.count() != 0) {
        ptStart = m_leaderInList[0]->GetFirstPoint().toPoint();
    }
    QPoint pos = pPara->m_transform.map(ptStart);
    pos.setY(pos.y());
    pos.setX(pos.x());
    painter->save();        //缓存之前的缩放与平移效果
    QPen pen = painter->pen();
    pen.setColor(QColor("red"));
    painter->setPen(pen);
    painter->resetMatrix(); //将当前的缩放平移矩阵恢复为单位矩阵（可以理解为从微米坐标变成了都是像素坐标）
    painter->drawText(pos, str); //绘制字体
    painter->restore();     //重新使用之前的坐标系，即切换为微米坐标系
}

void ElementArc::DrawArrow(QPainter* painter, QColor color, CadPaintPara* pPara)
{
    int nLen = m_basePointList.size();
    if (nLen < 2) {
        return;
    }

    if (m_cTechType == TECH_UNDERCUT) {
        return;
    }
    if (pPara->m_scale < 1.25 * 0.00001) {
        return;
    }

    if (!(m_elementRect.has_value())) {
        return;
    }
    CRectEx rect = m_elementRect.value();
    int nHeight = rect.Height();
    int nWidth = rect.Width();
    nHeight *= pPara->m_scale;
    nWidth *= pPara->m_scale;
    int nMin = nHeight < nWidth ? nHeight : nWidth;
    if (nMin == 0) {
        nMin = nHeight > nWidth ? nHeight : nWidth;
    }
    if (nMin < 60) {
        return;
    }

    int i = nLen / 2;
    //    for (int i = 1; i < nLen; i++)
    if (true)
    {
        CLineEx m_Line(m_basePointList[i - 1].toPoint(), m_basePointList[i].toPoint());

        SDPoint apt1, apt2, apt3;
        short signx, signy;
        double kp;
        SDPoint point, point1, point2;

        double L = 12 / pPara->m_scale;//箭头长度(像素点数)

        //画箭头
        //        double tx = (m_Line.pt1.x + m_Line.pt2.x)*0.5;
        //        double ty = (m_Line.pt1.y + m_Line.pt2.y)*0.5;
        //        apt1 = SDPoint((tx),(ty));

        apt1 = m_Line.pt1;
        apt2 = m_Line.pt2;

        signx = signy = 1;
        if (apt2.x < apt1.x)	signx = -1;
        if (apt2.y < apt1.y)	signy = -1;

        apt3 = apt2;

        if (apt1.X_um() == apt2.X_um()) {
            double angle;
            point = apt3;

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

            point1 = SDPoint(((apt3.x - signx * L * sin(angle + PI / 6) / DATA_UNIT)), ((apt3.y - signy * L * cos(angle + PI / 6) / DATA_UNIT)));
            point2 = SDPoint(((apt3.x + signx * L * sin(PI / 6 - angle) / DATA_UNIT)), ((apt3.y - signy * L * cos(PI / 6 - angle) / DATA_UNIT)));
            painter->drawLine(QPoint(point.X_um(), point.Y_um()), QPoint(point1.X_um(), point1.Y_um()));
            painter->drawLine(QPoint(point.X_um(), point.Y_um()), QPoint(point2.X_um(), point2.Y_um()));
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

                point1 = SDPoint(((apt3.x - signx * L * cos(PI / 6 - angle) / DATA_UNIT)), ((apt3.y + signy * L * sin(PI / 6 - angle) / DATA_UNIT)));
                point2 = SDPoint(((apt3.x - signx * L * cos(PI / 6 + angle) / DATA_UNIT)), ((apt3.y - signy * L * sin(PI / 6 + angle) / DATA_UNIT)));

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

                point1 = SDPoint(((apt3.x - signx * L * sin(angle + PI / 6) / DATA_UNIT)), ((apt3.y - signy * L * cos(angle + PI / 6) / DATA_UNIT)));
                point2 = SDPoint(((apt3.x + signx * L * sin(PI / 6 - angle) / DATA_UNIT)), ((apt3.y - signy * L * cos(PI / 6 - angle) / DATA_UNIT)));
                painter->drawLine(QPoint(point.X_um(), point.Y_um()), QPoint(point1.X_um(), point1.Y_um()));
                painter->drawLine(QPoint(point.X_um(), point.Y_um()), QPoint(point2.X_um(), point2.Y_um()));
            }
        }
    }
    ElementBase::DrawArrow(painter, color, pPara);
}

void ElementArc::DrawSmallImage(QImage& tImage) {
}

void ElementArc::HighLightElement(bool bHighLight, int iNodexIndex, MPoint ptCatch)
{
    ElementBase::HighLightElement(bHighLight, iNodexIndex, ptCatch);
}

//移动绘制
void ElementArc::DrawMove(QPainter* painter, int offsetx, int offsety)
{
    if (offsetx == 0 && offsety == 0)
    {
        return;
    }

    auto pts = getPoints();

    if (pts.size() == 0)
    {
        MPoint ptStart = getStart();
        MPoint ptCenter = getCenter();
        MPoint ptEnd = getEnd();
        MPoint ptMiddle = getMiddle();

        ptStart.rx() += offsetx;
        ptStart.ry() += offsety;
        ptCenter.rx() += offsetx;
        ptCenter.ry() += offsety;
        ptEnd.rx() += offsetx;
        ptEnd.ry() += offsety;
        ptMiddle.rx() += offsetx;
        ptMiddle.ry() += offsety;

        DrawArc(painter, paint_para, MoveType::MOVE, ptStart, ptCenter, ptEnd, ptMiddle);
    }
    else
    {
        int nLen = pts.size();

        QVector<QPoint> qPts;
        for (int i = 0; i < nLen; i++) {
            auto pt = pts[i];

            int px = pt.x() + offsetx;
            int py = pt.y() + offsety;

            qPts.push_back(QPoint(px, py));
        }

        DrawArcByPts(painter, paint_para, m_crColor, m_cTechType, qPts);
    }

    ElementBase::DrawMove(painter, offsetx, offsety);
}

//旋转绘制
void ElementArc::DrawRotate(QPainter* painter, int cx, int cy, double angle, bool ccw)
{
    if (abs(angle) < 1e-6)
    {
        return;
    }

    auto pts = getPoints();

    if (pts.size() == 0)
    {
        MPoint ptStart = getStart();
        MPoint ptCenter = getCenter();
        MPoint ptEnd = getEnd();
        MPoint ptMiddle = getMiddle();

        MPoint s = ptStart;
        MPoint c = ptCenter;
        MPoint e = ptEnd;
        MPoint m = ptMiddle;

        rotateArc(cx, cy, angle, ccw, s, m, e, c);

        DrawArc(painter, paint_para, MoveType::ROTATE, s, c, e, m);
    }
    else
    {
        int nLen = pts.size();

        QVector<QPoint> qPts;
        for (int i = 0; i < nLen; i++) {
            auto pt = pts[i];

            double px;
            double py;
            BaseGeoUtil::rotateOldStyle(pt.x(), pt.y(), cx, cy, angle, px, py);

            qPts.push_back(QPoint(px, py));
        }

        DrawArcByPts(painter, paint_para, m_crColor, m_cTechType, qPts);
    }
}

//缩放绘制
void ElementArc::DrawDrag(QPainter* painter, double ratiox, double ratioy, int cx, int cy)
{
    double tol = 1e-6;
    if (abs(ratiox - 1.0) < tol && abs(ratioy - 1.0) < tol)
    {
        return;
    }

    auto pts = getPoints();

    if (pts.size() == 0)
    {
        MPoint ptStart = getStart();
        MPoint ptCenter = getCenter();
        MPoint ptEnd = getEnd();
        MPoint ptMiddle = getMiddle();

        QList<MPoint> ptList;
        int nLen;
        ptList.append(ptStart);
        ptList.append(ptCenter);
        ptList.append(ptEnd);
        ptList.append(ptMiddle);

        nLen = ptList.size();
        for (int i = 0; i < nLen; i++) {
            MPoint pt1 = ptList.at(i);
            int tx = int((pt1.x() - cx) * ratiox + cx);
            int ty = int((pt1.y() - cy) * ratioy + cy);

            ptList[i] = MPoint(tx, ty);
        }

        ptStart = ptList[0];
        ptCenter = ptList[1];
        ptEnd = ptList[2];
        ptMiddle = ptList[3];

        DrawArc(painter, paint_para, MoveType::SCALE, ptStart, ptCenter, ptEnd, ptMiddle);
    }
    else
    {
        int nLen = pts.size();

        QVector<QPoint> qPts;
        for (int i = 0; i < nLen; i++) {
            MPoint pt1 = pts.at(i);
            int tx = int((pt1.x() - cx) * ratiox + cx);
            int ty = int((pt1.y() - cy) * ratioy + cy);

            qPts.push_back(QPoint(tx, ty));
        }

        DrawArcByPts(painter, paint_para, m_crColor, m_cTechType, qPts);
    }

    return;
}

void ElementArc::DrawGluePoint(QPainter* painter, CadPaintPara* pPara)
{
    if (g_sShowEquidisPoint == 1) {
        int nLen = m_ComparePoint.count();
        QPen pen = painter->pen();
        pen.setColor(m_crColor);
        pen.setWidth(1 / pPara->m_scale);
        painter->setPen(pen);
        for (int i = 0; i < nLen; i++) {
            int    rect_width = painter->pen().width() * 3;
            if (m_ComparePoint[i].m_nPtType != 0) {
                painter->drawEllipse(ElementBase::PointToRect(m_ComparePoint[i].get_point_value(0).toPoint(), rect_width));
            }
        }
    }
    else if (g_nSimulateState == 1) {
        int nLen = m_ComparePoint.count();

        for (int i = 0; i < nLen; i++) {
            QPen tPen = painter->pen();     //让 painter 用新的画笔来绘制
            tPen.setColor(g_clrSimulateProcess);
            painter->setPen(tPen);
            if (m_ComparePoint[i].m_nPtType != 0) {
                if (m_ComparePoint[i].m_PoinIdList[0] <= g_nCurPointIndex && m_cTechType != TECH_FAST_MOVE)
                    painter->drawPoint(m_ComparePoint[i].get_point_value(0).toPoint());
            }
        }
    }
}

CRectEx ElementArc::CalcRect(int nType)
{
    if (nType != m_nCalcRectWithoutTech) {
        m_elementRect.reset();
        m_nCalcRectWithoutTech = nType;
    }

    if (m_elementRect.has_value())
    {
        return m_elementRect.value();
    }

    CRectEx rect = BaseGeoUtil::CalcRect(this);

    m_elementRect = rect;
    CRectEx rcBase = ElementBase::CalcRect(nType);
    rect = rcBase.UnionRect(rect, rcBase);
    m_elementRect = rect;

    return m_elementRect.value();
}

void ElementArc::SetDrawPen(QString strPen, short nLayer)
{
    m_cLayer = nLayer;
    m_crColor = QColor(strPen);
}

//判断方框是否在曲线内部
bool ElementArc::IsIncludeRect(CRectEx& tRect)
{
    bool bRes = false;

    return bRes;
}

//判断点是否再闭合曲线内
bool ElementArc::IsPtInCurve(MPoint point)
{
    bool bRes = false;
    return bRes;
}

/**
 * @brief Curve::IsPtOnCurve 判断点是否再曲线上
 * @param point 用于判断的目标点
 * @param ppt
 * @return 0.不在曲线上  1.在曲线上
 */
int ElementArc::IsPtOnCurve(MPoint point, MPoint& ppt)
{
    int nRes = -1;
    return nRes;
}

//随机取一个节点
MPoint ElementArc::GetRandPoint() {
    MPoint pt;
    return pt;
}

//判断鼠标是否点击在节点上,参数2.图形内图元索引，3.图元内节点索引
bool ElementArc::IsRectSelDrawNode(CRectEx rcSel, int& nPtIndex)
{
    if (ElementBase::GetEnableEditPoint() != 1) {
        //判断点是否在方框内
        bool bRes = false;
        m_bCurveNode = bRes;
        int nLen = m_basePointList.size();
        m_listHoverPtIndex.clear();
        for (int i = 0; i < nLen; i++) {
            bRes = rcSel.PtInRect(m_basePointList[i].toPoint());
            if (bRes) {
                nPtIndex = i;
                m_ptMouseCurveNode = m_basePointList[i];
                m_listHoverPtIndex.append(i);
            }
        }
        if (m_listHoverPtIndex.count() != 0) {
            bRes = true;
            m_bCurveNode = bRes;
        }
        return bRes;
    }

    if (ElementBase::GetEnableEditPoint() == 1) {
        //判断点是否在方框内
        bool bRes = false;
        m_bCurveNode = bRes;
        m_listHoverPtIndex.clear();

        for (int i = 0; i < 4; i++) {
            bRes = rcSel.PtInRect(m_ptArcList[i].toPoint());
            if (bRes) {
                nPtIndex = i;
                m_ptMouseCurveNode = m_ptArcList[i];
                m_listHoverPtIndex.append(i);
            }
        }

        if (m_listHoverPtIndex.count() != 0) {
            bRes = true;
            m_bCurveNode = bRes;
        }
        return bRes;
    }

    return false;
}

/** 获取曲线长度
 * @brief ElementArc::GetLength
 * @return
 */
unsigned int ElementArc::GetLength()
{
    unsigned int nLength = 0;
    double spanAngle = m_dAngleStart - m_dAngleEnd;
    spanAngle = qAbs(spanAngle);
    double dCircleLen = 2 * PI * getRadius();
    nLength = dCircleLen * spanAngle / 360;
    return nLength;
}

//变换(平移、旋转、缩放、镜向)
void ElementArc::TransMove(int offsetx, int offsety)
{
    if (offsetx == 0 && offsety == 0)
    {
        return;
    }

    m_bFinished = false;
    auto ps = getStart();
    auto pm = getMiddle();
    auto pe = getEnd();
    auto pc = getCenter();

    setDirty(true);

    MPoint pt{};
    pt = ps;
    pt.setX(ps.x() + offsetx);
    pt.setY(ps.y() + offsety);
    setStart(pt);

    pt = pm;
    pt.setX(pm.x() + offsetx);
    pt.setY(pm.y() + offsety);
    setMiddle(pt);

    pt = pe;
    pt.setX(pe.x() + offsetx);
    pt.setY(pe.y() + offsety);
    setEnd(pt);

    pt = pc;
    pt.setX(pc.x() + offsetx);
    pt.setY(pc.y() + offsety);
    setCenter(pt);

    //double d = BaseGeoUtil::ptToPtDist(getStart(), getCenter());
    //setRadius(d);
    m_bFinished = true;
    m_cDrawStep = -1;

    ElementBase::TransMove(offsetx, offsety);

    QVector<MPoint> basePointList;
    for (auto pt : m_basePointList)
    {
        pt.setX(pt.x() + offsetx);
        pt.setY(pt.y() + offsety);
        basePointList.push_back(pt);
    }
    setPoints(basePointList);

    m_elementRect.reset();
    CalcRect();

    setDirty(false);
}

void ElementArc::TransDrag(double ratiox, double ratioy, int x, int y)
{
    double tol = 1e-6;
    double one = 1.0;
    if (abs(ratiox - one) < tol && abs(ratioy - one) < tol)
    {
        return;
    }

    int nLen;

    auto ps = getStart();
    auto pm = getMiddle();
    auto pe = getEnd();
    auto pc = getCenter();

    QList<MPoint> ptList;
	ptList.append(ps);
	ptList.append(pc);
	ptList.append(pe);
	ptList.append(pm);

    MxPoint scaleCenter{ x,y };

	nLen = ptList.size();
	for (int i = 0; i < nLen; i++) 
    {
		MPoint pt = ptList.at(i);
        MxPoint scaledPt = BaseGeoUtil::scaleByCenter(pt, scaleCenter, ratiox, ratioy);
        ptList[i] = scaledPt;
	}

    double scaleTol = 1e-6;

    if (abs(ratiox - ratioy) < scaleTol)
    {
        MxPoint newPS = ptList[0];
        MxPoint newPC = ptList[1];
        MxPoint newPE = ptList[2];
        MxPoint newPM = ptList[3];

        double d1 = BaseGeoUtil::ptToPtDist(newPS, newPC);
        double ratio = d1 / m_nRadius;
        double d2 = BaseGeoUtil::ptToPtDist(newPE, newPC);

        int pcx = pc.x();
        int pcy = pc.y();

        setDirty(true);
        setStart(newPS);
        setCenter(newPC);
        setEnd(newPE);
        setMiddle(newPM);
        setRadius(m_nRadius * ratiox);

        QVector<MPoint> basePointList;
        for (const auto& pt : m_basePointList)
        {
            MxPoint scaledPt = BaseGeoUtil::scaleByCenter(pt, scaleCenter, ratiox, ratioy);
            basePointList.push_back(scaledPt );
        }

        setPoints(basePointList);

        m_elementRect.reset();
        CalcRect();

        setDirty(false);
    }
    else
    {
        auto newPS = ptList[0];
        auto newPE = ptList[2];

        MxPoint newPC;
        MxPoint newPM;
        int newR = std::fmax(ratiox, ratioy) * m_nRadius;
        BaseGeoUtil::calcArcPCPM(newPS, newPE, m_bCCW, newR, newPC, newPM);

        setDirty(true);
        setStart(newPS);
        setCenter(newPC);
        setEnd(newPE);
        setMiddle(newPM);
        setRadius(newR);

        double tolPtToArc = g_base_tol_20;
        std::vector<MxPoint> pts = BaseGeoUtil::arcToPointsStdByTol(newPC, newR, newPS, newPE, m_bCCW, tolPtToArc, m_samePtAsFullCircle);
        QVector<MxPoint> basePointList = QVector<MxPoint>::fromStdVector(pts);
        setPoints(basePointList);

        m_elementRect.reset();
        CalcRect();

        setDirty(false);
    }
}

void ElementArc::TransRotate(int cx, int cy, double angle, bool ccw)
{
    double tol = 1e-6;
    if (abs(angle) < tol)
    {
        return;
    }

    auto s = getStart();
    auto m = getMiddle();
    auto e = getEnd();
    auto c = getCenter();

    //qDebug() << "b4, rotating pt: (" << cx / DATA_UNIT << ", " << cy / DATA_UNIT << ")";
    //BaseGeoUtil::printArc(s, m, e, c, angle);

    rotateArc(cx, cy, angle, ccw, s, m, e, c);

    setDirty(true);
    setCenter(c);
    setStart(s);
    setEnd(e);
    setMiddle(m);
    setDirty(false);

    //    m_bFinished = true;
    //    m_cDrawStep = -1;
    update_new_data();

    ElementBase::TransRotate(cx, cy, angle, ccw);
    //qDebug() << "af:" << angle;
    //BaseGeoUtil::printArc(s, m, e, c, angle);

//    QVector<MPoint> basePointList;
//    for (auto pt : m_basePointList)
//    {
//        double px;
//        double py;
//        BaseGeoUtil::rotateOldStyle(pt.x(), pt.y(), cx, cy, angle, px, py);

//        basePointList.push_back(MPoint(px, py));
//    }
//    setPoints(basePointList);

    m_elementRect.reset();
    CalcRect();
}

void ElementArc::TransDir()
{
    MPoint pt = getStart();
    setStart(getEnd());
    setEnd(pt);
    setCCW(!getCCW());
    m_bFinished = true;
    m_cDrawStep = -1;

    m_elementRect.reset();
    CalcRect();

    ElementBase::TransDir();
}

int ElementArc::mousePressEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList)
{
    MPoint curPos = ptLogic;//paint_para->m_transform.inverted().map(event->pos());
    if (true) {
        if (m_cDrawStep == -1) {
            if (m_iDrawArcType == 0)
            {
                setStart(curPos);
                setMiddle(curPos);
                m_cDrawStep = 0;
            }
            else
            {
                setCenter(curPos);
                m_cDrawStep = 20;
            }
        }
        else if (m_cDrawStep == 0)
        {
            if (m_iDrawArcType == 1)
            {
                //setCenter(curPos);
                setStart(curPos);
                double d = BaseGeoUtil::ptToPtDist(getStart(), getCenter());
                setRadius(d);
            }

            m_cDrawStep = 10;
        }
        else if (m_cDrawStep == 1)
        {
            auto pm = getMiddle();
            auto pc = getCenter();
            auto ps = getStart();
            auto pe = getEnd();
            int r = getRadius();

            //bool ok = BaseGeoUtil::adjustEndByStart(ps, pc, pe);
            MPoint newPS;
            bool ok = BaseGeoUtil::adjustPtByR(ps, pc, r, newPS);
            setStart(newPS);

            MPoint newPE;
            ok = BaseGeoUtil::adjustPtByR(pe, pc, r, newPE);
            if (qAbs(newPE.x() - getStart().x()) > 5 && qAbs(newPE.y() - getStart().y()) > 5) {
                setEnd(newPE);

                // calc clock
                {
                    bool ccw = false;
                    int r0 = 0;
                    CRectEx rect = BaseGeoUtil::CalcRectCCWR(ps, pm, pe, pc, r0, ccw);

                    setCCW(ccw);
                }

                int r0;
                MPoint mid = getMiddle();
                ok = BaseGeoUtil::calcArcMidPtAndR(getStart(), getEnd(), pc, m_bCCW, mid, r0);
                setMiddle(mid);

                this->m_bFinished = true;
                m_cDrawStep = -1;
                setDirty(false);
            }
            else {
                m_cDrawStep = 10;
            }
        }
    }
    return 0;
}

int ElementArc::mouseMoveEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
    MPoint curPos = ptLogic;//paint_para->m_transform.inverted().map(event->pos());
    if (ElementBase::GetEnableEditPoint() == 1)
    {
        setDirty(true);

        if (m_listPressPtIndex.count() != 0)
        {
            int tIndex = 0;
            MoveEditPoint(tIndex, curPos);
            foreach(auto nIndex, m_listPressPtIndex)
            {
                if (nIndex == PT_ARC_START || nIndex == PT_ARC_END || nIndex == PT_ARC_MIDDLE) {
                    //表示移动的是圆弧起点或终点
                    m_bFinished = true;
                    m_cDrawStep = -1;
                    setDirty(false);
                    return 1;
                }
            }
        }

        setDirty(false);
    }

    return 0;
}

int ElementArc::mouseReleaseEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
    //    Q_UNUSED(event)
    MPoint curPos = ptLogic;//paint_para->m_transform.inverted().map(event->pos());

    int nRes = 0;
    if (ElementBase::GetEnableEditPoint() == 1)
    {
        setDirty(true);

        int nLen = 4;
        foreach(auto nIndex, m_listPressPtIndex) {
            if (nIndex == 0 || nIndex == nLen - 1) {
                //表示移动的是最后一个节点
                //m_listPressPtIndex.clear();
                return 1;
            }
        }

        int r = 0;
        auto mid = m_ptArcList[PT_ARC_MIDDLE];
        bool ok = BaseGeoUtil::calcArcMidPtAndR(getStart(), getEnd(), getCenter(), m_bCCW, mid, r);
        setMiddle(mid);
        if (m_listPressPtIndex.count() == 0) {
            nRes = -1;
        }
        //m_listPressPtIndex.clear();
        setDirty(false);
        return nRes;
    }

    return 0;
}

void ElementArc::hoverMoveEvent(QHoverEvent* event, MPoint ptLogic, QList<MPoint>& ptList)
{
    MPoint curPos = ptLogic;//paint_para->m_transform.inverted().map(event->pos());
    if (m_cDrawStep == 20) {
        if (m_iDrawArcType == 1)
        {
            m_cDrawStep = 0;
        }
    }
    if (m_cDrawStep == 0)
    {
        setMiddle(curPos);
    }
    else if (m_cDrawStep == 1)
    {
        setEnd(curPos);
    }
    else if (m_cDrawStep == 10) {//解决鼠标第二次抬起时会把圆弧终点进行赋值，导致动态显示绘制圆弧异常显示优弧
        auto mid = getMiddle();
        int nX = qAbs(curPos.x() - mid.x());
        int nY = qAbs(curPos.y() - mid.y());

        if (nX > DATA_UNIT * 0.1 && nY > DATA_UNIT * 0.1) {
            setEnd(curPos);
            m_cDrawStep = 1;
        }
    }
}

// 用于吸附捕捉(snap)，或悬停选中（hover)
int ElementArc::IsLineCrossCurve(CLineEx line)
{
    if (ElementBase::GetEnableEditPoint() != 1 || true) {
        QList<CLineEx> t_BaseLineList;
        int nLen = m_basePointList.size();
        for (int i = 1; i < nLen; i++)
        {
            CLineEx tmpline(m_basePointList[i - 1].toPoint(), m_basePointList[i].toPoint());
            t_BaseLineList.append(tmpline);
        }

        foreach(auto tline, t_BaseLineList) {
            if (CadMath::IsACross(line, tline)) {
                t_BaseLineList.clear();
                //            qDebug()<<"鼠标经过多线段";
                return 1;
            }
        }
        t_BaseLineList.clear();
        return -1;
    }

    return -1;
}

int ElementArc::CatchOnElement(CRectEx rt, QTransform screenTrans, MPoint* ptCross)
{
    MPoint ptMouse;
    ptMouse.setX(rt.Xmin + (rt.Xmax - rt.Xmin) / 2);
    ptMouse.setY(rt.Ymin + (rt.Ymax - rt.Ymin) / 2);

    int w = rt.Width();

    // rect is close to the start point
    auto ps = getStart();
    double distToPS = BaseGeoUtil::ptToPtDist(ptMouse, ps);
    if (abs(distToPS) < w)
    {
        ptCross->setX(ps.x());
        ptCross->setY(ps.y());
        return 0;
    }

    // rect is close to the end point
    auto pe = getEnd();
    double distToPE = BaseGeoUtil::ptToPtDist(ptMouse, pe);
    if (abs(distToPE) < w)
    {
        ptCross->setX(pe.x());
        ptCross->setY(pe.y());
        return 0;
    }

    int iPtIndex = -1;
    MxPoint nearestPt;
    double dLen = 0;
    bool bRet = BaseGeoUtil::calcNearestPtOnArc(ptMouse, m_ptArcList[PT_ARC_START], m_ptArcList[PT_ARC_END], m_ptArcList[PT_ARC_CENTER],
        m_nRadius, m_bCCW, nearestPt, dLen);

    if (bRet && dLen < w)
    {
        if (ptCross != nullptr)
        {
            memcpy(ptCross, &nearestPt, sizeof(MPoint));
            iPtIndex = 0;
        }
    }

    return iPtIndex;
}

MPoint ElementArc::GetFirstPoint() const
{
    return getStart();
}

MPoint ElementArc::GetLastPoint() const
{
    return getEnd();
}

void ElementArc::SetFirstPoint(MPoint pt)
{
}

void ElementArc::SetLastPoint(MPoint pt)
{
}

double ElementArc::GetCurveLen() const
{
    double sumLen = 0;

    int nLen = m_basePointList.count();
    for (int i = 0; i < nLen - 1; i++) {
        sumLen += CadMath::ndist(m_basePointList[i].toPoint(), m_basePointList[i + 1].toPoint());
    }

    return sumLen;
}

int ElementArc::GetCurvePulLen(double dPul) const
{
    int sumLen = 0;

    int nLen = m_basePointList.count();
    for (int i = 0; i < nLen - 1; i++) {
        int mslen = 0;
        mslen = CadMath::ndist(m_basePointList[i].toPoint(), m_basePointList[i + 1].toPoint());
        int nPullen = mslen * 0.001 * dPul;
        sumLen += nPullen;
    }

    return sumLen;
}

void ElementArc::XMirror(int x) {
    int nLen = 4;
    for (int i = 0; i < nLen; i++) {
        int tlen = m_ptArcList[i].x() - x;
        int tx = m_ptArcList[i].x() - 2 * tlen;
        m_ptArcList[i].setX(tx);
    }
    m_elementRect.reset();
    m_bCCW = !m_bCCW;
    update_new_data();
}

void ElementArc::YMirror(int y) {
    int nLen = 4;
    for (int i = 0; i < nLen; i++) {
        int tlen = m_ptArcList[i].y() - y;
        int ty = m_ptArcList[i].y() - 2 * tlen;
        m_ptArcList[i].setY(ty);
    }
    m_elementRect.reset();

    m_bCCW = !m_bCCW;
    update_new_data();
}

void ElementArc::XMirrorLayer(int x, unsigned char cLayer)
{
    if (cLayer != cLayer) {
        return;
    }
    int nLen = 4;
    for (int i = 0; i < nLen; i++) {
        int tlen = m_ptArcList[i].x() - x;
        int tx = m_ptArcList[i].x() - 2 * tlen;
        m_ptArcList[i].setX(tx);
    }
    m_elementRect.reset();
    m_bCCW = !m_bCCW;
    update_new_data();
}

void ElementArc::YMirrorLayer(int y, unsigned char cLayer)
{
    if (cLayer != cLayer) {
        return;
    }
    int nLen = 4;
    for (int i = 0; i < nLen; i++) {
        int tlen = m_ptArcList[i].y() - y;
        int ty = m_ptArcList[i].y() - 2 * tlen;
        m_ptArcList[i].setY(ty);
    }
    m_elementRect.reset();

    m_bCCW = !m_bCCW;
    update_new_data();
}

ElementArc* ElementArc::Clone(void)
{
    ElementArc* pNewArc = new ElementArc();
    pNewArc->setStart(getStart());
    pNewArc->setMiddle(getMiddle());
    pNewArc->setEnd(getEnd());
    pNewArc->setCenter(getCenter());
    pNewArc->setRadius(getRadius());
    pNewArc->setCCW(getCCW());
    pNewArc->setSamePtAsFullCircle(getSamePtAsFullCircle());

    QVector<MPoint> basePointList;
    for (auto pt : m_basePointList)
    {
        basePointList.push_back(pt);
    }
    pNewArc->setPoints(basePointList);

    CloneBase(pNewArc);
    pNewArc->m_bFinished = true;
    pNewArc->m_cDrawStep = -1;
    return pNewArc;
}

int ElementArc::GetAllPoint(QList<MPoint>& tPtList)
{
    int nLen = m_basePointList.size();
    for (int i = 0; i < nLen; i++) {
        MPoint pt = m_basePointList[i];
        if (m_cTechType != TECH_RING_CUT) {
            pt.SetEnableEquidis(1);
        }
        else {
            pt.SetEnableEquidis(0);
        }
        //pt.SetRadius(m_nRadius);
        tPtList.append(pt);
    }
    return  nLen;
}

int ElementArc::GetCatchPoint(QList<MPoint>& tPtList)
{
    int nLen = 4;
    for (int i = 0; i < nLen; i++) {
        tPtList.append(m_ptArcList[i]);
    }

    ElementBase::GetCatchPoint(tPtList);

    return  nLen;
}

int ElementArc::GetAllFeedPoint(QList<MPoint>& tPtList, QList<int>& tFlagList)
{
    int nSumDis = 0;
    int nLen = m_basePointList.size();
    int nCount = 0;

    if (nLen > 0) {
        tPtList.append(m_basePointList[0]);
        tFlagList.append(0);

        nCount++;
        for (int i = 1; i < nLen; i++) {
            double dis = 0;
            double tangleArc = 3.1415926;
            CadMath::DistancePP(m_basePointList[i - 1].toPoint(), m_basePointList[i].toPoint(), dis);
            if ((i + 1) < nLen) {
                tangleArc = CadMath::CalculateAngleLL(m_basePointList[i - 1].x(), m_basePointList[i - 1].y(),
                    m_basePointList[i].x(), m_basePointList[i].y(), m_basePointList[i + 1].x(), m_basePointList[i + 1].y());
            }
            double  tangle = CadMath::RadianToAngle(tangleArc);
            tangle = qAbs(tangle);
            if (dis < 10 && i < nLen - 1 /*&&tangle>30*/) {
                m_basePointList.removeAt(i);
                i--;
                nLen--;
            }
            else {
                tPtList.append(m_basePointList[i]);

                //角度变化小于70度
                if (tangle < 70) {
                    nSumDis += dis;
                    tFlagList.append(0);
                }
                else {
                    if (nSumDis < g_dSmallSize * DATA_UNIT) {
                        tFlagList.append(1);
                    }
                    else {
                        tFlagList.append(0);
                    }
                    nSumDis = 0;
                }
                nCount++;
            }
        }
    }
    return  nCount;
}

int ElementArc::GetAllFeedPoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList)
{
    int nSumDis = 0;
    int nGluePointSumDis = 0;
    int nLen = m_basePointList.size();
    int nCount = 0;

    foreach(auto pEle, m_leaderInList) {
        pEle->GetAllFeedPoint_1(tPtList, tFlagList, tSumList);
    }

    if (nLen > 0) {
        tPtList.append(m_basePointList[0]);
        tFlagList.append(0);
        tSumList.append(0);
        int nRecordIndex = 0;//记录趋势变化节点序号

        nCount++;
        for (int i = 1; i < nLen; i++) {
            double dis = 0;
            double tangleArc = 3.14;
            CadMath::DistancePP(m_basePointList[i - 1].toPoint(), m_basePointList[i].toPoint(), dis);

            if (dis < 20 && i < nLen - 1 /*&&tangle>30*/) {//删除微小线段
                m_basePointList.removeAt(i);
                i--;
                nLen--;
            }
            else {
                double dis2 = 0;
                if ((i + 1) < nLen) {
                    CadMath::DistancePP(m_basePointList[i].toPoint(), m_basePointList[i + 1].toPoint(), dis2);
                    if (dis2 < 20) {
                        m_basePointList.removeAt(i);
                        i--;
                        nLen--;
                        continue;
                    }

                    tangleArc = CadMath::CalculateAngleLL(m_basePointList[i - 1].x(), m_basePointList[i - 1].y(),
                        m_basePointList[i].x(), m_basePointList[i].y(), m_basePointList[i + 1].x(), m_basePointList[i + 1].y());
                }
                else {//i+1==nLen  最后一个点
                    tPtList.append(m_basePointList[i]);
                    tFlagList.append(0);

                    nGluePointSumDis += dis;
                    tSumList.append(nGluePointSumDis);//把最后一段距离加起来
                    break;
                }
                double  tangle = CadMath::RadianToAngle(tangleArc);
                tangle = qAbs(tangle);

                tPtList.append(m_basePointList[i]);
                //根据趋势处理速度前瞻************************************************
                //CalDirChangeAhead(nDirX,nDirY,dis,i,nSumDis,nRecordIndex,tFlagList);
                //速度前瞻处理*******************************************************
                CalSpeedLookAhead(tangle, dis, dis2, nSumDis, nRecordIndex, i, tFlagList);
                //分段均匀化处理*****************************************************
                CalGluePoint(tangle, dis, nGluePointSumDis, tSumList);

                nCount++;
            }
        }

        if (nSumDis < g_dSmallSize * DATA_UNIT && false) {
            //            tFlagList.append(nSumDis);//把小图实际长度记录起来
                        //tFlagList.append(90);//把小图实际长度记录起来
            tFlagList[nLen - 1] = 90;
            //从记录点的索引到当前点的索引，速度都设置为小图速度
            for (int n = nRecordIndex; n < nLen; n++) {
                //tFlagList[n]=nSumDis;
                tFlagList[n] = 90;
            }
            //记录点索引修改为当前点索引
        }
        else {
            int tCount = m_basePointList.count();
            tFlagList[tCount - 1] = 0;
        }
    }
    CRectEx trc = CalcRect();
    if (trc.Width() < g_dSmallSize * 2.0 * DATA_UNIT && trc.Height() < g_dSmallSize * 2.0 * DATA_UNIT) {
        int nLen = tFlagList.count();
        for (int i = 0; i < nLen; i++) {
            tFlagList[i] = 50;
        }
    }
    if (trc.Width() < g_dSmallSize * 1.5 * DATA_UNIT && trc.Height() < g_dSmallSize * 1.5 * DATA_UNIT) {
        int nLen = tFlagList.count();
        for (int i = 0; i < nLen; i++) {
            tFlagList[i] = 80;
        }
    }

    if (trc.Width() < g_dSmallSize * DATA_UNIT && trc.Height() < g_dSmallSize * DATA_UNIT) {
        int nLen = tFlagList.count();
        for (int i = 0; i < nLen; i++) {
            tFlagList[i] = 100;
        }
    }
    if (trc.Width() < 10 * DATA_UNIT && trc.Height() < 10 * DATA_UNIT) {
        int nLen = tFlagList.count();
        for (int i = 0; i < nLen; i++) {
            tFlagList[i] = 300;
        }
    }
    if (trc.Width() < 20 * DATA_UNIT && trc.Height() < 20 * DATA_UNIT) {
        int nLen = tFlagList.count();
        for (int i = 0; i < nLen; i++) {
            tFlagList[i] = 200;
        }
    }

    //把tSumList数据节点往前移动一个档位
    int nSumLen = tSumList.count();
    int nMoveRecord = 0;
    for (int i = 0; i < nSumLen; i++) {
        if (tSumList[i] != 0) {
            tSumList[nMoveRecord] = tSumList[i];
            nMoveRecord = i;
        }
    }
    if (nSumLen > 0) {
        tSumList[nSumLen - 1] = 0;
    }

    foreach(auto pEle, m_leaderOutList) {
        pEle->GetAllFeedPoint_1(tPtList, tFlagList, tSumList);
    }

    return  nCount;
}

int ElementArc::GetAllGluePoint(QList<GluePoint>& tPtList)
{
    int nLen = m_ComparePoint.count();
    for (int i = 0; i < nLen; i++) {
        tPtList.append(m_ComparePoint[i]);
    }
    return nLen;
}

int ElementArc::GetAllGluePoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList)
{
    return 0;
}

int ElementArc::GetAllGluePoint_2(QList<GluePoint>& tPtList)
{
    int nDir = m_bCCW ? -1 : 1; //逆时针*-1
    tPtList.append(GluePoint(getCenter(), 2, nDir, nDir * CadMath::RadianToAngle(m_dAngleStart - m_dAngleEnd)));

    return 1;
}

void ElementArc::CalSpeedLookAhead(double& tangle, double dis, double dis2, int& nSumDis, int& nRecordIndex, int& i, QList<int>& tFlagList)
{
    if (true) {
        //角度变化小于70度
        if (tangle < 50) {
            if (tangle > 35 && dis2 < 20 * DATA_UNIT) {
                if (nSumDis < 20 * DATA_UNIT) {
                    tFlagList.append(2150);//如果是要设置固定的速度值，此变量设置2000以上，在加工地方去掉两千剩余的就是真实速度值
                    nRecordIndex = i + 1;//记录换趋势的节点索引,当前点的速度是上一段线的目标速度，所以设置速度要往后移一位
                    nSumDis = 0;
                }
                else {
                    nSumDis = 0;//出现角度在35度以上 50度一下，把累加值清空
                    nRecordIndex = i + 1;//记录换趋势的节点索引,当前点的速度是上一段线的目标速度，所以设置速度要往后移一位
                    tFlagList.append(0);
                }
            }
            else {
                nSumDis += dis;
                tFlagList.append(0);
            }
        }
        else {
            nSumDis += dis;
            if (tangle < 70) {
                if (nSumDis < g_dSmallSize * DATA_UNIT) {
                    tFlagList.append(tangle);
                    for (int n = nRecordIndex; n < i; n++) {
                        tFlagList[n] = tangle;
                    }
                }
                else if (nSumDis < (15 * DATA_UNIT)) {
                    //                    tFlagList.append(300);
                    tFlagList.append(200);
                }
                else if (nSumDis < (25 * DATA_UNIT)) {
                    //                    tFlagList.append(200);
                    tFlagList.append(100);
                }
                else {
                    tFlagList.append(0);
                }
            }
            else if (tangle <= 90 && tangle >= 70) {
                if (nSumDis < g_dSmallSize * DATA_UNIT) {
                    //                    tFlagList.append(50);
                    tFlagList.append(25);
                    for (int n = nRecordIndex; n < i; n++) {
                        tFlagList[n] = tangle;
                    }
                }
                else if (nSumDis < (15 * DATA_UNIT)) {
                    //                    tFlagList.append(300);
                    tFlagList.append(150);
                }
                else if (nSumDis < (25 * DATA_UNIT)) {
                    //                    tFlagList.append(200);
                    tFlagList.append(80);
                }
                else {
                    tFlagList.append(0);
                }
            }
            else if (tangle > 90) {
                if (nSumDis < g_dSmallSize * DATA_UNIT) {
                    tFlagList.append(tangle);
                    for (int n = nRecordIndex; n < i; n++) {
                        tFlagList[n] = tangle;
                    }
                }
                else if (nSumDis < (15 * DATA_UNIT)) {
                    //                    tFlagList.append(300);
                    tFlagList.append(100);
                }
                else if (nSumDis < (25 * DATA_UNIT)) {
                    //                    tFlagList.append(200);
                    tFlagList.append(50);
                }
                else {
                    tFlagList.append(0);
                }
            }
            else {
                tFlagList.append(0);
            }
            nRecordIndex = i + 1;//记录换趋势的节点索引,当前点的速度是上一段线的目标速度，所以设置速度要往后移一位
            nSumDis = 0;
        }
    }
}
/** 在拐弯角度小于110度的拐点会统计与上一个符合条件的拐点之间的距离，使用tSumList列表数据时，需要把非零的数据节点往前移动一个档位
 * @brief ElementArc::CalGluePoint
 * @param tangle
 * @param dis
 * @param nGluePointSumDis
 * @param tSumList
 */
void ElementArc::CalGluePoint(double tangle, double dis, int& nGluePointSumDis, QList<int>& tSumList)
{
    if (tangle > 70) {
        nGluePointSumDis += dis;
        tSumList.append(nGluePointSumDis);
        nGluePointSumDis = 0;
    }
    else {
        tSumList.append(0);
        nGluePointSumDis += dis;
    }
}

void ElementArc::ShowEditPoint(int nWidth)
{
    if (nWidth == -1) {
        m_listHoverPtIndex.clear();
        //        m_listPressPtIndex.clear();
    }

    int nLen = m_listHoverPtIndex.count();
    if (nLen == 0) {
        m_cCurMouseHoverWidth = 0;
    }
    else {
        m_cCurMouseHoverWidth = nWidth;
    }
}

void ElementArc::SelEditPoint()
{
    m_listPressPtIndex.clear();
    foreach(auto nIndex, m_listHoverPtIndex) {
        m_listPressPtIndex.append(nIndex);
    }
}

void ElementArc::MoveEditPoint(int nPtIndex, MPoint ptNew)
{
    int   nLen = 4;
    //处理圆弧起点和终点重合时，再移动就只移动起点，防止两个点重合后拉不开
    for (int i = 0; i < nLen; i++) {
        if (i == PT_ARC_CENTER) {
            continue;
        }
        for (int j = i + 1; j < nLen; j++) {
            if (j == PT_ARC_CENTER) {
                continue;
            }
            if (m_ptArcList[i] == m_ptArcList[j]) {
                m_listPressPtIndex.removeOne(j);
            }
        }
    }
    foreach(auto nIndex, m_listPressPtIndex) {
        if (nIndex >= nLen) {
            nIndex = nLen - 1;
        }
        if (nIndex != PT_ARC_CENTER) {
            MPoint ptTmp = m_ptArcList[nIndex];
            m_ptArcList[nIndex] = ptNew;
            for (int i = 0; i < POINT_TECH_LEN; i++) {
                m_ptArcList[nIndex].m_TechInfoList[i] = ptTmp.m_TechInfoList[i];
            }
            qDebug() << "ARC PT Index=" << nIndex;
        }
    }

    update_new_data();
}

void ElementArc::AddEditPoint(int nPtIndex)
{
}

void ElementArc::DeleteEditPoint(int nPtIndex)
{
}

MPoint ElementArc::GetPoint(int nPtIndex)
{
    MPoint pt;
    return pt;
}

void ElementArc::AddPoint(MPoint pt)
{
}

/**
 * @brief ElementArc::GetEditPoint
 * @param tPtList 被编辑的节点坐标
 * @return  节点数量
 */
int ElementArc::GetEditPoint(QList<MPoint>& tPtList)
{
    int nLen = m_listPressPtIndex.count();
    for (int i = 0; i < nLen; i++)
    {
        tPtList.append(m_ptArcList[m_listPressPtIndex[i]]);
    }
    return nLen;
}

int ElementArc::SetEditPointTechInfo(int nValue, int nIndex)
{
    int nLen = m_listPressPtIndex.count();
    for (int i = 0; i < nLen; i++)
    {
        m_ptArcList[m_listPressPtIndex[i]].SetEditPointTechInfo(nValue, nIndex);
    }
    m_listPressPtIndex.clear();
    return nLen;
}

int ElementArc::ResetAllPointTechInfo(int nValue, int nIndex)
{
    int nLen = 4;
    for (int i = 0; i < nLen; i++) {
        m_ptArcList[i].SetEditPointTechInfo(nValue, nIndex);
    }
    return nLen;
}

//修改起点
bool ElementArc::ModifyStartPoint(CRectEx& rcSel, MPoint logicPt)
{
    bool bRes = false;
    return bRes;
}

int ElementArc::BreakLine(CRectEx& rcSel, MPoint logicPt)
{
    int bRes = false;
    return bRes;
}

//设置坐标系参数
void ElementArc::SetPaintPara(CadPaintPara* pPara)
{
    paint_para = pPara;
    ElementBase::SetPaintPara(pPara);
}

//平滑功能
void ElementArc::ElementSmooth() {
}

//判断图形是否为空
bool ElementArc::IsCurveEmpty() {
    bool bRes = true;
    return bRes;
}

//判断曲线选向(-1:顺时针1:逆时针0:无法判断方向)
int ElementArc::GetCurveDir() {
    int nRes = 0;
    return nRes;
}

ElementBase* ElementArc::GetAvoidCurve(CLineEx tline, QString& strErr)
{
    return nullptr;
}

void ElementArc::length_adjust(QString type, int length)
{
}

int ElementArc::CalGluePt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList)
{
    int nRes = 0;
    int nErr = 0;
    QList<MPoint> ptList;
    QList<int> tFlagList;
    QList<int> tSumList;
    m_ComparePoint.clear();
    GetAllFeedPoint_1(ptList, tFlagList, tSumList);
    double dNewDist = 0;
    double nResidue = 0;
    int nPrecision = 0;  //精度
    int nLen = ptList.count();
    if (nLen == 0) {
        return 1;
    }

    //int tTotalPoint = *npTotalPoint;

    int nClose = 0;
    if (IsClose() == true) {
        nClose = 1;
    }
    for (int i = 1; i < nLen; i++) {
        /**npTotalPoint += */CalGluePara(dMinDist, dMaxDist, &nPrecision, tSumList[i - 1], dPointLen, &dNewDist, &nErr);
        if (tSumList[i - 1] != 0 && tSumList[i - 1] > (dPointLen * DATA_UNIT)) {
            nResidue = 0;//每个符合保留节点的拐角的起始处，清空剩余长度
        }
        else if (tSumList[i - 1] != 0 && tSumList[i - 1] < (dMinDist * DATA_UNIT)) {
            nClose = 1;//出现一段折角比较大，短长小于最小点间距，则下一个点直接忽略
            if (nResidue > dMinDist && nResidue < dMaxDist) {//点最后一个点
                m_ComparePoint.append(GluePoint(ptList[i], GLUE_WORK_POINT));
            }

            nResidue = 0;
        }
        if (dNewDist != 0) {
            nResidue = CalGluePtCoor(nClose, dNewDist, &nPrecision, ptList[i - 1], ptList[i], nResidue);
            nClose = 0;
        }
        if (i == nLen - 1 && nResidue > dMinDist && nResidue < dMaxDist) {//点最后一个点
            m_ComparePoint.append(GluePoint(ptList[i], GLUE_WORK_POINT));
        }
    }
    int nGluePointLen = m_ComparePoint.count();
    for (int n = 1; n < nGluePointLen; n++) {
        int nDist = CadMath::ndist(m_ComparePoint[n - 1].get_point_value(0).toPoint(), m_ComparePoint[n].get_point_value(0).toPoint());
        if (nDist < 100) {
            m_ComparePoint.removeAt(n);
            nGluePointLen--;
        }
    }

    int nGlueLen = m_ComparePoint.count();
    for (int i = 0; i < nGlueLen; i++) {
        pGluePointList.append(&(m_ComparePoint[i]));
    }
    *npTotalPoint += nGluePointLen;
    return nRes;
}

int ElementArc::CalGluePara(double dMinPtLen, double dMaxPtLen, int* pnPrecision, int nSumLen, double tdPspPointLen, double* pdNewDist, int* pnErr)
{
    int tempPtNum = 0;
    double tdPul = 1;
    *pnErr = -1;
    if (nSumLen != 0) {
        *pdNewDist = 0;
        double dSumlen = nSumLen / DATA_UNIT;//毫米为单位的分段段长
        double dNodeLen = dSumlen * tdPul;//脉冲为单位的分段段长
        if (dNodeLen < dMinPtLen * tdPul) {
            *pnErr = 1;
            return 0;
        }
        tempPtNum = int(dNodeLen / (tdPspPointLen * tdPul));//均匀化后的点个数，不整除直接进行整除处理
        if (tempPtNum == 0) {//单个折线段长度大于最小长度，小于点间距，则也当做一个完整点间距线段处理
            tempPtNum = 1;
        }
        double dNewDist = dNodeLen / tempPtNum;
        if (dNewDist > dMaxPtLen * tdPul) {//如果点间距大于极限值则增加一个点
            tempPtNum++;
            double dSecondNewDist = dNodeLen / tempPtNum;
            if (dSecondNewDist < dMinPtLen) {
                tempPtNum--;
            }
        }
        if (tempPtNum != 0) {
            //double tdNewDist = dNodeLen/tempPtNum;
            //int nNewDist = int(tdNewDist);
            //计算累计的误差脉冲数
            *pnPrecision = 0;//+= (tdNewDist*tempPtNum - nNewDist*tempPtNum);
            *pdNewDist = dNodeLen / tempPtNum;//脉冲为单位的新节点间距
            *pnErr = 0;
        }
        else {
            //show_info_mesgbox("误操作","计算错误脉冲点间距为0");
            *pnErr = -1;
            return 0;
        }
        //设置插补激光指令参数
    }
    else {
        //*pnNewDist = tdPspPointLen*tdPul;
    }

    return tempPtNum;
}

double ElementArc::CalGluePtCoor(int nClose, double dNewPsplen, int* pnPrecision, MPoint pt1, MPoint pt2, double nResidue)
{
    double tdPul = 1;

    if (nResidue == 0) {//上一段计算无剩余长度
        double ndist = CadMath::ndist(pt1.toPoint(), pt2.toPoint());
        ndist *= tdPul;
        double dDist = ndist / DATA_UNIT;
        ndist = dDist;
        double nSumPsplen = 0;
        if (dDist >= dNewPsplen) {//节点间距大于点胶间距，则按点胶间距均匀截断获取节点坐标，不整除部分留到下一段使用
            int nPtNum = dDist / (dNewPsplen);
            for (int j = 0; j <= nPtNum + 1; j++) {
                double nDestPsplen = dNewPsplen;
                if (*pnPrecision > 0) {
                    nDestPsplen++;
                    (*pnPrecision) = (*pnPrecision) - 1;
                }
                double dRatio = (nSumPsplen);

                dRatio /= ndist;
                double dTmpX = pt2.x() - pt1.x();
                double dTmpY = pt2.y() - pt1.y();
                int nPtx = pt1.x() + dTmpX * (dRatio);
                int nPty = pt1.y() + dTmpY * (dRatio);
                if (!(j == 0 && nClose == 1)) {
                    MPoint pt(nPtx, nPty);
                    //查看上一个点是否跟此点重合,重合的话直接过滤掉，防止有重复的喷胶点
                    int nGlueCount = m_ComparePoint.count();
                    if (nGlueCount != 0) {
                        int prePtx = m_ComparePoint[nGlueCount - 1].get_point_value(0).x();
                        int prePty = m_ComparePoint[nGlueCount - 1].get_point_value(0).y();
                        if (prePtx != nPtx || prePty != nPty) {
                            m_ComparePoint.append(GluePoint(pt, GLUE_WORK_POINT));
                        }
                    }
                    else {
                        m_ComparePoint.append(GluePoint(pt, GLUE_WORK_POINT));
                    }
                }
                nSumPsplen += nDestPsplen;//必须放在dRatio赋值之后
                if (nSumPsplen > ndist) {
                    nSumPsplen -= nDestPsplen;
                    break;
                }
            }
            nResidue = ndist - nSumPsplen;
        }
        else if (dDist < dNewPsplen) {
            nResidue = dDist;
            if (nClose == 0) {
                int nPtx = pt1.x();
                int nPty = pt1.y();
                int nGlueCount = m_ComparePoint.count();
                if (nGlueCount != 0) {
                    int prePtx = m_ComparePoint[nGlueCount - 1].get_point_value(0).x();
                    int prePty = m_ComparePoint[nGlueCount - 1].get_point_value(0).y();
                    if (prePtx != nPtx || prePty != nPty) {
                        m_ComparePoint.append(GluePoint(pt1, GLUE_WORK_POINT));
                    }
                }
                else {
                    m_ComparePoint.append(GluePoint(pt1, GLUE_WORK_POINT));
                }
            }
        }
    }
    else {//如果上一段有剩余，接下来处理方式是先把剩余的线段用新线段截取一段凑成一个点胶间距，剩下的就跟无剩余状态一样处理方式
        double ndist = CadMath::ndist(pt1.toPoint(), pt2.toPoint());
        ndist *= tdPul;
        double dDist = ndist / DATA_UNIT;
        ndist = dDist;
        //线段起始位置肯定是不打点，该线段需要阶段一截距离出来补全上一段剩余距离，凑成一个点胶间距
        double nNewDist = dDist - (dNewPsplen - nResidue);
        if (nNewDist < 0) {//新的一段线段长度加上上一段剩余长度，小于点间距，则把新线段继续加入剩余长度
            nResidue += ndist;
        }
        else if (nNewDist == 0) {//刚好新的一条线段与上一段剩余线段凑成一个点胶间距
            //输出一个点，并且nResidue变为0
            int nPtx = pt2.x();
            int nPty = pt2.y();
            int nGlueCount = m_ComparePoint.count();
            if (nGlueCount != 0) {
                int prePtx = m_ComparePoint[nGlueCount - 1].get_point_value(0).x();
                int prePty = m_ComparePoint[nGlueCount - 1].get_point_value(0).y();
                if (prePtx != nPtx || prePty != nPty) {
                    m_ComparePoint.append(GluePoint(pt2, GLUE_WORK_POINT));
                }
            }
            else {
                m_ComparePoint.append(GluePoint(pt2, GLUE_WORK_POINT));
            }
            //m_GluePoint.append(GluePoint_1(pt2,GLUE_WORK_POINT));
            nResidue = 0;
        }
        else {//第二段线段的长度足够长，扣去要给上一段剩余线段组成一个完整的点间距之后的坐标作为第一个输出节点
            double tdR = ((dNewPsplen - nResidue));
            tdR /= ndist;
            double dTmpX = pt2.x() - pt1.x();
            double dTmpY = pt2.y() - pt1.y();
            int nPtx = pt1.x() + dTmpX * (tdR);
            int nPty = pt1.y() + dTmpY * (tdR);
            MPoint pt(nPtx, nPty);
            int nGlueCount = m_ComparePoint.count();
            if (nGlueCount != 0) {
                int prePtx = m_ComparePoint[nGlueCount - 1].get_point_value(0).x();
                int prePty = m_ComparePoint[nGlueCount - 1].get_point_value(0).y();
                if (prePtx != nPtx || prePty != nPty) {
                    m_ComparePoint.append(GluePoint(pt, GLUE_WORK_POINT));
                }
            }
            else {
                m_ComparePoint.append(GluePoint(pt, GLUE_WORK_POINT));
            }
            //m_GluePoint.append(GluePoint_1(pt,GLUE_WORK_POINT));
            pt1.setX(nPtx);//改变线段起点位置
            pt1.setY(nPty);
            ndist = ndist - (dNewPsplen - nResidue);//改变线段总长度
            nResidue = 0;
            if (nResidue == 0)
            {//上一段计算无剩余长度
                if (nNewDist >= dNewPsplen)
                {//节点间距大于点胶间距，则按点胶间距均匀截断获取节点坐标，不整除部分留到下一段使用
                    int nPtNum = nNewDist / (dNewPsplen);
                    double nSumPsplen = 0;
                    for (int j = 0; j <= nPtNum + 1; j++)
                    {
                        double nDestPsplen = dNewPsplen;
                        if (*pnPrecision > 0)
                        {
                            nDestPsplen++;
                            (*pnPrecision) = (*pnPrecision) - 1;
                        }
                        nSumPsplen += nDestPsplen;
                        double dRatio = (nSumPsplen);
                        if (nSumPsplen > ndist)
                        {
                            nSumPsplen -= nDestPsplen;
                            //用于解决最后一个点刚好跟点间距差别非常小，属于double计算误差导致最后一个点被跳过
                            //增加此判断，最后一个点就不会漏掉
//                            if((j==nPtNum && qAbs(nSumPsplen-nDestPsplen)<0.00001 )){
//                                m_GluePoint.append(GluePoint(pt2,GLUE_WORK_POINT));
//                                nSumPsplen+=nDestPsplen;
//                            }

                            break;
                        }
                        dRatio /= ndist;
                        int nPtx = pt1.x() + (pt2.x() - pt1.x()) * (dRatio);
                        int nPty = pt1.y() + (pt2.y() - pt1.y()) * (dRatio);
                        MPoint pt(nPtx, nPty);
                        int nGlueCount = m_ComparePoint.count();
                        if (nGlueCount != 0) {
                            int prePtx = m_ComparePoint[nGlueCount - 1].get_point_value(0).x();
                            int prePty = m_ComparePoint[nGlueCount - 1].get_point_value(0).y();
                            if (prePtx != nPtx || prePty != nPty) {
                                m_ComparePoint.append(GluePoint(pt, GLUE_WORK_POINT));
                            }
                        }
                        else {
                            m_ComparePoint.append(GluePoint(pt, GLUE_WORK_POINT));
                        }
                    }
                    nResidue = ndist - nSumPsplen;
                }
                else if (nNewDist < dNewPsplen)
                {
                    nResidue = nNewDist;
                }
            }
        }
    }

    return nResidue;
}

bool ElementArc::IsClose(double dErr)
{
    bool bIsClose = false;
    MPoint ptStart = GetFirstPoint();
    MPoint ptEnd = GetLastPoint();

    //两点间距离小于0.01则认为它闭合，并强制修改数值
    double tdist = CadMath::dist(SDPoint(ptStart.x() / DATA_UNIT, ptStart.y() / DATA_UNIT),
        SDPoint(ptEnd.x() / DATA_UNIT, ptEnd.y() / DATA_UNIT));

    if (ptStart != ptEnd)
    {
        if (tdist > dErr)
        {
            bIsClose = false;
        }
        else
        {
            bIsClose = true;
            SetLastPoint(ptStart);//强制闭合
        }
    }
    else
    {
        bIsClose = true;
    }

    return bIsClose;
}

int ElementArc::GetTotalDrawNum()
{
    int nPtNum = 0;
    nPtNum = m_basePointList.count();
    return nPtNum;
}

bool ElementArc::isRectValid()
{
    if (!m_elementRect.has_value())
    {
        return false;
    }

    auto rect = CalcRect();
    return rect.isValid();
}

void ElementArc::rotateArc(int cx, int cy, double angle, bool ccw, MPoint& ps, MPoint& pm, MPoint& pe, MPoint& pc)
{
    double psx;
    double psy;
    BaseGeoUtil::rotateOldStyle(ps.x(), ps.y(), cx, cy, angle, psx, psy);
    ps.setX(psx);
    ps.setY(psy);

    double pmx;
    double pmy;
    BaseGeoUtil::rotateOldStyle(pm.x(), pm.y(), cx, cy, angle, pmx, pmy);
    pm.setX(pmx);
    pm.setY(pmy);

    double pex;
    double pey;
    BaseGeoUtil::rotateOldStyle(pe.x(), pe.y(), cx, cy, angle, pex, pey);
    pe.setX(pex);
    pe.setY(pey);

    double pcx;
    double pcy;
    BaseGeoUtil::rotateOldStyle(pc.x(), pc.y(), cx, cy, angle, pcx, pcy);
    pc.setX(pcx);
    pc.setY(pcy);

    return;
}

MPoint ElementArc::getStart()const
{
    return m_ptArcList[PT_ARC_START];
}

MPoint ElementArc::getEnd()const
{
    return m_ptArcList[PT_ARC_END];
}

MPoint ElementArc::getCenter()const
{
    return m_ptArcList[PT_ARC_CENTER];
}

MPoint ElementArc::getMiddle()const
{
    return m_ptArcList[PT_ARC_MIDDLE];
}

void ElementArc::setStart(MPoint pt)
{
    if (m_bDirty)
    {
        m_ptArcList[PT_ARC_START] = pt;
    }
}

void ElementArc::setEnd(MPoint pt)
{
    if (m_bDirty)
    {
        m_ptArcList[PT_ARC_END] = pt;
    }
}

void ElementArc::setCenter(MPoint pt)
{
    if (m_bDirty)
    {
        m_ptArcList[PT_ARC_CENTER] = pt;
    }
}

void ElementArc::setMiddle(MPoint pt)
{
    if (m_bDirty)
    {
        m_ptArcList[PT_ARC_MIDDLE] = pt;
    }
}

bool ElementArc::getCCW()const
{
    return m_bCCW;
}

void ElementArc::setCCW(bool ccw)
{
    if (m_bDirty)
    {
        m_bCCW = ccw;
    }
}

int ElementArc::getRadius()const
{
    return m_nRadius;
}

void ElementArc::setRadius(int r)
{
    if (m_bDirty)
    {
        m_nRadius = abs(r);
    }
}

int ElementArc::getDirty() const
{
    return m_bDirty;
}

void ElementArc::setDirty(bool dirty)
{
    m_bDirty = dirty;
}

void ElementArc::SetSelected(bool bSel)
{
    m_bSelected = bSel;
    if (bSel == false) {
        m_listPressPtIndex.clear();
    }
}

unsigned int ElementArc::setPointStartIndex(unsigned int nPointStartIndex)
{
    m_nPointStartIndex = nPointStartIndex + 1;
    m_nPointEndIndex = m_nPointStartIndex;
    return m_nPointEndIndex;
}

unsigned int ElementArc::getPointStartIndex()
{
    return m_nPointStartIndex;
}

unsigned int ElementArc::getPointEndIndex()
{
    return m_nPointEndIndex;
}

void ElementArc::setPoints(QVector<MPoint>& pointList)
{
    m_basePointList = pointList;
}

int ElementArc::getPointsCount()
{
    int nCount = 0;
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    nCount = m_basePointList.count();
    //_mutex.unlock();

    return nCount;
}

void ElementArc::setDrawType(int type)
{
    m_iDrawArcType = type;
}
