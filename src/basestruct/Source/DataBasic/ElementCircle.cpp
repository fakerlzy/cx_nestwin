#include "DataBasic/ElementCircle.h"
#include "DataBasic/global.h"

#include "DataBasic/ElementPolyline.h"
#include "DataBasic/CadMath.h"
#include "DataBasic/BaseGeoUtil.h"

#include <qdatetime.h>

ElementCircle::ElementCircle() {
    m_ElementType = ELEMENT_CIRCLE;
}

ElementCircle::~ElementCircle() {
    m_BasePointList.clear();
}

void ElementCircle::DeleteElement()
{
    m_BasePointList.clear();
    ElementBase::DeleteElement();
}

void ElementCircle::WriteDataFile(QDataStream& dFile)
{
    ElementBase::WriteDataFile(dFile);

    if (g_nWriteVersion >= 1) {
        m_ptCircleList[PT_CIRCLE_START].WriteDataFile(dFile);
        m_ptCircleList[PT_CIRCLE_CENTER].WriteDataFile(dFile);
        dFile << m_bCCW;
    }
}

void ElementCircle::ReadDataFile(QDataStream& dFile)
{
    ElementBase::ReadDataFile(dFile);

    if (g_nReadVersion >= 1) {
        m_ptCircleList[PT_CIRCLE_START].ReadDataFile(dFile);
        m_ptCircleList[PT_CIRCLE_CENTER].ReadDataFile(dFile);
        dFile >> m_bCCW;
    }
}

void ElementCircle::update_new_data()
{
    auto pc = getCenter();
    auto ps = getStart();
    int r = sqrt(pow(ps.x() - pc.x(), 2) + pow(ps.y() - pc.y(), 2));
    setRadius(r);

    QRectF rectangle;
    rectangle.setRect(pc.rx() - r, pc.ry() - r, r * 2.0, r * 2.0);
    if (m_bFinished == true) {
        m_BasePointList.clear();
        m_BasePointList = BaseGeoUtil::circleToPoints(ps, ps, pc, getCCW(), M_PI / 50);
        m_cDrawStep = -2;

        m_elementRect.reset();
        CalcRect();
    }
}

void ElementCircle::Draw(QPainter* painter, CadPaintPara* pPara)
{
    auto pc = getCenter();
    auto ps = getStart();
    paint_para = pPara;

    if (m_cDrawStep == -2) {
        QPen oldPen = painter->pen();
        int nLen = m_BasePointList.count();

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
                if(g_nSystemProcessStd==SYSTEM_PROCESS_STD_STOP){//停止中的状态，显示图形原始颜色
                    DrawCircleNormal(painter,pPara);
                }
                else{
                    //根据图形当前状态显示对应的加工状态
                    if(m_cProcessStd[m_cCrdIndex]==CURVE_PROCESS_NORMAL){//未加工图形
                        DrawCircleNormal(painter,pPara);
                    }
                    else if(m_cProcessStd[m_cCrdIndex]==CURVE_PROCESS_FINISH){
                        QPen oldPen = painter->pen();
                        QPen penFinish = painter->pen();
                        penFinish.setColor(ElementBase::GetClrFinishProcess());
                        penFinish.setWidth(1 / pPara->m_scale);
                        penFinish.setStyle(Qt::PenStyle::SolidLine);
                        painter->setPen(penFinish);

                        int r = sqrt(pow(ps.x() - pc.x(), 2) + pow(ps.y() - pc.y(), 2));
                        setRadius(r);
                        QRectF rectangle;
                        rectangle.setRect(pc.rx() - r, pc.ry() - r, r * 2.0, r * 2.0);
                        painter->drawArc(rectangle, 0, 360 * PARTS_PER_DEGREE);

                    }
                    else if(m_cProcessStd[m_cCrdIndex]==CURVE_PROCESS_WORKING){
                        DrawCircleNormal(painter,pPara);
                    }
                    else if(m_cProcessStd[m_cCrdIndex]==CURVE_PROCESS_DISABLE){
                        DrawCircleNormal(painter,pPara,1);//曲线以虚线显示
                    }

                }

            }
            else {
                auto rect = CalcRect();
                QPoint centerPt = rect.CenterPoint();

                //                QPen pen = painter->pen();
                //                pen.setColor(m_crColor);
                //                pen.setWidth(1 / pPara->m_scale);
                //                painter->setPen(pen);
                painter->drawPoint(centerPt);
            }
        }
    }
    else if (m_cDrawStep == 0) {
        QPen curPen = painter->pen();
        curPen.setStyle(Qt::PenStyle::DashLine);
        painter->setPen(curPen);

        int r = sqrt(pow(ps.x() - pc.x(), 2) + pow(ps.y() - pc.y(), 2));
        setRadius(r);

        QRectF rectangle;
        rectangle.setRect(pc.rx() - r, pc.ry() - r, r * 2.0, r * 2.0);
        painter->drawLine(pc.toPoint(), ps.toPoint());
        painter->drawArc(rectangle, 0, 360 * PARTS_PER_DEGREE);
    }
    else if (m_cDrawStep == -1) {
        QPen curPen = painter->pen();
        curPen.setStyle(Qt::PenStyle::SolidLine);
        painter->setPen(curPen);

        int r = sqrt(pow(ps.x() - pc.x(), 2) + pow(ps.y() - pc.y(), 2));
        setRadius(r);

        QRectF rectangle;
        rectangle.setRect(pc.rx() - r, pc.ry() - r, r * 2.0, r * 2.0);
        painter->drawArc(rectangle, 0, 360 * PARTS_PER_DEGREE);
        if (m_bFinished == true) {
            m_BasePointList.clear();
            m_BasePointList = BaseGeoUtil::circleToPoints(ps, ps, pc, getCCW(), M_PI / 50);
            m_cDrawStep = -2;

            m_elementRect.reset();
            CalcRect();
        }
    }

    if (g_sShowNode == 1) {//绘制节点
        int rect_width = painter->pen().width() * 2;
        painter->drawRect(PointToRect(m_ptCircleList[PT_CIRCLE_START].toPoint(), rect_width));
        painter->drawRect(PointToRect(m_ptCircleList[PT_CIRCLE_CENTER].toPoint(), rect_width));
    }

    if (ElementBase::GetEnableEditPoint() == 1 && m_bSelected) {
        int nPressPtLen = m_listPressPtIndex.count();
        int nSelPtLen = m_listHoverPtIndex.count();

        for (int i = 0; i < 2; i++) {
            int rect_width;
            rect_width = painter->pen().width() * 4;
            if (rect_width < 12) {
                rect_width = 12;
            }
            QBrush brush = pPara->m_brush;
            brush.setStyle(Qt::SolidPattern);
            if(m_ptCircleList[i].GetTechEnableStd()!=-1){
                brush.setColor(QColor("red"));
            }else{
                if(i== PT_ARC_MIDDLE){
                    brush.setColor(QColor("lightgray"));
                }
                else if(i == PT_ARC_CENTER){
                    brush.setColor(QColor("gray"));
                }
                else{
                    brush.setColor(m_crColor);
                }
            }
            painter->setBrush(brush);
            painter->fillRect(PointToRect(m_ptCircleList[i].toPoint(), rect_width), brush);
            brush.setColor(QColor("#00000000"));
            painter->setBrush(brush);
            QPen tpen = painter->pen();
            tpen.setColor(ElementBase::GetClrCadWorkFrame());

            if (i == PT_CIRCLE_CENTER) {
                continue;
            }
            for (int j = 0; j < nPressPtLen; j++) {
                if (i == m_listPressPtIndex[j]) {
                    if (m_cCurMouseHoverWidth != 0) {
                        rect_width = painter->pen().width() * m_cCurMouseHoverWidth;
                    }
                    QBrush brush = pPara->m_brush;
                    brush.setStyle(Qt::SolidPattern);
                    brush.setColor(QColor(0,0,255));
                    painter->setBrush(brush);
                    painter->fillRect(PointToRect(m_ptCircleList[i].toPoint(), rect_width), brush);
                    brush.setColor(QColor("#00000000"));
                    painter->setBrush(brush);
                    tpen.setColor(QColor(255,0,0));
                }
            }

            for (int j = 0; j < nSelPtLen; j++) {
                if (i == m_listHoverPtIndex[j] && i != PT_CIRCLE_CENTER) {
                    if (m_cCurMouseHoverWidth == 0) {
                        rect_width = painter->pen().width() * 4;
                    }
                    else {
                        rect_width = painter->pen().width() * m_cCurMouseHoverWidth;
                    }

                    QBrush brush = pPara->m_brush;
                    brush.setStyle(Qt::SolidPattern);
                    brush.setColor(m_crColor);
                    painter->setBrush(brush);
                    painter->fillRect(PointToRect(m_ptCircleList[i].toPoint(), rect_width), brush);
                    brush.setColor(QColor("#00000000"));
                    painter->setBrush(brush);
                }
            }
            rect_width = painter->pen().width() * 4;
            painter->drawRect(PointToRect(m_ptCircleList[i].toPoint(), rect_width));
        }
    }

    ElementBase::DrawBase(painter, pPara);
}

void ElementCircle::DrawCircle(QPainter* painter, CadPaintPara* pPara, MPoint ptStart, MPoint ptCenter)
{
    QPen curPen = painter->pen();
    auto pc = ptCenter;
    auto ps = ptStart;
    curPen.setStyle(Qt::PenStyle::DashLine);
    painter->setPen(curPen);

    int r = sqrt(pow(ps.x() - pc.x(), 2) + pow(ps.y() - pc.y(), 2));
    setRadius(r);

    QRectF rectangle;
    rectangle.setRect(pc.rx() - r, pc.ry() - r, r * 2.0, r * 2.0);
    painter->drawArc(rectangle, 0, 360 * PARTS_PER_DEGREE);
}

void ElementCircle::DrawCircleNormal(QPainter *painter, CadPaintPara *pPara, int nDisable)
{
    auto pc = getCenter();
    auto ps = getStart();
    if (m_cTechType == TECH_NONE || m_cTechType == TECH_MOVE) {
        if (m_bSelected == false) {
            QPen pen = painter->pen();
            pen.setColor(m_crColor);
            pen.setWidth(1 / pPara->m_scale);
            painter->setPen(pen);
        }
        int r = sqrt(pow(ps.x() - pc.x(), 2) + pow(ps.y() - pc.y(), 2));
        setRadius(r);
        QRectF rectangle;
        rectangle.setRect(pc.rx() - r, pc.ry() - r, r * 2.0, r * 2.0);
        painter->drawArc(rectangle, 0, 360 * PARTS_PER_DEGREE);

    }
    else{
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
        else if (m_cTechType == TECH_COMPENSATE) {
            QPen pen = painter->pen();
            pen.setColor(g_clrCompensation);
            pen.setWidth(1 / pPara->m_scale);
            painter->setPen(pen);
        }

        int r = sqrt(pow(ps.x() - pc.x(), 2) + pow(ps.y() - pc.y(), 2));
        setRadius(r);
        QRectF rectangle;
        rectangle.setRect(pc.rx() - r, pc.ry() - r, r * 2.0, r * 2.0);
        painter->drawArc(rectangle, 0, 360 * PARTS_PER_DEGREE);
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

void ElementCircle::DrawTemplate(QPainter* painter, CadPaintPara* pPara)
{
}

void ElementCircle::DrawFirstPoint(QPainter* painter) {
    QColor rect_color = painter->pen().color();     //让 painter 用新的画笔来绘制
    int    rect_width = painter->pen().width() * 3;


    QPainterPath path;
    MPoint ptStart = getStart();
    path.addEllipse(ElementBase::PointToRect(ptStart.toPoint(), rect_width));
    QBrush brush = paint_para->m_brush;
    brush.setStyle(Qt::SolidPattern);
    brush.setColor(g_clrStartPoint);
    painter->setBrush(brush);
    painter->drawPath(path);

    brush.setColor(QColor("#00000000"));
    painter->setBrush(brush);
}

void ElementCircle::DrawNumber(QPainter* painter, QString str, CadPaintPara* pPara) {
    QPoint pos = pPara->m_transform.map(getStart().toPoint());
    pos.setY(pos.y());
    pos.setX(pos.x());
    painter->save();        //缓存之前的缩放与平移效果
    painter->resetMatrix(); //将当前的缩放平移矩阵恢复为单位矩阵（可以理解为从微米坐标变成了都是像素坐标）
    painter->drawText(pos, str); //绘制字体
    painter->restore();     //重新使用之前的坐标系，即切换为微米坐标系
}

void ElementCircle::DrawNumber_sort(QPainter* painter, QString str, CadPaintPara* pPara)
{
    QPoint pos = pPara->m_transform.map(getStart().toPoint());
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

void ElementCircle::DrawArrow(QPainter* painter, QColor color, CadPaintPara* pPara)
{
    if(pPara->m_scale < 1.25*0.00001){
        return;
    }
    int nLen = m_BasePointList.size();
    if(!(m_elementRect.has_value())){
        return;
    }
    CRectEx rect = m_elementRect.value();
    int nHeight = rect.Height();
    int nWidth = rect.Width();
    nHeight *= pPara->m_scale;
    nWidth *= pPara->m_scale;
    int nMin = nHeight<nWidth?nHeight:nWidth;
    if(nMin==0){
        nMin = nHeight>nWidth?nHeight:nWidth;
    }
    if(nMin<60){
        return;
    }
    for (int i = 10; i < nLen - 10; i += 10)
    {
        CLineEx m_Line(m_BasePointList[i - 1].toPoint(), m_BasePointList[i].toPoint());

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

void ElementCircle::DrawSmallImage(QImage& tImage) {
}

void ElementCircle::HighLightElement(bool bHighLight, int iNodexIndex, MPoint ptCatch)
{
    ElementBase::HighLightElement(bHighLight, iNodexIndex, ptCatch);
}

//移动绘制
void ElementCircle::DrawMove(QPainter* painter, int offsetx, int offsety)
{
    if (offsetx == 0 && offsety == 0)
    {
        return;
    }

    MPoint ptStart = getStart();
    MPoint ptCenter = getCenter();
    ptStart.rx() += offsetx;
    ptStart.ry() += offsety;
    ptCenter.rx() += offsetx;
    ptCenter.ry() += offsety;

    DrawCircle(painter, paint_para, ptStart, ptCenter);
    ElementBase::DrawMove(painter,offsetx,offsety);
}

//旋转绘制
void ElementCircle::DrawRotate(QPainter* painter, int cx, int cy, double angle, bool ccw)
{
    if (abs(angle) < 1e-6)
    {
        return;
    }

    int nLen = m_BasePointList.size();
    if (nLen > 0)
    {
        QVector<QPoint> tVector;
        tVector.resize(nLen);
        double rx1, ry1, rx0, ry0, dcx, dcy;
        dcx = cx;
        dcy = cy;

        for (int i = 0; i < nLen; i++) {
            rx0 = m_BasePointList.at(i).x();
            ry0 = m_BasePointList.at(i).y();
            BaseGeoUtil::rotateOldStyle(rx0, ry0, dcx, dcy, angle, rx1, ry1);
            tVector[i] = QPoint(int(rx1), int(ry1));
        }

        painter->drawPolyline(tVector.data(), nLen);
        tVector.clear();
    }

    int pcx = getCenter().x();
    int pcy = getCenter().y();
    double newPCX;
    double newPCY;
    BaseGeoUtil::rotateOldStyle(pcx, pcy, cx, cy, angle, newPCX, newPCY);
    MPoint ptCenter{ (int)newPCX, (int)newPCY };

    int psx = getStart().x();
    int psy = getStart().y();
    double newPSX;
    double newPSY;
    BaseGeoUtil::rotateOldStyle(psx, psy, cx, cy, angle, newPSX, newPSY);
    MPoint ptStart{ (int)newPSX, (int)newPSY };

    DrawCircle(painter, paint_para, ptStart, ptCenter);
}

//缩放绘制
void ElementCircle::DrawDrag(QPainter* painter, double ratiox, double ratioy, int cx, int cy)
{
    double tol = 1e-6;
    if (abs(ratiox - 1.0) < tol && abs(ratioy - 1.0) < tol)
    {
        return;
    }

    MPoint ptStart = getStart();
    MPoint ptCenter = getCenter();

    QList<MPoint> ptList;
    int nLen;
    ptList.append(ptStart);
    ptList.append(ptCenter);
    nLen = ptList.size();
    double ratio = ratiox < ratioy ? ratiox : ratioy;
    for (int i = 0; i < nLen; i++) {
        MPoint pt1 = ptList.at(i);
        int tx = int((pt1.x() - cx) * ratio + cx);
        int ty = int((pt1.y() - cy) * ratio + cy);

        ptList[i] = MPoint(tx, ty);
    }
    ptStart = ptList[0];
    ptCenter = ptList[1];

    DrawCircle(painter, paint_para, ptStart, ptCenter);
}

void ElementCircle::DrawGluePoint(QPainter* painter, CadPaintPara* pPara)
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
        QPen pen = painter->pen();
        pen.setColor(m_crColor);
        pen.setWidth(1 / pPara->m_scale);
        painter->setPen(pen);

        QPen tPen = painter->pen();     //让 painter 用新的画笔来绘制
        tPen.setColor(g_clrSimulateProcess);
        painter->setPen(tPen);
        for (int i = 0; i < nLen; i++) {
            if (m_ComparePoint[i].m_nPtType != 0) {
                if (m_ComparePoint[i].m_PoinIdList[0] <= g_nCurPointIndex && m_cTechType != TECH_FAST_MOVE)
                    painter->drawPoint(m_ComparePoint[i].get_point_value(0).toPoint());
            }
        }
    }
}

//统计
CRectEx ElementCircle::CalcRect(int nType)
{
    if (nType != m_nCalcRectWithoutTech)
    {
        m_elementRect.reset();
        m_nCalcRectWithoutTech = nType;
    }

    if (m_elementRect.has_value())
    {
        return m_elementRect.value();
    }

    CRectEx rect;

    m_nRadius = sqrt(pow(getStart().x() - getCenter().x(), 2) + pow(getStart().y() - getCenter().y(), 2));
    rect.Xmin = getCenter().x() - m_nRadius;
    rect.Xmax = getCenter().x() + m_nRadius;
    rect.Ymin = getCenter().y() - m_nRadius;
    rect.Ymax = getCenter().y() + m_nRadius;

    m_elementRect = rect;
    auto baseRect = ElementBase::CalcRect(nType);
    if (baseRect.isValid())
    {
        rect = rect.UnionRect(rect, baseRect);
    }

    m_elementRect = rect;

    return rect;
}

void ElementCircle::SetDrawPen(QString strPen, short nLayer)
{
    m_cLayer = nLayer;
    m_crColor = QColor(strPen);
}

//判断方框是否在曲线内部
bool ElementCircle::IsIncludeRect(CRectEx& tRect)
{
    bool bRes = false;
    return bRes;
}

//判断点是否再闭合曲线内
bool ElementCircle::IsPtInCurve(MPoint point)
{
    bool tResult = false;
    int nLen = m_BasePointList.size();
    QVector<MPoint> pPointArr;
    pPointArr.resize(nLen + 1);

    if (nLen > 10000)
    {
        return false;
    }

    for (int i = 0; i < nLen; i++)
    {
        pPointArr[i] = m_BasePointList[i];
        pPointArr[i].setX(pPointArr[i].x() - point.x());
        pPointArr[i].setY(pPointArr[i].y() - point.y());
    }
    pPointArr[nLen] = pPointArr[0];

    int t1 = 0, t2 = 0, i = 0, n = 0;
    double  m = 0, sum = 0.0, f = 0;
    n = nLen;
    t1 = pPointArr[0].x() >= 0 ? (pPointArr[0].y() >= 0 ? 0 : 3) : (pPointArr[0].y() >= 0 ? 1 : 2);        // 计算象限
    for (sum = 0, i = 1; i <= n; i++)
    {
        f = pPointArr[i].y() * pPointArr[i - 1].x() - pPointArr[i].x() * pPointArr[i - 1].y();     // 计算叉积
        if (f == 0.0 && pPointArr[i - 1].x() * pPointArr[i].x() <= 0 && pPointArr[i - 1].y() * pPointArr[i].y() <= 0)
            break;  // 点在边上
        t2 = int(pPointArr[i].x() >= 0 ? (pPointArr[i].y() >= 0 ? 0 : 3) : (pPointArr[i].y() >= 0 ? 1 : 2));   // 计算象限
        if ((t2) == ((t1)+1) % 4)
            sum += 1;

        // 情况1
        else if ((t2) == ((t1)+3) % 4)
            sum -= 1;

        // 情况2
        else if (t2 == (t1 + 2) % 4)
            // 情况3
        {
            if (f > 0) sum += 2;
            else sum -= 2;
        }
        t1 = t2;
    }

    if (i <= n || sum != 0.0)
        tResult = true; //在曲线内
    else
        tResult = false;//在曲线外

    return tResult;
}

/**
 * @brief Curve::IsPtOnCurve 判断点是否再曲线上
 * @param point 用于判断的目标点
 * @param ppt
 * @return 0.不在曲线上  1.在曲线上
 */
int ElementCircle::IsPtOnCurve(MPoint point, MPoint& ppt)
{
    int nRes = -1;
    return nRes;
}

//随机取一个节点
MPoint ElementCircle::GetRandPoint()
{
    MPoint pt;
    int nLen = m_BasePointList.count();
    QTime time;
    time = QTime::currentTime();
    qsrand(time.msec() + time.second() * 1000);
    int n = qrand() % nLen;//产生nLen以内的随机数
    pt = m_BasePointList[n];
    return pt;
}

//判断鼠标是否点击在节点上,参数2.图形内图元索引，3.图元内节点索引
bool ElementCircle::IsRectSelDrawNode(CRectEx rcSel, int& nPtIndex)
{
    if (ElementBase::GetEnableEditPoint() != 1) {
        //判断点是否在方框内
        bool bRes = false;
        m_bCurveNode = bRes;
        int nLen = m_BasePointList.size();
        m_listHoverPtIndex.clear();
        for (int i = 0; i < nLen; i++) {
            bRes = rcSel.PtInRect(m_BasePointList[i].toPoint());
            if (bRes) {
                nPtIndex = i;
                m_ptMouseCurveNode = m_BasePointList[i];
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
            bRes = rcSel.PtInRect(m_ptCircleList[i].toPoint());
            if (bRes) {
                nPtIndex = i;
                m_ptMouseCurveNode = m_ptCircleList[i];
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
 * @brief ElementCircle::GetLength
 * @return
 */
unsigned int ElementCircle::GetLength()
{
    unsigned int nLength = 0;
    double dCircleLen = 2 * PI * getRadius();
    nLength = dCircleLen;
    return nLength;
}

//变换(平移、旋转、缩放、镜向)
void ElementCircle::TransMove(int offsetx, int offsety) {
    if (offsetx == 0 && offsety == 0)
    {
        return;
    }

    setDirty(true);

    MPoint pc = getCenter();
    MPoint ps = getStart();
    pc.setX(getCenter().x() + offsetx);
    pc.setY(getCenter().y() + offsety);
    ps.setX(getStart().x() + offsetx);
    ps.setY(getStart().y() + offsety);
    setCenter(pc);
    setStart(ps);

    for (int i = 0; i < m_BasePointList.count(); i++)
    {
        auto oldPt = m_BasePointList[i];
        MPoint newPt{ oldPt.x() + offsetx, oldPt.y() + offsety };
        m_BasePointList[i] = newPt;
    }

    m_bFinished = true;
    m_cDrawStep = -1;

    setDirty(false);

    m_elementRect.reset();
    CalcRect();
}

void ElementCircle::TransDrag(double ratiox, double ratioy, int x, int y)
{
    double tol = 1e-6;
    if (abs(ratiox - 1.0) < tol && abs(ratioy - 1.0) < tol)
    {
        return;
    }

    setDirty(true);

    int newPSX = int((getStart().x() - x) * ratiox + x);
    int newPSY = int((getStart().y() - y) * ratioy + y);
    MPoint ps = getStart();
    ps.setX(newPSX);
    ps.setY(newPSY);
    setStart(ps);
    int newPCX = int((getCenter().x() - x) * ratiox + x);
    int newPCY = int((getCenter().y() - y) * ratioy + y);
    MPoint pc = getCenter();
    pc.setX(newPCX);
    pc.setY(newPCY);
    setCenter(pc);

    double dNewR = BaseGeoUtil::ptToPtDist(getStart(), getCenter());
    setRadius(dNewR);

    m_bFinished = true;
    m_cDrawStep = -1;

    m_elementRect.reset();
    CalcRect();

    setDirty(false);
}

void ElementCircle::TransRotate(int cx, int cy, double angle, bool ccw)
{
    double tol = 1e-6;
    if (abs(angle) < tol)
    {
        return;
    }

    setDirty(true);

    int pcx = getCenter().x();
    int pcy = getCenter().y();
    double newPCX;
    double newPCY;
    BaseGeoUtil::rotateOldStyle(pcx, pcy, cx, cy, angle, newPCX, newPCY);
    MPoint pc = getCenter();
    pc.setX((int)newPCX);
    pc.setY((int)newPCY);
    setCenter(pc);

    int psx = getStart().x();
    int psy = getStart().y();
    double newPSX;
    double newPSY;
    BaseGeoUtil::rotateOldStyle(psx, psy, cx, cy, angle, newPSX, newPSY);
    setStart({ (int)newPSX, (int)newPSY });
//    m_bFinished = true;
//    m_cDrawStep = -1;
    update_new_data();

    m_elementRect.reset();
    CalcRect();

    setDirty(false);
}

void ElementCircle::TransDir()
{
    m_bCCW = !m_bCCW;
    m_bFinished = true;
    m_cDrawStep = -1;
}

int ElementCircle::mousePressEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
    QPoint point = paint_para->m_transform.inverted().map(event->pos());

    return 0;
}

int ElementCircle::mouseMoveEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList)
{
    if (ElementBase::GetEnableEditPoint() == 1)
    {
        setDirty(true);

        if (m_listPressPtIndex.count() != 0)
        {
//            QPoint point = paint_para->m_transform.inverted().map(event->pos());
            int tIndex = 0;
            MoveEditPoint(tIndex, ptLogic);

            foreach(auto nIndex, m_listPressPtIndex)
            {
                if (nIndex == PT_CIRCLE_START) {
                    //表示移动的是圆弧起点或终点
                    return 1;
                }
            }
        }

        setDirty(false);
    }

    return 0;
}

int ElementCircle::mouseReleaseEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
//    QPoint ptPos = paint_para->m_transform.inverted().map(event->pos());
    int nRes = 0;
    MPoint curPos = ptLogic;
    if (ElementBase::GetEnableEditPoint() == 1) {
        setDirty(true);

        int nLen = 4;
        foreach(auto nIndex, m_listPressPtIndex) {
            if (nIndex == 0 || nIndex == nLen - 1) {
                //表示移动的是最后一个节点
                //m_listPressPtIndex.clear();
                return 1;
            }
        }
        if(m_listPressPtIndex.count()==0){
            nRes = -1;
        }
        //m_listPressPtIndex.clear();
        setDirty(false);
    }
    else {
        if (m_cDrawStep == -1) {
            setCenter(curPos);
            m_cDrawStep = 0;
            setStart(curPos);
        }
        else if (m_cDrawStep == 0) {
            setStart(curPos);
            double d = BaseGeoUtil::ptToPtDist(getStart(), getCenter());
            setRadius(d);
            m_cDrawStep = -1;
        }
    }
    return 0;
}

void ElementCircle::hoverMoveEvent(QHoverEvent* event, MPoint ptLogic, QList<MPoint>& ptList)
{
//    QPoint ptPos = paint_para->m_transform.inverted().map(event->pos());
    MPoint curPos = ptLogic;

    if (m_cDrawStep == 0)
    {
        setStart(curPos);
    }
}

int ElementCircle::IsLineCrossCurve(CLineEx line)
{
    QList<CLineEx> t_BaseLineList;
    for (int i = 1; i < m_BasePointList.count(); i++)
    {
        CLineEx tmpline(m_BasePointList[i - 1].toPoint(), m_BasePointList[i].toPoint());
        t_BaseLineList.append(tmpline);
    }

    foreach(auto tline, t_BaseLineList)
    {
        if (CadMath::IsACross(line, tline))
        {
            t_BaseLineList.clear();
            return 1;
        }
    }

    t_BaseLineList.clear();

    MPoint segPS = toMPoint(line.GetQpt1());
    MPoint segPE = toMPoint(line.GetQpt2());
    MPoint pc = getCenter();
    int r = getRadius();

    //int tol = 100;
    double ratio = 0.05;

    double scDist = BaseGeoUtil::ptToPtDist(segPS, pc);
    double curRatio = abs(scDist - r) / r * 1.0;
    if (curRatio < ratio)
    {
        return 1;
    }

    double ecDist = BaseGeoUtil::ptToPtDist(segPE, pc);
    curRatio = abs(ecDist - r) / r * 1.0;
    if (curRatio < ratio)
    {
        return 1;
    }

    return -1;
}

int ElementCircle::CatchOnElement(CRectEx rt, QTransform screenTrans, MPoint* ptCross)
{
    MPoint ptMouse;
    ptMouse.setX(rt.Xmin + (rt.Xmax - rt.Xmin) / 2);
    ptMouse.setY(rt.Ymin + (rt.Ymax - rt.Ymin) / 2);

    // rect is close to the start point
    int w = rt.Width();
    auto ps = getStart();
    double distToPS = BaseGeoUtil::ptToPtDist(ptMouse, ps);
    if (abs(distToPS) < w)
    {
        ptCross->setX(ps.x());
        ptCross->setY(ps.y());
        return 0;
    }

    auto pc = getCenter();
    int pcx = pc.x();
    int pcy = pc.y();
    int halfW = w / 2;
    int r = getRadius();

    bool bRectInterCircle = false;
    double dist = BaseGeoUtil::ptToPtDist(pc, ptMouse);
    if (abs(dist - r) < halfW)
    {
        bRectInterCircle = true;
    }

    if (bRectInterCircle)
    {
        MxPoint pcToPt{ ptMouse.x() - pc.x(), ptMouse.y() - pc.y() };
        GeoDoublePoint normalizedDir = BaseGeoUtil::normalize(pcToPt);

        if (ptCross)
        {
            ptCross->setX(pc.x() + normalizedDir.x * r);
            ptCross->setY(pc.y() + normalizedDir.y * r);
        }

        return 0;
    }

    int iPtIndex = -1;
    return iPtIndex;
}

void ElementCircle::CircleToPolyline()
{
    m_BasePointList.clear();

    int d = getRadius() * 2;
    if (d < 100 && d > 0)
    {
        setRadius(10000);
    }

    //BezierCircle(MPoint(m_x-m_ndw/2,m_y-m_ndh/2),m_ndw/2,m_ndh/2);//微米为单位，圆心和直径
    CalcRect();
}

/** 圆弧离散 转弧度制离散
         * @brief ElementCircle::div_circle
         * @param m_BasePointList
         * @param x
         * @param y
         * @param r
         * @param startAngle
         * @param endAngle
         * @param Convexity
         */
void ElementCircle::div_circle(QList<MPoint>& BasePointList, double x, double y, double r, double startAngle, double endAngle, double Convexity)//xy对应圆心坐标,r为半径,size用于设置划分的间距
{
    //angle_step = 0;//一小步的弧度
    ////angle_step = size / r;
    double angle_step = abs(endAngle - startAngle) / 3.6;
    double x_out, y_out;

    double start;
    double end;
    double div;

    //大于0是逆时针
    if (Convexity >= 0)
    {
        if (startAngle > endAngle)
        {
            endAngle += 360;
        }
        start = startAngle * PI / 180.0;
        end = endAngle * PI / 180.0;
        div = abs(end - start) / angle_step;

        //边界条件的问题 double的话 不能直接用原值来判断  所以我加了0.001
        for (double i = start; i < end + 0.001 * div; i += div)
        {
            x_out = r * cos(i) + x;
            y_out = r * sin(i) + y;

            BasePointList.append(MPoint(x_out, y_out));
        }
    }
    else
    {
        if (startAngle < endAngle)
        {
            endAngle -= 360;
        }
        start = startAngle * PI / 180.0;
        end = endAngle * PI / 180.0;
        div = abs(end - start) / angle_step;

        for (double i = start; i > end - 0.001 * div; i -= div)
        {
            x_out = r * cos(i) + x;
            y_out = r * sin(i) + y;

            BasePointList.append(MPoint(x_out, y_out));
        }
    }

    //if (points.size() > 0)
    //	points.push_back({ "1",points[0].Position,0 });
}

/** 按设定线段长度离散整圆
 * @brief ElementCircle_1::div_circle_pri
 * @param BasePointList
 * @param x X轴圆心 mm为单位
 * @param y Y轴圆心
 * @param r 半径
 * @param size 线段长度
 */
void ElementCircle::div_circle_pri(QList<MPoint>& BasePointList, double x, double y, double r, double size)
{
    double angle_step = 0;//一小步的弧度
    angle_step = size / r;
    double x_out, y_out;
    MPoint ptFirst;

    for (int i = 0; i < 2 * M_PI / angle_step; i++)
    {
        x_out = x + r * cos(i * angle_step);
        y_out = y + r * sin(i * angle_step);
        MPoint pt = MPoint(x_out * DATA_UNIT, y_out * DATA_UNIT);
        if (i == 0) {
            ptFirst = pt;
        }
        BasePointList.append(pt);
    }
    BasePointList.append(ptFirst);
}

//参数3.
void ElementCircle::BezierCircle(MPoint center, int radius, int radiusY, int SubDevNum)
{
    //4个数据点
    MPoint point0 = MPoint(center.x() + radius, center.y());
    MPoint point90 = MPoint(center.x(), center.y() + radiusY);
    MPoint point180 = MPoint(center.x() - radius, center.y());
    MPoint point270 = MPoint(center.x(), center.y() - radiusY);

    QVector<MPoint> vertexSet(4);
    vertexSet[0] = point0;
    vertexSet[1] = point90;
    vertexSet[2] = point180;
    vertexSet[3] = point270;

    double h = radius * 0.552284749831;

    //8个控制点 用90度圆弧 算出控制点AB  三阶贝塞尔   两个数据点和两个控制点  为一组
    MPoint point0U = MPoint(center.x() + radius, center.y() + h);
    MPoint point0D = MPoint(center.x() + radius, center.y() - h);
    MPoint point90L = MPoint(center.x() - h, center.y() + radiusY);
    MPoint point90R = MPoint(center.x() + h, center.y() + radiusY);
    MPoint point180U = MPoint(center.x() - radius, center.y() + h);
    MPoint point180D = MPoint(center.x() - radius, center.y() - h);
    MPoint point270L = MPoint(center.x() - h, center.y() - radiusY);
    MPoint point270R = MPoint(center.x() + h, center.y() - radiusY);

    //细分精度  将1/4圆分为25等分 总共就是100等分

    double t, xi1, yi1;

    SubDevNum /= 4.0;

    double startIndex = (SubDevNum * 4.0) / 360.0;
    double endIndex = SubDevNum * 4.0;
    for (double ci = startIndex; ci < endIndex; ci++)
    {
        if (ci < SubDevNum)
        {
            t = ci / SubDevNum;
            xi1 = pow((1 - t), 3) * point0.x() + 3 * pow((1 - t), 2) * t * point0U.x() + 3 * (1 - t) * pow(t, 2) * point90R.x() + pow(t, 3) * point90.x();
            yi1 = pow((1 - t), 3) * point0.y() + 3 * pow((1 - t), 2) * t * point0U.y() + 3 * (1 - t) * pow(t, 2) * point90R.y() + pow(t, 3) * point90.y();

            //            if ((ci + 1) > endIndex)
            //                t = endIndex / SubDevNum;
            //            else
            //                t = (ci + 1) / SubDevNum;

            //            xi2 = pow((1 - t), 3) * point0.x() + 3 * pow((1 - t), 2) * t * point0U.x() + 3 * (1 - t) * pow(t, 2) * point90R.x() + pow(t, 3) * point90.x();
            //            yi2 = pow((1 - t), 3) * point0.y() + 3 * pow((1 - t), 2) * t * point0U.y() + 3 * (1 - t) * pow(t, 2) * point90R.y() + pow(t, 3) * point90.y();
        }
        else if (ci >= SubDevNum && ci < 2 * SubDevNum)
        {
            t = (ci - SubDevNum) / SubDevNum;
            xi1 = pow((1 - t), 3) * point90.x() + 3 * pow((1 - t), 2) * t * point90L.x() + 3 * (1 - t) * pow(t, 2) * point180U.x() + pow(t, 3) * point180.x();
            yi1 = pow((1 - t), 3) * point90.y() + 3 * pow((1 - t), 2) * t * point90L.y() + 3 * (1 - t) * pow(t, 2) * point180U.y() + pow(t, 3) * point180.y();

            //            if (((ci - SubDevNum) + 1) > endIndex)
            //                t = endIndex / SubDevNum;
            //            else
            //                t = ((ci - SubDevNum) + 1) / SubDevNum;
            //            xi2 = pow((1 - t), 3) * point90.x() + 3 * pow((1 - t), 2) * t * point90L.x() + 3 * (1 - t) * pow(t, 2) * point180U.x() + pow(t, 3) * point180.x();
            //            yi2 = pow((1 - t), 3) * point90.y() + 3 * pow((1 - t), 2) * t * point90L.y() + 3 * (1 - t) * pow(t, 2) * point180U.y() + pow(t, 3) * point180.y();
        }
        else if (ci >= 2 * SubDevNum && ci < 3 * SubDevNum)
        {
            t = (ci - 2 * SubDevNum) / SubDevNum;
            xi1 = pow((1 - t), 3) * point180.x() + 3 * pow((1 - t), 2) * t * point180D.x() + 3 * (1 - t) * pow(t, 2) * point270L.x() + pow(t, 3) * point270.x();
            yi1 = pow((1 - t), 3) * point180.y() + 3 * pow((1 - t), 2) * t * point180D.y() + 3 * (1 - t) * pow(t, 2) * point270L.y() + pow(t, 3) * point270.y();

            //            if (((ci - 2 * SubDevNum) + 1) > endIndex)
            //                t = endIndex / SubDevNum;
            //            else
            //                t = ((ci - 2 * SubDevNum) + 1) / SubDevNum;
            //            xi2 = pow((1 - t), 3) * point180.x() + 3 * pow((1 - t), 2) * t * point180D.x() + 3 * (1 - t) * pow(t, 2) * point270L.x() + pow(t, 3) * point270.x();
            //            yi2 = pow((1 - t), 3) * point180.y() + 3 * pow((1 - t), 2) * t * point180D.y() + 3 * (1 - t) * pow(t, 2) * point270L.y() + pow(t, 3) * point270.y();
        }
        else
        {
            t = (ci - 3 * SubDevNum) / SubDevNum;
            xi1 = pow((1 - t), 3) * point270.x() + 3 * pow((1 - t), 2) * t * point270R.x() + 3 * (1 - t) * pow(t, 2) * point0D.x() + pow(t, 3) * point0.x();
            yi1 = pow((1 - t), 3) * point270.y() + 3 * pow((1 - t), 2) * t * point270R.y() + 3 * (1 - t) * pow(t, 2) * point0D.y() + pow(t, 3) * point0.y();

            //            if (((ci - 3 * SubDevNum) + 1) > endIndex)
            //                t = endIndex / SubDevNum;
            //            else
            //                t = ((ci - 3 * SubDevNum) + 1) / SubDevNum;
            //            xi2 = pow((1 - t), 3) * point270.x() + 3 * pow((1 - t), 2) * t * point270R.x() + 3 * (1 - t) * pow(t, 2) * point0D.x() + pow(t, 3) * point0.x();
            //            yi2 = pow((1 - t), 3) * point270.y() + 3 * pow((1 - t), 2) * t * point270R.y() + 3 * (1 - t) * pow(t, 2) * point0D.y() + pow(t, 3) * point0.y();
        }

        m_BasePointList.append(MPoint(xi1, yi1));
    }

    m_BasePointList.append(m_BasePointList[0]);
    vertexSet.clear();
}

void ElementCircle::CircleToPolyline_2()
{
    m_BasePointList.clear();
    BezierCircle_2(getCenter(), m_nRadius);//微米为单位，圆心和直径
}

//参数3.
void ElementCircle::BezierCircle_2(MPoint center, int radius, int SubDevNum)
{
    //4个数据点
    MPoint point0 = MPoint(center.x() + radius, center.y());
    MPoint point90 = MPoint(center.x(), center.y() + radius);
    MPoint point180 = MPoint(center.x() - radius, center.y());
    MPoint point270 = MPoint(center.x(), center.y() - radius);

    QVector<MPoint> vertexSet(4);
    vertexSet[0] = point0;
    vertexSet[1] = point90;
    vertexSet[2] = point180;
    vertexSet[3] = point270;

    double h = radius * 0.552284749831;

    //8个控制点 用90度圆弧 算出控制点AB  三阶贝塞尔   两个数据点和两个控制点  为一组
    MPoint point0U = MPoint(center.x() + radius, center.y() + h);
    MPoint point0D = MPoint(center.x() + radius, center.y() - h);
    MPoint point90L = MPoint(center.x() - h, center.y() + radius);
    MPoint point90R = MPoint(center.x() + h, center.y() + radius);
    MPoint point180U = MPoint(center.x() - radius, center.y() + h);
    MPoint point180D = MPoint(center.x() - radius, center.y() - h);
    MPoint point270L = MPoint(center.x() - h, center.y() - radius);
    MPoint point270R = MPoint(center.x() + h, center.y() - radius);

    //细分精度  将1/4圆分为25等分 总共就是100等分 先看看能不能画出来

    double t, xi1, yi1;

    SubDevNum /= 4.0;

    double startIndex = (SubDevNum * 4.0) / 360.0;
    double endIndex = SubDevNum * 4.0;
    for (double ci = startIndex; ci < endIndex; ci++)
    {
        if (ci < SubDevNum)
        {
            t = ci / SubDevNum;
            xi1 = pow((1 - t), 3) * point0.x() + 3 * pow((1 - t), 2) * t * point0U.x() + 3 * (1 - t) * pow(t, 2) * point90R.x() + pow(t, 3) * point90.x();
            yi1 = pow((1 - t), 3) * point0.y() + 3 * pow((1 - t), 2) * t * point0U.y() + 3 * (1 - t) * pow(t, 2) * point90R.y() + pow(t, 3) * point90.y();

            //            if ((ci + 1) > endIndex)
            //                t = endIndex / SubDevNum;
            //            else
            //                t = (ci + 1) / SubDevNum;

            //            xi2 = pow((1 - t), 3) * point0.x() + 3 * pow((1 - t), 2) * t * point0U.x() + 3 * (1 - t) * pow(t, 2) * point90R.x() + pow(t, 3) * point90.x();
            //            yi2 = pow((1 - t), 3) * point0.y() + 3 * pow((1 - t), 2) * t * point0U.y() + 3 * (1 - t) * pow(t, 2) * point90R.y() + pow(t, 3) * point90.y();
        }
        else if (ci >= SubDevNum && ci < 2 * SubDevNum)
        {
            t = (ci - SubDevNum) / SubDevNum;
            xi1 = pow((1 - t), 3) * point90.x() + 3 * pow((1 - t), 2) * t * point90L.x() + 3 * (1 - t) * pow(t, 2) * point180U.x() + pow(t, 3) * point180.x();
            yi1 = pow((1 - t), 3) * point90.y() + 3 * pow((1 - t), 2) * t * point90L.y() + 3 * (1 - t) * pow(t, 2) * point180U.y() + pow(t, 3) * point180.y();

            //            if (((ci - SubDevNum) + 1) > endIndex)
            //                t = endIndex / SubDevNum;
            //            else
            //                t = ((ci - SubDevNum) + 1) / SubDevNum;
            //            xi2 = pow((1 - t), 3) * point90.x() + 3 * pow((1 - t), 2) * t * point90L.x() + 3 * (1 - t) * pow(t, 2) * point180U.x() + pow(t, 3) * point180.x();
            //            yi2 = pow((1 - t), 3) * point90.y() + 3 * pow((1 - t), 2) * t * point90L.y() + 3 * (1 - t) * pow(t, 2) * point180U.y() + pow(t, 3) * point180.y();
        }
        else if (ci >= 2 * SubDevNum && ci < 3 * SubDevNum)
        {
            t = (ci - 2 * SubDevNum) / SubDevNum;
            xi1 = pow((1 - t), 3) * point180.x() + 3 * pow((1 - t), 2) * t * point180D.x() + 3 * (1 - t) * pow(t, 2) * point270L.x() + pow(t, 3) * point270.x();
            yi1 = pow((1 - t), 3) * point180.y() + 3 * pow((1 - t), 2) * t * point180D.y() + 3 * (1 - t) * pow(t, 2) * point270L.y() + pow(t, 3) * point270.y();

            //            if (((ci - 2 * SubDevNum) + 1) > endIndex)
            //                t = endIndex / SubDevNum;
            //            else
            //                t = ((ci - 2 * SubDevNum) + 1) / SubDevNum;
            //            xi2 = pow((1 - t), 3) * point180.x() + 3 * pow((1 - t), 2) * t * point180D.x() + 3 * (1 - t) * pow(t, 2) * point270L.x() + pow(t, 3) * point270.x();
            //            yi2 = pow((1 - t), 3) * point180.y() + 3 * pow((1 - t), 2) * t * point180D.y() + 3 * (1 - t) * pow(t, 2) * point270L.y() + pow(t, 3) * point270.y();
        }
        else
        {
            t = (ci - 3 * SubDevNum) / SubDevNum;
            xi1 = pow((1 - t), 3) * point270.x() + 3 * pow((1 - t), 2) * t * point270R.x() + 3 * (1 - t) * pow(t, 2) * point0D.x() + pow(t, 3) * point0.x();
            yi1 = pow((1 - t), 3) * point270.y() + 3 * pow((1 - t), 2) * t * point270R.y() + 3 * (1 - t) * pow(t, 2) * point0D.y() + pow(t, 3) * point0.y();

            //            if (((ci - 3 * SubDevNum) + 1) > endIndex)
            //                t = endIndex / SubDevNum;
            //            else
            //                t = ((ci - 3 * SubDevNum) + 1) / SubDevNum;
            //            xi2 = pow((1 - t), 3) * point270.x() + 3 * pow((1 - t), 2) * t * point270R.x() + 3 * (1 - t) * pow(t, 2) * point0D.x() + pow(t, 3) * point0.x();
            //            yi2 = pow((1 - t), 3) * point270.y() + 3 * pow((1 - t), 2) * t * point270R.y() + 3 * (1 - t) * pow(t, 2) * point0D.y() + pow(t, 3) * point0.y();
        }

        m_BasePointList.append(MPoint(xi1, yi1));
    }

    m_BasePointList.append(m_BasePointList[0]);
    vertexSet.clear();
}

MPoint ElementCircle::GetFirstPoint() const
{
    if (m_BasePointList.count() == 0)
    {
        return m_ptCircleList[PT_CIRCLE_START];
    }
    return m_BasePointList.first();
}

MPoint ElementCircle::GetLastPoint() const
{
    MPoint pt(0, 0);
    if (m_BasePointList.count() > 0)
    {
        pt = m_BasePointList.last();
    }
    else
    {
        return m_ptCircleList[PT_CIRCLE_START];
    }

    return pt;
}

void ElementCircle::SetFirstPoint(MPoint pt)
{
}

void ElementCircle::SetLastPoint(MPoint pt)
{
}

double ElementCircle::GetCurveLen() const
{
    double sumLen = 0;

    int nLen = m_BasePointList.count();
    for (int i = 0; i < nLen - 1; i++) {
        sumLen += CadMath::ndist(m_BasePointList[i].toPoint(), m_BasePointList[i + 1].toPoint());
    }

    return sumLen;
}

int ElementCircle::GetCurvePulLen(double dPul) const
{
    int sumLen = 0;

    int nLen = m_BasePointList.count();
    for (int i = 0; i < nLen - 1; i++) {
        int mslen = 0;
        mslen = CadMath::ndist(m_BasePointList[i].toPoint(), m_BasePointList[i + 1].toPoint());
        int nPullen = mslen * dPul / DATA_UNIT;
        sumLen += nPullen;
    }

    return sumLen;
}

void ElementCircle::XMirror(int x) {
    //    setDirty(true);

    for (int i = 0; i < 2; i++)
    {
        //        m_ptCircleList[i] = BaseGeoUtil::xMirror(m_ptCircleList[i], x);
        int tlen = m_ptCircleList[i].x() - x;
        int tx = m_ptCircleList[i].x() - 2 * tlen;
        m_ptCircleList[i].setX(tx);
    }
    m_elementRect.reset();
    m_bCCW = !m_bCCW;
    //    m_bFinished = true;
    //    m_cDrawStep = -1;
    update_new_data();
    //    setDirty(false);
}

void ElementCircle::YMirror(int y)
{
    //    setDirty(true);
    for (int i = 0; i < 2; i++)
    {
        //        m_ptCircleList[i] = BaseGeoUtil::yMirror(m_ptCircleList[i], y);
        int tlen = m_ptCircleList[i].y() - y;
        int ty = m_ptCircleList[i].y() - 2 * tlen;
        m_ptCircleList[i].setY(ty);
    }
    m_elementRect.reset();
    m_bCCW = !m_bCCW;
//    m_bFinished = true;
//    m_cDrawStep = -1;
    update_new_data();

    //    setDirty(false);
}

void ElementCircle::XMirrorLayer(int x, unsigned char cLayer)
{
    if(m_cLayer!=cLayer){
        return;
    }
    for (int i = 0; i < 2; i++)
    {
        int tlen = m_ptCircleList[i].x() - x;
        int tx = m_ptCircleList[i].x() - 2 * tlen;
        m_ptCircleList[i].setX(tx);
    }
    m_elementRect.reset();
    m_bCCW = !m_bCCW;
    update_new_data();
}

void ElementCircle::YMirrorLayer(int y, unsigned char cLayer)
{
    if(m_cLayer!=cLayer){
        return;
    }
    for (int i = 0; i < 2; i++)
    {
        int tlen = m_ptCircleList[i].y() - y;
        int ty = m_ptCircleList[i].y() - 2 * tlen;
        m_ptCircleList[i].setY(ty);
    }
    m_elementRect.reset();
    m_bCCW = !m_bCCW;
    update_new_data();
}

ElementBase* ElementCircle::Clone(void)
{
    ElementCircle* pCircle = new ElementCircle();

    int nLen = m_BasePointList.size();
    for (int i = 0; i < nLen; i++)
    {
        pCircle->m_BasePointList.append(m_BasePointList[i]);
    }

    pCircle->setCenter(getCenter());
    pCircle->setStart(getStart());
    pCircle->setRadius(getRadius());
    pCircle->setCCW(getCCW());

    //    auto leadInEles = getLeadInElements();
    //    pCircle->setLeadInElements(leadInEles);
    //    auto leadOutEles = getLeadOutElements();
    //    pCircle->setLeadOutElements(leadOutEles);

    CloneBase(pCircle);
    pCircle->m_bFinished = true;
    pCircle->m_cDrawStep = -1;

    return pCircle;
}

int ElementCircle::GetAllPoint(QList<MPoint>& tPtList)
{
    int nLen = m_BasePointList.count();
    for (int i = 0; i < nLen; i++) {
        MPoint pt = m_BasePointList[i];
        if(m_cTechType != TECH_RING_CUT){
            pt.SetEnableEquidis(1);
        }
        else{
            pt.SetEnableEquidis(0);
        }
        //pt.SetRadius(m_nRadius);
        tPtList.append(pt);
    }

    return nLen;
}

int ElementCircle::GetCatchPoint(QList<MPoint>& tPtList)
{
    int nLen = 2;
    for (int i = 0; i < nLen; i++) {
        tPtList.append(m_ptCircleList[i]);
    }
    ElementBase::GetCatchPoint(tPtList);
    return  nLen;
}

int ElementCircle::GetAllFeedPoint(QList<MPoint>& tPtList, QList<int>& tFlagList)
{
    int nSumDis = 0;
    int nLen = m_BasePointList.size();
    int nCount = 0;

    if (nLen > 0) {
        tPtList.append(m_BasePointList[0]);
        tFlagList.append(0);

        nCount++;
        for (int i = 1; i < nLen; i++) {
            double dis = 0;
            double tangleArc = 3.14;
            CadMath::DistancePP(m_BasePointList[i - 1].toPoint(), m_BasePointList[i].toPoint(), dis);
            if ((i + 1) < nLen) {
                tangleArc = CadMath::CalculateAngleLL(m_BasePointList[i - 1].x(), m_BasePointList[i - 1].y(),
                    m_BasePointList[i].x(), m_BasePointList[i].y(), m_BasePointList[i + 1].x(), m_BasePointList[i + 1].y());
            }
            double  tangle = CadMath::RadianToAngle(tangleArc);
            tangle = qAbs(tangle);
            if (dis < 10 && i < nLen - 1 /*&&tangle>30*/) {
                m_BasePointList.removeAt(i);
                i--;
                nLen--;
            }
            else {
                tPtList.append(m_BasePointList[i]);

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

int ElementCircle::GetAllFeedPoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList)
{
    int nSumDis = 0;
    int nGluePointSumDis = 0;
    int nLen = m_BasePointList.size();
    int nCount = 0;
    foreach(auto pEle, m_leaderInList) {
        pEle->GetAllFeedPoint_1(tPtList, tFlagList, tSumList);
    }

    if (nLen > 0) {
        tPtList.append(m_BasePointList[0]);
        tFlagList.append(0);
        tSumList.append(0);
        int nRecordIndex = 0;//记录趋势变化节点序号

        nCount++;
        for (int i = 1; i < nLen; i++) {
            double dis = 0;
            double tangleArc = 3.14;
            CadMath::DistancePP(m_BasePointList[i - 1].toPoint(), m_BasePointList[i].toPoint(), dis);

            if (dis < 20 && i < nLen - 1 /*&&tangle>30*/) {//删除微小线段
                m_BasePointList.removeAt(i);
                i--;
                nLen--;
            }
            else {
                double dis2 = 0;
                if ((i + 1) < nLen) {
                    CadMath::DistancePP(m_BasePointList[i].toPoint(), m_BasePointList[i + 1].toPoint(), dis2);
                    if (dis2 < 20) {
                        m_BasePointList.removeAt(i);
                        i--;
                        nLen--;
                        continue;
                    }

                    tangleArc = CadMath::CalculateAngleLL(m_BasePointList[i - 1].x(), m_BasePointList[i - 1].y(),
                        m_BasePointList[i].x(), m_BasePointList[i].y(), m_BasePointList[i + 1].x(), m_BasePointList[i + 1].y());
                }
                else {//i+1==nLen  最后一个点
                    tPtList.append(m_BasePointList[i]);
                    tFlagList.append(0);

                    nGluePointSumDis += dis;
                    tSumList.append(nGluePointSumDis);//把最后一段距离加起来
                    break;
                }
                double  tangle = CadMath::RadianToAngle(tangleArc);
                tangle = qAbs(tangle);

                tPtList.append(m_BasePointList[i]);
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
            int tCount = m_BasePointList.count();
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

int ElementCircle::GetAllGluePoint(QList<GluePoint>& tPtList)
{
    int nLen = m_ComparePoint.count();
    for (int i = 0; i < nLen; i++) {
        tPtList.append(m_ComparePoint[i]);
    }
    return nLen;
}

int ElementCircle::GetAllGluePoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList)
{
    int nSumDis = 0;
    int nGluePointSumDis = 0;
    int nLen = m_ComparePoint.size();
    int nCount = 0;

    if (nLen > 0) {
        tPtList.append(m_ComparePoint[0].get_point_value(0));
        tFlagList.append(0);
        tSumList.append(0);
        int nRecordIndex = 0;//记录趋势变化节点序号

        nCount++;
        for (int i = 1; i < nLen; i++) {
            double dis = 0;
            double tangleArc = 3.14;
            CadMath::DistancePP(m_ComparePoint[i - 1].get_point_value(0).toPoint(), m_ComparePoint[i].get_point_value(0).toPoint(), dis);

            if (dis < 20 && i < nLen - 1 /*&&tangle>30*/) {//删除微小线段
                m_ComparePoint.removeAt(i);
                i--;
                nLen--;
            }
            else {
                double dis2 = 0;
                if ((i + 1) < nLen) {
                    CadMath::DistancePP(m_ComparePoint[i].get_point_value(0).toPoint(), m_ComparePoint[i + 1].get_point_value(0).toPoint(), dis2);
                    if (dis2 < 20) {
                        m_ComparePoint.removeAt(i);
                        i--;
                        nLen--;
                        continue;
                    }

                    tangleArc = CadMath::CalculateAngleLL(m_ComparePoint[i - 1].get_point_value(0).x(), m_ComparePoint[i - 1].get_point_value(0).y(),
                        m_ComparePoint[i].get_point_value(0).x(), m_ComparePoint[i].get_point_value(0).y(), m_ComparePoint[i + 1].get_point_value(0).x(), m_ComparePoint[i + 1].get_point_value(0).y());
                }
                else {//i+1==nLen  最后一个点
                    tPtList.append(m_ComparePoint[i].get_point_value(0));
                    tFlagList.append(0);

                    nGluePointSumDis += dis;
                    tSumList.append(nGluePointSumDis);//把最后一段距离加起来
                    break;
                }
                double  tangle = CadMath::RadianToAngle(tangleArc);
                tangle = qAbs(tangle);

                tPtList.append(m_ComparePoint[i].get_point_value(0));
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
            int nCount = m_ComparePoint.count();
            tFlagList[nCount - 1] = 0;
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
    return  nCount;
}

int ElementCircle::GetAllGluePoint_2(QList<GluePoint>& tPtList)
{
    int nLen = m_BasePointList.count();
    for (int i = 0; i < nLen; i++) {
        tPtList.append(GluePoint(m_BasePointList[i], 0));
    }
    return nLen;
}

bool ElementCircle::isRectValid()
{
    if (!m_elementRect.has_value())
    {
        return false;
    }

    auto rect = CalcRect();
    return rect.isValid();
}

int ElementCircle::getDirty() const
{
    return m_bDirty;
}

void ElementCircle::setDirty(bool dirty)
{
    m_bDirty = dirty;
}

void ElementCircle::SetSelected(bool bSel)
{
    m_bSelected = bSel;
    if(bSel==false){
        m_listPressPtIndex.clear();
    }

}

unsigned int ElementCircle::setPointStartIndex(unsigned int nPointStartIndex)
{
    m_nPointStartIndex = nPointStartIndex+1;
    m_nPointEndIndex = m_nPointStartIndex;
    return m_nPointEndIndex;
}

unsigned int ElementCircle::getPointStartIndex()
{
    return m_nPointStartIndex;
}

unsigned int ElementCircle::getPointEndIndex()
{
    return m_nPointEndIndex;
}

void ElementCircle::CalSpeedLookAhead(double& tangle, double dis, double dis2, int& nSumDis, int& nRecordIndex, int& i, QList<int>& tFlagList)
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

void ElementCircle::CalDirChangeAhead(int nDirX, int nDirY, double dis, int i, int& nSumDis, int& nRecordIndex, QList<int>& tFlagList)
{
    if (true) {
        if (i == 1) {
            nSumDis += dis;
            tFlagList.append(0);
            //求与趋势变化节点对比，求出趋势状态
            nDirX = m_BasePointList[i].x() - m_BasePointList[i - 1].x();
            nDirY = m_BasePointList[i].y() - m_BasePointList[i - 1].y();
            if (nDirX < 0) { nDirX = -1; }
            if (nDirX > 0) { nDirX = 1; }
            if (nDirY < 0) { nDirY = -1; }
            if (nDirY > 0) { nDirY = 1; }
        }
        else {
            //对比上一个点查看曲线趋势是否有出现变向
            int tndirX = m_BasePointList[i].x() - m_BasePointList[i - 1].x();
            int tndirY = m_BasePointList[i].y() - m_BasePointList[i - 1].y();
            if (tndirX < 0) { tndirX = -1; }
            if (tndirX == 0) {
                tndirX = nDirX;
            }
            if (tndirX > 0) { tndirX = 1; }
            if (tndirY < 0) { tndirY = -1; }
            if (tndirY > 0) { tndirY = 1; }
            if (tndirY) {
                tndirY = nDirY;
            }
            //出现曲线趋势发生变向
            if (tndirX != nDirX || tndirY != nDirY) {
                if (nSumDis < g_dSmallSize * DATA_UNIT) {
                    tFlagList.append(nSumDis);//把小图实际长度记录起来
                    //从记录点的索引到当前点的索引，速度都设置为小图速度
                    for (int n = nRecordIndex; n < i; n++) {
                        tFlagList[n] = nSumDis;
                    }
                    //记录点索引修改为当前点索引
                }
                else {
                    tFlagList.append(0);
                }
                nRecordIndex = i - 1;//记录换趋势的节点索引
                nSumDis = 0;//累加长度清零，重进进行下一段累加
            }
            else {
                nSumDis += dis;
                tFlagList.append(0);
            }
            nDirX = tndirX;
            nDirY = tndirY;
        }
    }
}

/** 在拐弯角度小于110度的拐点会统计与上一个符合条件的拐点之间的距离，使用tSumList列表数据时，需要把非零的数据节点往前移动一个档位
 * @brief ElementPolyline::CalGluePoint
 * @param tangle
 * @param dis
 * @param nGluePointSumDis
 * @param tSumList
 */
void ElementCircle::CalGluePoint(double tangle, double dis, int& nGluePointSumDis, QList<int>& tSumList)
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

void ElementCircle::ShowEditPoint(int nWidth)
{
    if (nWidth == -1) {
        m_listHoverPtIndex.clear();
        //m_listPressPtIndex.clear();
    }

    int nLen = m_listHoverPtIndex.count();
    if (nLen == 0) {
        m_cCurMouseHoverWidth = 0;
    }
    else {
        m_cCurMouseHoverWidth = nWidth;
    }
}

void ElementCircle::SelEditPoint()
{
    m_listPressPtIndex.clear();
    foreach(auto nIndex, m_listHoverPtIndex) {
        m_listPressPtIndex.append(nIndex);
    }
}

void ElementCircle::MoveEditPoint(int nPtIndex, MPoint ptNew)
{
    int   nLen = 4;
    foreach(auto nIndex, m_listPressPtIndex) {
        if (nIndex >= nLen) {
            nIndex = nLen - 1;
        }
        if (nIndex != PT_CIRCLE_CENTER) {
            MPoint ptTmp = m_ptCircleList[nIndex];
            m_ptCircleList[nIndex] = ptNew;
            for(int i=0;i<POINT_TECH_LEN;i++){
                m_ptCircleList[nIndex].m_TechInfoList[i]=ptTmp.m_TechInfoList[i];
            }
            qDebug() << "ARC PT Index=" << nIndex;
        }
    }

    m_bFinished = true;
    m_cDrawStep = -1;
}

void ElementCircle::AddEditPoint(int nPtIndex)
{
}

void ElementCircle::DeleteEditPoint(int nPtIndex)
{
}

MPoint ElementCircle::GetPoint(int nPtIndex)
{
    MPoint pt;
    return pt;
}

void ElementCircle::AddPoint(MPoint pt)
{
    m_BasePointList.append(pt);
}

/**
 * @brief ElementCircle::GetEditPoint
 * @param tPtList 被编辑的节点坐标
 * @return  节点数量
 */
int ElementCircle::GetEditPoint(QList<MPoint>& tPtList)
{
    int nLen = m_listPressPtIndex.count();
    for (int i = 0; i < nLen; i++)
    {
        tPtList.append(m_ptCircleList[m_listPressPtIndex[i]]);
    }
    return nLen;
}

int ElementCircle::SetEditPointTechInfo(int nValue, int nIndex)
{
    int nLen = m_listPressPtIndex.count();
    for (int i = 0; i < nLen; i++) {
        m_ptCircleList[m_listPressPtIndex[i]].SetEditPointTechInfo(nValue,nIndex);
    }
    m_listPressPtIndex.clear();
    return nLen;
}

int ElementCircle::ResetAllPointTechInfo(int nValue, int nIndex)
{
    int nLen = 2;
    for(int i=0;i<nLen;i++){
        m_ptCircleList[i].SetEditPointTechInfo(nValue,nIndex);
    }
    return nLen;
}

//修改起点
bool ElementCircle::ModifyStartPoint(CRectEx& rcSel, MPoint logicPt)
{
    bool bRes = false;
    return bRes;
}

int ElementCircle::BreakLine(CRectEx& rcSel, MPoint logicPt)
{
    int bRes = false;
    return bRes;
}

//设置坐标系参数
void ElementCircle::SetPaintPara(CadPaintPara* pPara)
{
    paint_para = pPara;
    ElementBase::SetPaintPara(pPara);
}

//平滑功能
void ElementCircle::ElementSmooth() {
}

//判断图形是否为空
bool ElementCircle::IsCurveEmpty() {
    bool bRes = true;
    return bRes;
}

//判断曲线选向(-1:顺时针1:逆时针0:无法判断方向)
int ElementCircle::GetCurveDir() {
    int tResult = 0;

    auto rect = CalcRect();

    int nLen = m_BasePointList.count();
    if (nLen < 3) {
        return 0;//节点小于3 无法判断旋向
    }
    //格林公式求出每个向量的曲线积分，计算代数和，如果为正值则是逆时针
    double sum = 0.0;
    for (int i = 0; i < nLen - 1; i++) {
        MPoint pt1 = m_BasePointList[i];
        MPoint pt2 = m_BasePointList[i + 1];
        sum += (-0.5 * (pt2.y() + pt1.y()) * (pt2.x() - pt1.x()));
    }
    if (sum > 0.0)//逆时针
        tResult = 1;
    else if (sum < 0.0)
        tResult = -1;

    return tResult;
}

ElementBase* ElementCircle::GetAvoidCurve(CLineEx tline, QString& strErr)
{
    ElementBase* pBase1 = new ElementPolyline();
    ElementBase* pBase2 = new ElementPolyline();
    bool bRes = false;
    int nCalLen = 0;
    int nCrossTimes = 0;
    int nCrossType = 0;//2.存在T形相交
    MPoint ptStart = MPoint(int(tline.pt1.x * DATA_UNIT), int(tline.pt1.y * DATA_UNIT));
    QList<QPoint> ptCrossList;//记录交点坐标
    QList<int> nCrossIndex;//记录产生交点的段号
    QList<int> nCrossSum;//记录每一段的长度

    int nLen = m_BasePointList.count();
    for (int i = 1; i < nLen; i++) {//获取交点信息与段长等数据
        CLineEx tPtLine(m_BasePointList[i - 1].toPoint(), m_BasePointList[i].toPoint());
        //判断两线段是否有交点
        int bCross = false;//CCadMath_1::IsACrossType(tPtLine,tline);
        bool bRes = tPtLine.fun(tline);
        if (bRes == true) {
            bCross = 1;
        }
        else {
            bCross = 0;
        }

        //以两个交点判断作为依据认为空走线穿过避让区，但需要区分线段相交方式
        //1.如果只有一个交点的情况下，线段T形相交是允许的，线段十字相交不允许
        //2.如果有两个以上交点，线段T形相交和十字相交都是允许的
        if (bCross != 0 && nCrossTimes == 0) {
            nCrossTimes++;
            if (bCross == 2) {
                nCrossType = bCross;
            }
            nCrossIndex.append(i);
            QPoint ptCross = CadMath::GetCross(tPtLine, tline);
            ptCrossList.append(ptCross);
            //开始累计线段长度
        }
        else if (bCross != 0 && nCrossTimes != 0) {
            nCrossTimes++;
            if (bCross == 2) {
                nCrossType = bCross;
            }
            nCrossIndex.append(i);//记录当前交点所在段号
            QPoint ptCross = CadMath::GetCross(tPtLine, tline);
            ptCrossList.append(ptCross);//记录交点坐标
            nCalLen += tPtLine.GetLength();
            nCrossSum.append(nCalLen);//记录上一交点到当前交点的长度
            nCalLen = 0;
        }
        else {//没有交点往下遍历时，叠加已经遍历的线段长度
            if (nCrossTimes >= 1) {
                nCalLen += tPtLine.GetLength();
            }
        }
    }

    if (nCrossTimes == 0) {
        bRes = false;//没有交点
        delete pBase1;
        pBase1 = nullptr;
        delete pBase2;
        pBase2 = nullptr;
        strErr = "";
    }
    else if (nCrossTimes == 1 && nCrossType != 2) {
        bRes = false;
        delete pBase1;
        pBase1 = nullptr;
        delete pBase2;
        pBase2 = nullptr;
        strErr = ("加工曲线在避让区域内，请修改图形确保避让曲线内没有加工图形");
    }
    else if (nCrossTimes > 1 || (nCrossTimes == 1 && nCrossType == 2)) {//有两个以上的交点
        bRes = true;
        //查找离空走线段起点最近的交点
        QPoint ptStart = tline.GetQpt1();
        int nStartCount = ptCrossList.count();
        int nStartIndex = 0;
        int ndist = 99999999;
        for (int i = 0; i < nStartCount; i++) {
            int ncurdist = CadMath::ndist(ptStart, ptCrossList[i]);
            if (ncurdist < ndist) {
                ndist = ncurdist;
                nStartIndex = i;
            }
        }
        int nSrcStartPtIndex = nCrossIndex[nStartIndex];//得到起始点所在段号
        //查找离空走线段末点最近的交点
        QPoint ptEnd = tline.GetQpt2();
        int nEndCount = ptCrossList.count();
        int nEndIndex = 0;
        ndist = 99999999;
        for (int i = 0; i < nEndCount; i++) {
            int ncurdist = CadMath::ndist(ptEnd, ptCrossList[i]);
            if (ncurdist < ndist) {
                ndist = ncurdist;
                nEndIndex = i;
            }
        }
        int nSrcEndPtIndex = nCrossIndex[nEndIndex];//得到末尾点所在段号

        pBase1->AddPoint(toMPoint(ptCrossList[nStartIndex]));//添加起始交点
        pBase2->AddPoint(toMPoint(ptCrossList[nStartIndex]));
        //判断起始点段号与末尾点段号的大小，求出两个方向的曲线数据，然后选出距离短的曲线作为结果数据
        if (nSrcStartPtIndex < nSrcEndPtIndex) {
            int nCurIndex = nSrcStartPtIndex;
            //正方向增加索引直到末尾点
            while (true) {
                if (nCurIndex == nSrcEndPtIndex) {
                    //pBase1->AddPoint(ptEnd);
                    break;
                }
                pBase1->AddPoint(m_BasePointList[nCurIndex]);
                nCurIndex++;
            }
            //负方向减小索引直到末尾点
            nCurIndex = nSrcStartPtIndex - 1;
            if (nCurIndex < 0) {
                nCurIndex = nLen - 1;
            }
            while (true) {
                pBase2->AddPoint(m_BasePointList[nCurIndex]);
                if (nCurIndex == nSrcEndPtIndex) {
                    //pBase2->AddPoint(ptEnd);
                    break;
                }
                if (nCurIndex == 0) {
                    nCurIndex = nLen;
                }
                nCurIndex--;
            }
        }
        else if (nSrcStartPtIndex > nSrcEndPtIndex) {
            int nCurIndex = nSrcStartPtIndex;
            //正方向增加索引直到末尾点
            while (true) {
                if (nCurIndex == nSrcEndPtIndex) {
                    //pBase1->AddPoint(ptEnd);
                    break;
                }
                pBase1->AddPoint(m_BasePointList[nCurIndex]);
                if (nCurIndex == nLen - 1) {
                    nCurIndex = -1;
                }
                nCurIndex++;
            }
            //负方向减小索引直到末尾点
            nCurIndex = nSrcStartPtIndex - 1;
            if (nCurIndex < 0) {
                nCurIndex = nLen - 1;
            }
            while (true) {
                pBase2->AddPoint(m_BasePointList[nCurIndex]);
                if (nCurIndex == nSrcEndPtIndex) {
                    //pBase2->AddPoint(ptEnd);
                    break;
                }
                nCurIndex--;
            }
        }
        else if (nSrcStartPtIndex == nSrcEndPtIndex) {
            pBase1->AddPoint(m_BasePointList[nSrcStartPtIndex]);
        }
        pBase1->AddPoint(toMPoint(ptCrossList[nEndIndex]));//添加末尾交点
        pBase2->AddPoint(toMPoint(ptCrossList[nEndIndex]));
        //        pBase1->AddPoint(ptEnd);//添加目标点
        //        pBase2->AddPoint(ptEnd);

        bRes = true;
        int nBaseLen1 = pBase1->GetLength();
        int nBaseLen2 = pBase2->GetLength();
        if (nBaseLen1 <= nBaseLen2) {
            delete pBase2;
            return pBase1;
        }
        else {
            delete pBase1;
            return pBase2;
        }
    }

    return pBase1;
}

void ElementCircle::length_adjust(QString type, int length)
{
    MPoint begin, end;
    // 当需要延长时，只需要求出对应的延长后的点，然后加进去就行
    if (length >= 0) {
        if (type == "tail") {
            const int count = m_BasePointList.count();
            begin = m_BasePointList.at(count - 2);
            end = m_BasePointList.at(count - 1);
            m_BasePointList.append(_get_flex_point(begin, end, length));
        }
        else if (type == "head") {
            begin = m_BasePointList.at(1);
            end = m_BasePointList.at(0);
            m_BasePointList.insert(0, _get_flex_point(begin, end, length));
        }
        else if (type == "both") {
            // 先在尾巴添加
            length_adjust("tail", length);
            // 再在开头增加
            length_adjust("head", length);
        }
    }
    // 当需要缩短时，需要往前遍历，直到出现合适的点，然后砍掉
    else {
        double tarlen = -length; //目标需要缩短长度
        if (type == "tail") {
            MPoint lastp; //用于记录末尾被删除的点
            // 进行缩短
            while (true) {
                const int count = m_BasePointList.count();
                // 求得到的两点的距离
                begin = m_BasePointList.at(count - 2);
                end = m_BasePointList.at(count - 1);
                MPoint pdis = end - begin;
                double tlen = sqrt(pdis.x() * pdis.x() + pdis.y() * pdis.y());
                // 执行删除最后一点
                lastp = m_BasePointList.takeLast();
                // 执行一次预删除
                if (tarlen > tlen) {
                    if (count == 2) { //不能减
                        qDebug() << "不能再缩小了";
                        tarlen = 0;
                        break;
                    }
                    else {
                        tarlen -= tlen;
                    }
                }
                else {
                    break;
                }
            }
            // 再在尾巴增加对应的长度
            m_BasePointList.append(_get_flex_point(m_BasePointList.last(), lastp, -tarlen));
        }
        else if (type == "head") {
            MPoint firstp; //用于记录首端被删除的点
            // 进行缩短
            while (true) {
                const int count = m_BasePointList.count();
                // 求得到的两点的距离
                begin = m_BasePointList.at(1);
                end = m_BasePointList.at(0);
                MPoint pdis = end - begin;
                double tlen = sqrt(pdis.x() * pdis.x() + pdis.y() * pdis.y());
                // 执行删除第一个点
                firstp = m_BasePointList.takeFirst();
                // 执行一次预删除
                if (tarlen > tlen) {
                    if (count == 2) { //不能减
                        qDebug() << "不能再缩小了";
                        tarlen = 0;
                        break;
                    }
                    else {
                        tarlen -= tlen;
                    }
                }
                else {
                    break;
                }
            }
            // 再在首位增加对应的长度
            m_BasePointList.insert(0, _get_flex_point(m_BasePointList.first(), firstp, -tarlen));
        }
        else if (type == "both") {
            // 先在尾巴剪短
            length_adjust("tail", length);
            // 再在开头剪短
            length_adjust("head", length);
        }
    }
}

int ElementCircle::GetTotalDrawNum()
{
    int nPtNum = 0;
    nPtNum = m_BasePointList.count();
    return nPtNum;
}

int ElementCircle::CalGluePt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList)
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

int ElementCircle::CalGluePara(double dMinPtLen, double dMaxPtLen, int* pnPrecision, int nSumLen, double tdPspPointLen, double* pdNewDist, int* pnErr)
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

double ElementCircle::CalGluePtCoor(int nClose, double dNewPsplen, int* pnPrecision, MPoint pt1, MPoint pt2, double nResidue)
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
                        //m_GluePoint.append(GluePoint_1(pt,GLUE_WORK_POINT));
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

bool ElementCircle::IsClose(double dErr)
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
    else {
        bIsClose = true;
    }

    return bIsClose;
}

MPoint ElementCircle::_get_flex_point(MPoint& begin, MPoint& end, int length)
{
    double x_len = end.x() - begin.x();
    double y_len = end.y() - begin.y();
    double hypotenuse = sqrt(x_len * x_len + y_len * y_len); //勾股定理，计算斜边长度

    int point_x = int((length / hypotenuse) * x_len) + end.x();
    int point_y = int((length / hypotenuse) * y_len) + end.y();

    return MPoint(point_x, point_y);
}

int ElementCircle::getRadius() const
{
    return m_nRadius;
}

void ElementCircle::setRadius(int r)
{
    m_nRadius = r;
}

void ElementCircle::setCenter(MPoint pt)
{
    m_ptCircleList[PT_CIRCLE_CENTER] = pt;
}

MPoint ElementCircle::getCenter() const
{
    return m_ptCircleList[PT_CIRCLE_CENTER];
}

void ElementCircle::setStart(MPoint pt)
{
    m_ptCircleList[PT_CIRCLE_START] = pt;
}

MPoint ElementCircle::getStart() const
{
    return m_ptCircleList[PT_CIRCLE_START];
}

bool ElementCircle::getCCW()const
{
    return m_bCCW;
}

void ElementCircle::setCCW(bool ccw)
{
    //if (m_bDirty)
    {
        m_bCCW = ccw;
    }
}
