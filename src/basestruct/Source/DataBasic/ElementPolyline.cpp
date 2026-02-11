#include "DataBasic/ElementPolyline.h"

#include "DataBasic/global.h"
#include "DataBasic/BaseGeoUtil.h"

#include <qdatetime.h>

int ElementPolyline::m_drawRect_x = 0;
int ElementPolyline::m_drawRect_y = 0;
int ElementPolyline::m_drawRect_w = 0;
int ElementPolyline::m_drawRect_h = 0;

ElementPolyline::ElementPolyline() {
    m_ElementType = ELEMENT_POLYLINE;
    m_bCurveNode = false;
    m_nTmpListLen = 0;
    m_drawRect_x = 0;
    m_drawRect_y = 0;
    m_drawRect_w = 0;
    m_drawRect_h = 0;
}

ElementPolyline::~ElementPolyline() {
    DeleteElement();
}

void ElementPolyline::DeleteElement()
{
    m_basePointList.clear();
    m_TmpPointList.clear();
    ElementBase::DeleteElement();
}

void ElementPolyline::WriteDataFile(QDataStream& dFile)
{
    int nLen = m_basePointList.size();
    ElementBase::WriteDataFile(dFile);

    if (g_nWriteVersion >= 1) {
        dFile << nLen;
        for (int i = 0; i < nLen; i++) {
            m_basePointList[i].WriteDataFile(dFile);
        }
    }
}

void ElementPolyline::ReadDataFile(QDataStream& dFile)
{
    int nLen = 0;
    ElementBase::ReadDataFile(dFile);

    if (g_nReadVersion >= 1)
    {
        dFile >> nLen;
        for (int i = 0; i < nLen; i++) {
            MPoint pt;
            pt.ReadDataFile(dFile);
            m_basePointList.append(pt);
        }
    }
}

void ElementPolyline::Draw(QPainter* painter, CadPaintPara* pPara)
{
    int nLen = m_basePointList.count();
    paint_para = pPara;
    if (m_nPolylineLen == 0) {
        m_nPolylineLen = GetLength();
    }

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
    if (m_nPolylineLen != 0 && nDraw == 1) {
        if (rcSel.Width() > 1 || rcSel.Height() > 1) {
            if(g_nSystemProcessStd==SYSTEM_PROCESS_STD_STOP){//停止中的状态，显示图形原始颜色
                DrawPolylineNormal(painter,pPara);
            }
            else{
                //根据图形当前状态显示对应的加工状态
                if(m_cProcessStd[m_cCrdIndex]==CURVE_PROCESS_NORMAL){//未加工图形
                    DrawPolylineNormal(painter,pPara);
                }
                else if(m_cProcessStd[m_cCrdIndex]==CURVE_PROCESS_FINISH){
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
                else if(m_cProcessStd[m_cCrdIndex]==CURVE_PROCESS_WORKING){
                    DrawPolylineNormal(painter,pPara);
                }
                else if(m_cProcessStd[m_cCrdIndex]==CURVE_PROCESS_DISABLE){
                    DrawPolylineNormal(painter,pPara,1);//曲线以虚线显示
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

    if (g_sShowNode == 1) {
        for (int i = 0; i < nLen; i++) {
            int    rect_width = 0;
            rect_width = painter->pen().width() * 2;
            if (rect_width < 6) {
                rect_width = 6;
            }
            if(i<nLen-1){
                int nDist = CadMath::ndist(m_basePointList[i].toPoint(),m_basePointList[i+1].toPoint());
                nDist *= pPara->m_scale;
                if(nDist>6){
                    painter->drawRect(PointToRect(m_basePointList[i].toPoint(), rect_width));
                }
            }
            else if(i==nLen-1 && nLen>=2){
                int nDist = CadMath::ndist(m_basePointList[i-1].toPoint(),m_basePointList[i].toPoint());
                nDist *= pPara->m_scale;
                if(nDist>6){
                    painter->drawRect(PointToRect(m_basePointList[i].toPoint(), rect_width));
                }
            }
        }
    }
    if (ElementBase::GetEnableEditPoint() == 1 && m_bSelected) {
        int nPressPtLen = m_listPressPtIndex.count();
        int nSelPtLen = m_listHoverPtIndex.count();

        for (int i = 0; i < nLen; i++) {
            int    rect_width;

            rect_width = painter->pen().width() * 4;
            if (rect_width < 12) {
                rect_width = 12;
            }
            QBrush brush = pPara->m_brush;
            brush.setStyle(Qt::SolidPattern);
            if(m_basePointList[i].GetTechEnableStd()!=-1){
                brush.setColor(QColor("red"));
            }else{
                brush.setColor(m_crColor);
            }
            painter->setBrush(brush);
            painter->fillRect(PointToRect(m_basePointList[i].toPoint(), rect_width), brush);
            brush.setColor(QColor("#00000000"));
            painter->setBrush(brush);
            QPen tpen = painter->pen();
            tpen.setColor(ElementBase::GetClrCadWorkFrame());

            for (int j = 0; j < nPressPtLen; j++) {
                if (i == m_listPressPtIndex[j]) {
                    if (m_cCurMouseHoverWidth != 0) {
                        rect_width = painter->pen().width() * m_cCurMouseHoverWidth;
                    }
                    QBrush brush = pPara->m_brush;
                    brush.setStyle(Qt::SolidPattern);
                    brush.setColor(QColor(0,0,255));
                    painter->setBrush(brush);
                    painter->fillRect(PointToRect(m_basePointList[i].toPoint(), rect_width), brush);
                    brush.setColor(QColor("#00000000"));
                    painter->setBrush(brush);
                    tpen.setColor(QColor(255,0,0));
                }
            }
            for (int j = 0; j < nSelPtLen; j++) {
                if (i == m_listHoverPtIndex[j]) {
                    if (m_cCurMouseHoverWidth != 0) {
                        rect_width = painter->pen().width() * m_cCurMouseHoverWidth;
                    }
                    QBrush brush = pPara->m_brush;
                    brush.setStyle(Qt::SolidPattern);
                    brush.setColor(QColor(0,0,255));
                    painter->setBrush(brush);
                    painter->fillRect(PointToRect(m_basePointList[i].toPoint(), rect_width), brush);
                    brush.setColor(QColor("#00000000"));
                    painter->setBrush(brush);
                }
            }



            painter->setPen(tpen);
            painter->drawRect(PointToRect(m_basePointList[i].toPoint(), rect_width));
            tpen = painter->pen();
            tpen.setColor(m_crColor);
            painter->setPen(tpen);
        }


    }

    ElementBase::DrawBase(painter, pPara);
}
void ElementPolyline::DrawPolylineNormal(QPainter *painter, CadPaintPara *pPara, int nDisable)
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
            if(nDisable==0){
                penOvercut.setStyle(Qt::PenStyle::SolidLine);
            }
            else{
                penOvercut.setStyle(Qt::PenStyle::DotLine);
            }
            painter->setPen(penOvercut);
        }
        else if (m_cTechType == TECH_UNDERCUT) {
            QPen penGapcut = painter->pen();
            penGapcut.setColor(g_clrGapcut);
            penGapcut.setWidth(1 / pPara->m_scale);
            if(nDisable==0){
                penGapcut.setStyle(Qt::PenStyle::SolidLine);
            }
            else{
                penGapcut.setStyle(Qt::PenStyle::DotLine);
            }
            painter->setPen(penGapcut);
        }
        else if (m_cTechType == TECH_RING_CUT) {
            QPen penGapcut = painter->pen();
            penGapcut.setColor(g_clrRingCut);
            penGapcut.setWidth(1 / pPara->m_scale);
            if(nDisable==0){
                penGapcut.setStyle(Qt::PenStyle::SolidLine);
            }
            else{
                penGapcut.setStyle(Qt::PenStyle::DotLine);
            }
            painter->setPen(penGapcut);
        }
        else if (m_cTechType == TECH_MICRO) {
            QPen penGapcut = painter->pen();
            penGapcut.setColor(g_clrMicro);
            penGapcut.setWidth(1 / pPara->m_scale);
            if(nDisable==0){
                penGapcut.setStyle(Qt::PenStyle::SolidLine);
            }
            else{
                penGapcut.setStyle(Qt::PenStyle::DotLine);
            }
            painter->setPen(penGapcut);
        }
        else if (m_cTechType == TECH_FLYCUT_OFF) {
            QPen penGapcut = painter->pen();
            penGapcut.setColor(g_clrFlycutOff);
            penGapcut.setWidth(1 / pPara->m_scale);
            if(nDisable==0){
                penGapcut.setStyle(Qt::PenStyle::SolidLine);
            }
            else{
                penGapcut.setStyle(Qt::PenStyle::DotLine);
            }
            painter->setPen(penGapcut);
        }
        else if (m_cTechType == TECH_LEADIN || m_cTechType == TECH_LEADOUT) {
            QPen penLeader = painter->pen();
            penLeader.setColor(g_clrLeaderLine);
            penLeader.setWidth(1 / pPara->m_scale);
            if(nDisable==0){
                penLeader.setStyle(Qt::PenStyle::SolidLine);
            }
            else{
                penLeader.setStyle(Qt::PenStyle::DotLine);
            }
            painter->setPen(penLeader);
        }
        else if (m_cTechType == TECH_COMPENSATE) {
            QPen penLeader = painter->pen();
            penLeader.setColor(g_clrLeaderLine);
            penLeader.setWidth(1 / pPara->m_scale);
            if(nDisable==0){
                penLeader.setStyle(Qt::PenStyle::SolidLine);
            }
            else{
                penLeader.setStyle(Qt::PenStyle::DotLine);
            }
            painter->setPen(penLeader);
        }
        else{
            QPen penLeader = painter->pen();
            penLeader.setColor(g_clrLeaderLine);
            penLeader.setWidth(1 / pPara->m_scale);
            if(nDisable==0){
                penLeader.setStyle(Qt::PenStyle::SolidLine);
            }
            else{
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

void ElementPolyline::DrawTemplate(QPainter* painter, CadPaintPara* pPara)
{
    int nLen = m_basePointList.size();
    QVector<QPoint> tmpList;
    tmpList.resize(nLen);
    for (int i = 0; i < nLen; i++) {
        tmpList[i] = m_basePointList[i].toPoint();
    }
    painter->drawPolyline(tmpList.data(), nLen);
    tmpList.clear();
    QPainterPath path;
    QPolygonF tPolygon;
    tPolygon.resize(nLen);
    for (int i = 0; i < nLen; i++) {
        tPolygon[i] = QPointF(m_basePointList[i].x(), m_basePointList[i].y());
    }
    path.addPolygon(tPolygon);
    painter->fillPath(path, painter->brush());
    tPolygon.clear();
}

void ElementPolyline::DrawFirstPoint(QPainter* painter) {
    int    rect_width = painter->pen().width() * 3;
    if (m_basePointList.count() == 0) {
        return;
    }

    if(!(m_elementRect.has_value())){
        return;
    }


    QPainterPath path;
    MPoint ptStart = m_basePointList[0];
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
void ElementPolyline::DrawNumber(QPainter* painter, QString str, CadPaintPara* pPara) {
    //    QColor rect_color = painter->pen().color();     //让 painter 用新的画笔来绘制
    //    int    rect_width = painter->pen().width()*2;
    //painter->fillRect(PointToRect(m_basePointList[0], rect_width), rect_color);

    if (m_basePointList.count() == 0) {
        return;
    }
    MPoint ptStart = m_basePointList[0];
    if (m_leaderInList.count() != 0) {
        ptStart = m_leaderInList[0]->GetFirstPoint();
    }

    if (m_basePointList.size() > 0) {
        QPoint pos = pPara->m_transform.map(ptStart.toPoint());
        pos.setY(pos.y());
        pos.setX(pos.x());
        painter->save();        //缓存之前的缩放与平移效果
        painter->resetMatrix(); //将当前的缩放平移矩阵恢复为单位矩阵（可以理解为从微米坐标变成了都是像素坐标）
        painter->drawText(pos, str); //绘制字体
        painter->restore();     //重新使用之前的坐标系，即切换为微米坐标系
    }
}

void ElementPolyline::DrawNumber_sort(QPainter* painter, QString str, CadPaintPara* pPara)
{
    if (m_basePointList.count() == 0) {
        return;
    }
    MPoint ptStart = m_basePointList[0];
    if (m_leaderInList.count() != 0) {
        ptStart = m_leaderInList[0]->GetFirstPoint();
    }

    if (m_basePointList.size() > 0) {
        QPoint pos = pPara->m_transform.map(ptStart.toPoint());
        pos.setY(pos.y());
        pos.setX(pos.x());
        painter->save();        //缓存之前的缩放与平移效果
        painter->resetMatrix(); //将当前的缩放平移矩阵恢复为单位矩阵（可以理解为从微米坐标变成了都是像素坐标）
        painter->drawText(pos, str); //绘制字体
        painter->restore();     //重新使用之前的坐标系，即切换为微米坐标系
    }
}
//绘制箭头
void ElementPolyline::DrawArrow(QPainter* painter, QColor color, CadPaintPara* pPara)
{
    int nLen = m_basePointList.size();
    if (m_cTechType == TECH_UNDERCUT) {
        return;
    }
    if(pPara->m_scale < 1.25*0.00001){
        return;
    }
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
    for (int i = 1; i < nLen; i++)
    {
        CLineEx m_Line(m_basePointList[i - 1].toPoint(), m_basePointList[i].toPoint());

        if (nLen > 5) {
            if (i != 1 && i != nLen / 2 && i != nLen - 1) {
                continue;
            }
        }

        SDPoint apt1, apt2, apt3;
        short signx, signy;
        double kp, b;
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
        SDPoint aptMid = SDPoint((apt1.x + apt2.x) / 2, (apt1.y + apt2.y) / 2);
        apt3 = aptMid;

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

void ElementPolyline::DrawSmallImage(QImage& tImage) {
    //    QList<QImage>* hah;
    //    hah->append(QImage(60,60,QImage::Format_RGB888));
    //    QTransform trans;
    //    trans.scale(100,100);
    //    QPainter painter(&(hah->last()));
    //    painter.setTransform(trans);
    //    painter.drawRect(10, 10, 40, 40);
}

void ElementPolyline::HighLightElement(bool bHighLight, int iNodexIndex, MPoint ptCatch)
{
    ElementBase::HighLightElement(bHighLight, iNodexIndex, ptCatch);
}

//移动绘制
void ElementPolyline::DrawMove(QPainter* painter, int offsetx, int offsety)
{
    if (offsetx == 0 && offsety == 0)
    {
        return;
    }

    QVector<QPoint> tVector;
    int nLen = m_basePointList.size();
    tVector.resize(nLen);
    for (int i = 0; i < nLen; i++) {
        tVector[i] = QPoint(m_basePointList.at(i).x() + offsetx, m_basePointList.at(i).y() + offsety);
    }
    CadPaintPara* pPara = paint_para;

    if (m_cTechType == TECH_OVERCUT) {
        QPen penOvercut = painter->pen();
        penOvercut.setColor(g_clrOvercut);
        penOvercut.setWidth(1 / pPara->m_scale);
        painter->setPen(penOvercut);
    }
    if (m_cTechType == TECH_UNDERCUT) {
        QPen penGapcut = painter->pen();
        penGapcut.setColor(g_clrGapcut);
        penGapcut.setWidth(1 / pPara->m_scale);
        painter->setPen(penGapcut);
    }
    if (m_cTechType == TECH_RING_CUT) {
        QPen penGapcut = painter->pen();
        penGapcut.setColor(g_clrRingCut);
        penGapcut.setWidth(1 / pPara->m_scale);
        painter->setPen(penGapcut);
    }
    if (m_cTechType == TECH_MICRO) {
        QPen penGapcut = painter->pen();
        penGapcut.setColor(g_clrMicro);
        penGapcut.setWidth(1 / pPara->m_scale);
        painter->setPen(penGapcut);
    }
    if (m_cTechType == TECH_FLYCUT_OFF) {
        QPen penGapcut = painter->pen();
        penGapcut.setColor(g_clrFlycutOff);
        penGapcut.setWidth(1 / pPara->m_scale);
        painter->setPen(penGapcut);
    }
    if (m_cTechType == TECH_NONE || m_cTechType == TECH_MOVE) {
        QPen pen = painter->pen();
        pen.setColor(m_crColor);
        pen.setWidth(1 / pPara->m_scale);
        painter->setPen(pen);
    }

    painter->drawPolyline(tVector.data(), nLen);
    ElementBase::DrawMove(painter,offsetx,offsety);
    tVector.clear();
}

//旋转绘制
void ElementPolyline::DrawRotate(QPainter* painter, int cx, int cy, double angle, bool ccw)
{
    if (abs(angle) < 1e-6)
    {
        return;
    }

    QVector<QPoint> tVector;
    int nLen = m_basePointList.size();
    tVector.resize(nLen);
    double rx1, ry1, rx0, ry0, dcx, dcy;
    dcx = cx;
    dcy = cy;
    for (int i = 0; i < nLen; i++) {
        rx0 = m_basePointList.at(i).x();
        ry0 = m_basePointList.at(i).y();
        rx1 = (rx0 - dcx) * cos(angle) - (ry0 - dcy) * sin(angle) + dcx;
        ry1 = (rx0 - dcx) * sin(angle) + (ry0 - dcy) * cos(angle) + dcy;
        tVector[i] = QPoint(int(rx1), int(ry1));
    }

    ElementBase::DrawRotate(painter,cx,cy,angle,ccw);
    painter->drawPolyline(tVector.data(), nLen);
    tVector.clear();
}

//缩放绘制
void ElementPolyline::DrawDrag(QPainter* painter, double ratiox, double ratioy, int cx, int cy)
{
    double tol = 1e-6;
    if (abs(ratiox - 1.0) < tol && abs(ratioy - 1.0) < tol)
    {
        return;
    }

    QVector<QPoint> tVector;
    int nLen = m_basePointList.size();
    tVector.resize(nLen);
    for (int i = 0; i < nLen; i++) {
        MPoint pt1 = m_basePointList.at(i);
        int tx = int((pt1.x() - cx) * ratiox + cx);
        int ty = int((pt1.y() - cy) * ratioy + cy);

        tVector[i] = QPoint(tx, ty);
    }
    painter->drawPolyline(tVector.data(), nLen);
    tVector.clear();
}

void ElementPolyline::DrawGluePoint(QPainter* painter, CadPaintPara* pPara)
{
    if (g_nSimulateState == 1) {
        int nLen = m_ComparePoint.count();

        QPen tPen = painter->pen();     //让 painter 用新的画笔来绘制
        tPen.setColor(g_clrSimulateProcess);
        painter->setPen(tPen);
        for (int i = 0; i < nLen; i++) {
            m_ComparePoint[i].DrawSimulatePoint(painter, pPara, m_cTechType);
        }
    }
}

void ElementPolyline::DrawEquidisPoint(QPainter *painter, CadPaintPara *pPara)
{
    if (g_sShowEquidisPoint == 1) {
        int nLen = m_ComparePoint.count();
        QPen pen = painter->pen();
        pen.setColor(m_crColor);
        pen.setWidth(1 / pPara->m_scale);
        pen.setStyle(Qt::SolidLine);
        painter->setPen(pen);

        for (int i = 0; i < nLen; i++) {
            m_ComparePoint[i].DrawGluePoint(painter, pPara,m_cTechType);
        }
    }
}

//统计
CRectEx ElementPolyline::CalcRect(int nType)
{
    if (nType != m_nCalcRectWithoutTech) {
        m_elementRect.reset();
        m_nCalcRectWithoutTech = nType;
    }

    if (m_elementRect.has_value())
    {
        return m_elementRect.value();
    }

    CRectEx rect;

    //遍历所有节点
    if (m_basePointList.size() == 0)
    {
        return rect;
    }

    {
        QMutexLocker lock(&this->_mutex);

        rect.Xmin = rect.Xmax = m_basePointList.at(0).x();
        rect.Ymin = rect.Ymax = m_basePointList.at(0).y();

        foreach(auto pt2, m_basePointList) {
            rect.Xmin = qMin(rect.Xmin, pt2.x());
            rect.Xmax = qMax(rect.Xmax, pt2.x());
            rect.Ymin = qMin(rect.Ymin, pt2.y());
            rect.Ymax = qMax(rect.Ymax, pt2.y());
        }
    }

    int nLen1 = m_leaderInList.count();
    int nLen2 = m_leaderOutList.count();
    if (nLen1 > 0 || nLen2 > 0)
    {
        CRectEx rcBase = ElementBase::CalcRect(nType);
        rect = rcBase.UnionRect(rect, rcBase);
    }

    m_elementRect = rect;

    return rect;
}

void ElementPolyline::SetDrawPen(QString strPen, short nLayer)
{
    m_cLayer = nLayer;
    m_crColor = QColor(strPen);
}

//判断方框是否在曲线内部
bool ElementPolyline::IsIncludeRect(CRectEx& tRect)
{
    bool bRes = false;

    auto rect = CalcRect();
    bRes = rect.IsInclude(tRect);

    return bRes;
}

//判断点是否再闭合曲线内
bool ElementPolyline::IsPtInCurve_1(MPoint point)
{
    bool tResult = false;
    int nLen = m_basePointList.size();
    QVector<MPoint> pPointArr;
    pPointArr.resize(nLen + 1);

    for (int i = 0; i < nLen; i++)
    {
        pPointArr[i] = m_basePointList[i];
        pPointArr[i].setX(pPointArr[i].x() - point.x());
        pPointArr[i].setY(pPointArr[i].y() - point.y());
    }
    pPointArr[nLen] = pPointArr[0];

    int t1 = 0, t2 = 0, i = 0, n = 0;
    double sum = 0.0, f = 0;
    n = nLen;
    t1 = pPointArr[0].x() >= 0 ? (pPointArr[0].y() >= 0 ? 0 : 3) : (pPointArr[0].y() >= 0 ? 1 : 2);        // 计算象限
    for (sum = 0, i = 1; i <= n; i++)
    {
        f = pPointArr[i].y() * pPointArr[i - 1].x() - pPointArr[i].x() * pPointArr[i - 1].y();     // 计算叉积
        if (f == 0.0 && pPointArr[i - 1].x() * pPointArr[i].x() <= 0 && pPointArr[i - 1].y() * pPointArr[i].y() <= 0)
        {
            break;  // 点在边上
        }
        t2 = int(pPointArr[i].x() >= 0 ? (pPointArr[i].y() >= 0 ? 0 : 3) : (pPointArr[i].y() >= 0 ? 1 : 2));   // 计算象限
        if ((t2) == ((t1)+1) % 4)
        {// 情况1
            sum += 1;
        }
        else if ((t2) == ((t1)+3) % 4)
        {// 情况2
            sum -= 1;
        }
        else if (t2 == (t1 + 2) % 4)
        {// 情况3
            if (f > 0) sum += 2;
            else sum -= 2;
        }
        t1 = t2;
    }
    if (sum != 0.0)
        tResult = true; //在曲线内
    else
        tResult = false;//在曲线外

    return tResult;

    /*
        这个算法是源自《计算机图形学基础教程》（孙家广，清华大学出版社），在该书
        的48-49页，名字可称为“改进的弧长法”。该算法只需O(1)的附加空间，时间复杂度为O
        (n)，但系数很小；最大的优点是具有很高的精度，只需做乘法和减法，若针对整数坐标则
        完全没有精度问题。而且实现起来也非常简单，比转角法和射线法都要好写且不易出错。
        首先从该收中摘抄一段弧长法的介绍：“弧长法要求多边形是有向多边形，一般规
        定沿多边形的正向，边的左侧为多边形的内侧域。以被测点为圆心作单位圆，将全部有向
        边向单位圆作径向投影，并计算其中单位圆上弧长的代数和。若代数和为0，则点在多边形
        外部；若代数和为2π则点在多边形内部；若代数和为π，则点在多边形上。”
        按书上的这个介绍，其实弧长法就是转角法。但它的改进方法比较厉害：将坐标原
        点平移到被测点P，这个新坐标系将平面划分为4个象限，对每个多边形顶点P，只考虑
        其所在的象限，然后按邻接顺序访问多边形的各个顶点P，分析P和P[i+1]，有下列
        三种情况：
        （1）P[i+1]在P的下一象限。此时弧长和加π/2；
        （2）P[i+1]在P的上一象限。此时弧长和减π/2；
        （3）P[i+1]在Pi的相对象限。首先计算f=y[i+1]*x-x[i+1]*y（叉积），若f=
        0，则点在多边形上；若f<0，弧长和减π；若f>0，弧长和加π。
        最后对算出的代数和和上述的情况一样判断即可。
        实现的时候还有两点要注意，第一个是若P的某个坐标为0时，一律当正号处理；
        第二点是若被测点和多边形的顶点重合时要特殊处理。
        以上就是书上讲解的内容，其实还存在一个问题。那就是当多边形的某条边在坐标
        轴上而且两个顶点分别在原点的两侧时会出错。如边(3,0)-(-3,0)，按以上的处理，象限
        分别是第一和第二，这样会使代数和加π/2，有可能导致最后结果是被测点在多边形外。
        而实际上被测点是在多边形上（该边穿过该点）。
        对于这点，我的处理办法是：每次算P和P[i+1]时，就计算叉积和点积，判断该
        点是否在该边上，是则判断结束，否则继续上述过程。这样牺牲了时间，但保证了正确性。
        具体实现的时候，由于只需知道当前点和上一点的象限位置，所以附加空间只需O(
        1)。实现的时候可以把上述的“π/2”改成1，“π”改成2，这样便可以完全使用整数进
        行计算。不必考虑顶点的顺序，逆时针和顺时针都可以处理，只是最后的代数和符号不同
        而已。整个算法编写起来非常容易。
        针对以上算法，我写了一个代码，拿ZOJ 1081 Points Within进行测试，顺利Acce
        pted。这证明该算法的正确性还是可以保障的。
            */
}

bool ElementPolyline::IsPtInCurve(MPoint point)
{
    bool flag = false;//相当于计数
    MPoint P1, P2;//多边形一条边的两个顶点
    int n = m_basePointList.count() - 1;
    for (int i = 1, j = n; i <= n; j = i++) {
        P1 = m_basePointList[i];
        P2 = m_basePointList[j];
        if (OnSegment(P1, P2, point)) {
            return true;//点再多边形的一条边上
        }
        if ((dcmp(P1.y() - point.y()) > 0 != dcmp(P2.y() - point.y()) > 0)
            && dcmp(point.x() - (point.y() - P1.y()) * (P1.x() - P2.x()) /
                (P1.y() - P2.y()) - P1.x()) < 0) {
            flag = !flag;
        }
    }
    return flag;
}

int ElementPolyline::dcmp(double x)
{
    const double eps = 1e-6;
    if (fabs(x) < eps) return 0;
    else
        return x < 0 ? -1 : 1;
}

bool ElementPolyline::OnSegment(MPoint P1, MPoint P2, MPoint Q)
{
    MPoint p1 = MPoint(P1.x() - Q.x(), P1.y() - Q.y());
    MPoint p2 = MPoint(P2.x() - Q.x(), P2.y() - Q.y());
    double xj = p1.x() * p2.y() - p2.x() * p1.y();//叉积
    double dj = p1.x() * p2.x() + p1.y() * p2.y();//点积
    return dcmp(xj == 0) && dcmp(dj <= 0);
}

/**
 * @brief Curve::IsPtOnCurve 判断点是否再曲线上
 * @param point 用于判断的目标点
 * @param ppt 垂足
 * @return -1.不在曲线上  >=0.在曲线上，返回值编号表示点在该编号为终点的线段内
 */
int ElementPolyline::IsPtOnCurve(MPoint point, MPoint& ppt)
{
    int nRes = -1;
    //    SDPoint ptRes;
    //    SDPoint pt(point.x()*0.001,point.y()/DATA_UNIT);
    //    int nLen = m_basePointList.size();
    //    for(int i=1;i<nLen;i++){
    //        SDPoint pt1(m_basePointList[i-1].x()*0.001,m_basePointList[i-1].y()/DATA_UNIT);
    //        SDPoint pt2(m_basePointList[i].x()*0.001,m_basePointList[i].y()/DATA_UNIT);
    //        CLineEx tline(pt1,pt2);
    //        //判断点与线段的关系，点在线段范围内则求点到线段距离是否小于0.01
    //        double dRelation = CadMath::relation(pt,tline);
    //        if(dRelation>=0 && dRelation<=1){//点在曲线范围内则求点到线段距离
    //            double tdist = CadMath::pttolinedist(pt,tline,ptRes);
    //            ppt = MPoint(int(ptRes.x*DATA_UNIT),int(ptRes.y*DATA_UNIT));
    //            if(tdist<0.01){
    //                nRes = i;
    //                return nRes;
    //            }
    //        }
    //    }

    int nLen = m_basePointList.size();
    QVector<MPoint> pPointArr;
    pPointArr.resize(nLen + 1);

    if (nLen > 10000)
    {
        return false;
    }
    for (int i = 0; i < nLen; i++)
    {
        pPointArr[i] = m_basePointList[i];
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
    int tR = qAbs(sum - PI);
    if (tR > 1)
        nRes = -1; //在曲线内
    else
        nRes = 1;//在曲线外

    return nRes;
}

//随机取一个节点
MPoint ElementPolyline::GetRandPoint() {
    MPoint pt;
    int nLen = m_basePointList.count();
    QTime time;
    time = QTime::currentTime();
    qsrand(time.msec() + time.second() * 1000);
    int n = qrand() % nLen;//产生nLen以内的随机数
    pt = m_basePointList[n];
    return pt;
}

//判断鼠标是否点击在节点上,参数2.图形内图元索引，3.图元内节点索引
bool ElementPolyline::IsRectSelDrawNode(CRectEx rcSel, int& nPtIndex)
{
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

/** 获取曲线长度
 * @brief ElementPolyline::GetLength
 * @return
 */
unsigned int ElementPolyline::GetLength()
{
    QMutexLocker lock(&this->_mutex);

    unsigned int nLength = 0;
    int nLen = m_basePointList.count();
    for (int i = 1; i < nLen; i++) {
        nLength += CadMath::ndist(m_basePointList[i - 1].toPoint(), m_basePointList[i].toPoint());
    }
    return nLength;
}

//变换(平移、旋转、缩放、镜向)
void ElementPolyline::TransMove(int offsetx, int offsety) {
    if (0 == offsetx && 0 == offsety)
    {
        return;
    }

    int nLen = m_basePointList.size();
    for (int i = 0; i < nLen; i++) {
        m_basePointList[i].setX(m_basePointList[i].x()+offsetx);
        m_basePointList[i].setY(m_basePointList[i].y()+offsety);

    }
    ElementBase::TransMove(offsetx, offsety);

    m_elementRect.reset();
    CalcRect();
}

void ElementPolyline::TransDrag(double ratiox, double ratioy, int x, int y)
{
    double tol = 1e-6;
    if (abs(ratiox - 1.0) < tol && abs(ratioy - 1.0) < tol)
    {
        return;
    }

    int nLen = m_basePointList.size();

    for (int i = 0; i < nLen; i++) {
        MPoint pt1 = m_basePointList.at(i);
        int tx = int((pt1.x() - x) * ratiox + x);
        int ty = int((pt1.y() - y) * ratioy + y);

        m_basePointList[i].setX(tx);
        m_basePointList[i].setY(ty);
    }

    ElementBase::TransDrag(ratiox, ratioy, x, y);

    m_elementRect.reset();
    CalcRect();
}

void ElementPolyline::TransRotate(int cx, int cy, double angle, bool ccw)
{
    double tol = 1e-6;
    if (abs(angle) < tol)
    {
        return;
    }

    int nLen = m_basePointList.size();
    double rx1, ry1, rx0, ry0, dcx, dcy;
    dcx = cx / DATA_UNIT;
    dcy = cy / DATA_UNIT;
    for (int i = 0; i < nLen; i++) {
        rx0 = double(m_basePointList.at(i).x()) / DATA_UNIT;
        ry0 = double(m_basePointList.at(i).y()) / DATA_UNIT;
        rx1 = (rx0 - dcx) * cos(angle) - (ry0 - dcy) * sin(angle) + dcx;
        ry1 = (rx0 - dcx) * sin(angle) + (ry0 - dcy) * cos(angle) + dcy;
        rx1 *= DATA_UNIT;
        ry1 *= DATA_UNIT;
        rx1 += 0.5;//实现四舍五入
        ry1 += 0.5;
        m_basePointList[i].setX(int(rx1));
        m_basePointList[i].setY(int(ry1));
    }
    ElementBase::TransRotate(cx, cy, angle, ccw);

    m_elementRect.reset();
    CalcRect();
}

void ElementPolyline::TransDir()
{
    QVector<MPoint> tVec;
    int nLen = m_basePointList.size();
    tVec.resize(nLen);
    for (int i = nLen - 1; i >= 0; i--) {
        tVec[nLen - 1 - i] = m_basePointList[i];
    }
    for (int i = 0; i < nLen; i++) {
        m_basePointList[i] = tVec[i];
    }
    tVec.clear();

    ElementBase::TransDir();
}

int ElementPolyline::mousePressEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
    // 创建点
    if (m_drawtype == "Polyline") {
        if (event->buttons() == Qt::LeftButton) {
            m_basePointList.append(ptLogic);
        }
        // 单击鼠标右键清空控制点
        else if (event->buttons() == Qt::RightButton) {
            this->m_bFinished = true;
        }

        m_elementRect.reset();
    }
    else if (m_drawtype == "Rectangle") {
        if (m_cDrawStep == -1) {
            m_cDrawStep = 0;
        }
        else if (m_cDrawStep == 0) {
            m_cDrawStep = 1;
        }
    }
    else if (m_drawtype == "Square") {
        if (m_cDrawStep == -1) {
            m_cDrawStep = 0;
        }
        else if (m_cDrawStep == 0) {
            m_cDrawStep = 1;
        }
    }
    else if (m_drawtype == "Line") {
    }
    return 0;
}

int ElementPolyline::mouseMoveEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
    if (ElementBase::GetEnableEditPoint() == 1) {
        if (m_listPressPtIndex.count() != 0) {
            //            MPoint point = paint_para->m_transform.inverted().map(event->pos());
            int tIndex = 0;

            MoveEditPoint(tIndex, ptLogic);

            int nLen = m_basePointList.count();
            foreach(auto nIndex, m_listPressPtIndex) {
                if (nIndex == 0 || nIndex == nLen - 1) {
                    //表示移动的是最后一个节点
                    return 1;
                }
            }
        }
    }
    else {
        if (m_drawtype == "Polyline") {
        }
        else if (m_drawtype == "Rectangle") {
        }
        else if (m_drawtype == "Square") {
        }
        else if (m_drawtype == "Line") {
        }
    }

    return 0;
}

int ElementPolyline::mouseReleaseEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList)
{
    int nRes = 0;
    if (ElementBase::GetEnableEditPoint() == 1) {
        int nLen = m_basePointList.count();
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
    }
    else {
        if (m_drawtype == "Polyline") {
        }
        else if (m_drawtype == "Rectangle" || m_drawtype == "Square") {
            if (m_cDrawStep == 1) {
                MPoint point = MPoint(m_drawRect_x, m_drawRect_y);
                m_basePointList.append(point);
                point = MPoint(m_drawRect_x + m_drawRect_w, m_drawRect_y);
                m_basePointList.append(point);
                point = MPoint(m_drawRect_x + m_drawRect_w, m_drawRect_y + m_drawRect_h);
                m_basePointList.append(point);
                point = MPoint(m_drawRect_x, m_drawRect_y + m_drawRect_h);
                m_basePointList.append(point);
                point = MPoint(m_drawRect_x, m_drawRect_y);
                m_basePointList.append(point);

                Q_UNUSED(event)
                    this->m_bFinished = true;
                m_cDrawStep = -1;
            }
        }
        else if (m_drawtype == "Line") {
        }
    }

    return nRes;
}

void ElementPolyline::hoverMoveEvent(QHoverEvent* event, MPoint ptLogic, QList<MPoint>& ptList)
{
}

/**
 * @brief ElementPolyline::CreatPolygon
 * @param logicPt
 * @param nPolygonSideNum
 */
void ElementPolyline::CreatePolygon(MPoint logicPt, int nPolygonSideNum)
{
    m_basePointList.clear();
    //画多边形时鼠标第一次点击的位置作为多边形的中心点，也就是等腰三角形的顶角顶点坐标
    MPoint ptCenter(ElementPolyline::m_drawRect_x, ElementPolyline::m_drawRect_y);

    std::vector<MPoint> points;
    BaseGeoUtil::generateRegularPolygon(ptCenter, logicPt, nPolygonSideNum, points);
    int nLen = points.size();
    for (int i = 0; i < nLen; i++) {
        m_basePointList.append(points.at(i));
    }
}

int ElementPolyline::IsLineCrossCurve(CLineEx line) {
    int nLen = m_basePointList.size();
    if (nLen < 2)
    {
        return -1;
    }

    QList<CLineEx> t_BaseLineList;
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

int ElementPolyline::CatchOnElement(CRectEx rt, QTransform screenTrans, MPoint* ptCross)
{
    MPoint ptMouse;
    ptMouse.setX(rt.Xmin + (rt.Xmax - rt.Xmin) / 2);
    ptMouse.setY(rt.Ymin + (rt.Ymax - rt.Ymin) / 2);
    int w = rt.Width();

    for (int i = 0; i < m_basePointList.size() - 1; i++)
    {
        auto p1 = m_basePointList[i];
        auto p2 = m_basePointList[i + 1];
        if (!BaseGeoUtil::isPtBetweenSeg(ptMouse, p1, p2, w))
        {
            continue;
        }

        double d1 = BaseGeoUtil::ptToPtDist(ptMouse, p1);
        if (abs(d1) < w)
        {
            ptCross->setX(p1.x());
            ptCross->setY(p1.y());
            return i;
        }

        double d2 = BaseGeoUtil::ptToPtDist(ptMouse, p2);
        if (abs(d2) < w)
        {
            ptCross->setX(p2.x());
            ptCross->setY(p2.y());
            return i + 1;
        }

        MPoint ptIntersect;
        double dLen;
        bool bRet = BaseGeoUtil::calcFootOnSeg(ptMouse, p1, p2, ptIntersect, dLen);

        if (bRet)
        {
            QPoint pt1 = screenTrans.map(ptIntersect.toPoint());
            QPoint pt2 = screenTrans.map(ptMouse.toPoint());

            double d2PtLen = sqrt(pow(pt2.y() - pt1.y(), 2) + pow(pt2.x() - pt1.x(), 2));
            if (d2PtLen > 4)
            {
                continue;
            }

            if (ptCross != nullptr)
            {
                memcpy(ptCross, &ptIntersect, sizeof(MPoint));
            }

            return i;
        }
    }
    return -1;
}

//找到交点就把交点坐标传出
bool ElementPolyline::FineCrossPoint(CRectEx& rcSel, MPoint& resultPt, bool bSetStart)
{
    bool bCross = false;

    QList<CLineEx> m_LineList;
    QPoint pt1, pt2, pt3, pt4;
    pt1 = QPoint(rcSel.Xmin, rcSel.Ymin);
    pt2 = QPoint(rcSel.Xmin, rcSel.Ymax);
    pt3 = QPoint(rcSel.Xmax, rcSel.Ymax);
    pt4 = QPoint(rcSel.Xmax, rcSel.Ymin);
    CLineEx line = CLineEx(pt1, pt2);
    m_LineList.append(line);
    line = CLineEx(pt2, pt3);
    m_LineList.append(line);
    line = CLineEx(pt4, pt1);
    m_LineList.append(line);
    line = CLineEx(pt3, pt4);			//从右往左框，这条边基本是不可能的，所以放最后
    m_LineList.append(line);

    QList<CLineEx> t_BaseLineList;
    MPoint stratPt = m_basePointList.at(0);
    MPoint endPt = m_basePointList.at(m_basePointList.count() - 1);
    int nLen = m_basePointList.size();
    for (int i = 1; i < nLen; i++)
    {
        CLineEx tmpline(m_basePointList[i - 1].toPoint(), m_basePointList[i].toPoint());
        t_BaseLineList.append(tmpline);
    }

    QList<QPoint> ptArr;
    foreach(auto tline, m_LineList) {
        int nIndex = 0;
        if (bCross) {
            break;
        }
        foreach(auto secondline, t_BaseLineList) {
            if (CadMath::IsACross(tline, secondline)) {
                //线段有相交则求交点
                ptArr.append(CadMath::GetCross(tline, secondline));
                if (ptArr.size() == 2)
                {
                    //方框与曲线两个交点的中点作为新增加的节点
                    CRectEx tmpRc(ptArr[0], ptArr[1]);
                    tmpRc.NormalizeRect();
                    resultPt = toMPoint(tmpRc.CenterPoint());
                    //第nIndex个节点插入该点，所有节点往后移动
                    QList<MPoint> tPointList;
                    int tnBasePtLen = m_basePointList.count();
                    tPointList.append(resultPt);
                    //m_basePointList.insert(nIndex+1,resultPt);
                    if (bSetStart == true) {//把当前点设置为起点
                        for (int i = nIndex + 1; i < tnBasePtLen; i++) {
                            tPointList.append(m_basePointList[i]);
                        }
                        for (int i = 0; i < nIndex + 1; i++) {
                            tPointList.append(m_basePointList[i]);
                        }

                        //                        for(int i=0;i<nIndex+1;i++)
                        //                            ptArr[0] = m_basePointList.takeFirst();
                        //                        m_basePointList.append(ptArr[0]);
                        tPointList.append(resultPt);

                        tnBasePtLen = tPointList.count();
                        m_basePointList.clear();
                        for (int i = 0; i < tnBasePtLen; i++) {
                            m_basePointList.append(tPointList[i]);
                        }
                    }

                    bCross = true;
                    t_BaseLineList.clear();
                    break;
                    //return bCross;
                }
            }
            nIndex++;
        }
    }
    t_BaseLineList.clear();

    //删除重复点
    int nptLen = m_basePointList.count();
    for (int i = 1; i < nptLen; i++) {
        if (m_basePointList[i] == m_basePointList[i - 1]) {
            m_basePointList.removeAt(i);
            nptLen--;
            i--;
        }
    }

    return bCross;
}

MPoint ElementPolyline::GetFirstPoint() const
{
    QMutexLocker lock(&this->_mutex);

    MPoint pt;
    if (m_basePointList.size() > 0)
    {
        pt = m_basePointList.first();
    }
    return pt;
}

MPoint ElementPolyline::GetLastPoint() const
{
    QMutexLocker lock(&this->_mutex);

    MPoint pt;
    if (m_basePointList.size() > 0)
    {
        pt = m_basePointList.last();
    }
    return  pt;
}

void ElementPolyline::SetFirstPoint(MPoint pt)
{
    QMutexLocker lock(&this->_mutex);

    int nLen = m_basePointList.count();
    if (nLen == 0) {
        return;
    }
    m_basePointList[0] = pt;
}

void ElementPolyline::SetLastPoint(MPoint pt)
{
    QMutexLocker lock(&this->_mutex);

    int nLen = m_basePointList.count();
    if (nLen == 0) {
        return;
    }
    m_basePointList[nLen - 1] = pt;
}

double ElementPolyline::GetCurveLen() const
{
    double sumLen = 0;

    int nLen = m_basePointList.count();
    for (int i = 0; i < nLen - 1; i++) {
        sumLen += CadMath::ndist(m_basePointList[i].toPoint(), m_basePointList[i + 1].toPoint());
    }

    return sumLen;
}

int ElementPolyline::GetCurvePulLen(double dPul) const
{
    int sumLen = 0;

    int nLen = m_basePointList.count();
    for (int i = 0; i < nLen - 1; i++) {
        int mslen = 0;
        mslen = CadMath::ndist(m_basePointList[i].toPoint(), m_basePointList[i + 1].toPoint());
        int nPullen = mslen * dPul / DATA_UNIT;
        sumLen += nPullen;
    }

    return sumLen;
}
void ElementPolyline::XMirror(int x) {
    int nLen = m_basePointList.size();
    for (int i = 0; i < nLen; i++) {
        int tlen = m_basePointList[i].x() - x;
        int tx = m_basePointList[i].x() - 2 * tlen;
        m_basePointList[i].setX(tx);
    }
    m_elementRect.reset();
}
void ElementPolyline::YMirror(int y) {
    int nLen = m_basePointList.size();
    for (int i = 0; i < nLen; i++) {
        int tlen = m_basePointList[i].y() - y;
        int ty = m_basePointList[i].y() - 2 * tlen;
        m_basePointList[i].setY(ty);
    }
    m_elementRect.reset();
}

void ElementPolyline::XMirrorLayer(int x, unsigned char cLayer)
{
    if(m_cLayer!=cLayer){
        return;
    }
    int nLen = m_basePointList.size();
    for (int i = 0; i < nLen; i++) {
        int tlen = m_basePointList[i].x() - x;
        int tx = m_basePointList[i].x() - 2 * tlen;
        m_basePointList[i].setX(tx);
    }
    m_elementRect.reset();

}

void ElementPolyline::YMirrorLayer(int y, unsigned char cLayer)
{
    if(m_cLayer!=cLayer){
        return;
    }
    int nLen = m_basePointList.size();
    for (int i = 0; i < nLen; i++) {
        int tlen = m_basePointList[i].y() - y;
        int ty = m_basePointList[i].y() - 2 * tlen;
        m_basePointList[i].setY(ty);
    }
    m_elementRect.reset();

}

ElementPolyline* ElementPolyline::Clone(void)
{
    ElementPolyline* pBase = new ElementPolyline();

    int nLen = m_basePointList.size();
    for (int i = 0; i < nLen; i++) {
        pBase->m_basePointList.append(m_basePointList[i]);
    }
    CloneBase(pBase);

    return pBase;
}

int ElementPolyline::GetAllPoint(QList<MPoint>& tPtList)
{
    int nSumDis = 0;
    int nLen = m_basePointList.size();
    int nCount = 0;
    for (int i = 0; i < nLen; i++) {
        MPoint pt = m_basePointList[i];
        if(m_cTechType != TECH_RING_CUT){
            pt.SetEnableEquidis(1);
        }
        else{
            pt.SetEnableEquidis(0);
        }
        tPtList.append(pt);
    }
    return  nLen;

    if (nLen > 0) {
        tPtList.append(m_basePointList[0]);
        nCount++;
        for (int i = 1; i < nLen; i++) {
            double dis = 0;
            double tangleArc = 150;
            CadMath::DistancePP(m_basePointList[i - 1].toPoint(), m_basePointList[i].toPoint(), dis);
            if ((i + 1) < nLen) {
                tangleArc = CadMath::CalculateAngleLL(m_basePointList[i - 1].x(), m_basePointList[i - 1].y(),
                    m_basePointList[i].x(), m_basePointList[i].y(), m_basePointList[i + 1].x(), m_basePointList[i + 1].y());
            }
            double  tangle = CadMath::RadianToAngle(tangleArc);
            tangle = qAbs(tangle);
            if (dis < 500 && i < nLen - 1 /*&&tangle>30*/) {
                m_basePointList.removeAt(i);
                i--;
                nLen--;
            }
            else {
                tPtList.append(m_basePointList[i]);

                if (tangle > 70) {
                    nSumDis += dis;
                }
                nCount++;
            }
        }
    }
    return  nCount;
}

int ElementPolyline::GetCatchPoint(QList<MPoint>& tPtList)
{
    int nLen = m_basePointList.size();

    for (int i = 0; i < nLen; i++) {
        tPtList.append(m_basePointList[i]);

        if (i < nLen - 1) {
            QLine line = QLine(m_basePointList[i].toPoint(), m_basePointList[i + 1].toPoint());
            MPoint ptCen = toMPoint(line.center());
            tPtList.append(ptCen);
        }
    }

    ElementBase::GetCatchPoint(tPtList);
    return  nLen;
}

/** 遇到拐角大于70度，就检查一下累计长度是否小于25mm，小于的话需要限速，角度大于70度之后要清零累加的长度
 * @brief ElementPolyline::GetAllFeedPoint
 * @param tPtList
 * @param tFlagList
 * @return
 */
int ElementPolyline::GetAllFeedPoint(QList<MPoint>& tPtList, QList<int>& tFlagList)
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
            double tangleArc = 3.14;
            CadMath::DistancePP(m_basePointList[i - 1].toPoint(), m_basePointList[i].toPoint(), dis);
            if ((i + 1) < nLen) {
                tangleArc = CadMath::CalculateAngleLL(m_basePointList[i - 1].x(), m_basePointList[i - 1].y(),
                    m_basePointList[i].x(), m_basePointList[i].y(), m_basePointList[i + 1].x(), m_basePointList[i + 1].y());
            }
            double  tangle = CadMath::RadianToAngle(tangleArc);
            tangle = qAbs(tangle);
            if (dis < 10 && i <= nLen - 1 /*&&tangle>30*/) {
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

int ElementPolyline::GetAllFeedPoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList)
{
    //int nDirX = 0;
    //int nDirY = 0;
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

int ElementPolyline::GetAllFeedPointEquidis(QList<MPoint> &tPtList, QList<int> &tFlagList, QList<int> &tSumList)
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
                if((m_basePointList[i+1].GetEnableEquidis()==0 && m_basePointList[i].GetEnableEquidis()==1)
                 ||(m_basePointList[i].GetEnableEquidis()==1 && m_basePointList[i-1].GetEnableEquidis()==0)){
                    tangle = 90;
                }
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

int ElementPolyline::GetAllGluePoint(QList<GluePoint>& tPtList)
{
    int nLen = m_ComparePoint.count();
    for (int i = 0; i < nLen; i++) {
        tPtList.append(m_ComparePoint[i]);
    }
    return nLen;
}

int ElementPolyline::GetAllGluePoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList)
{
    int nCount = 0;

    return  nCount;
}

int ElementPolyline::GetAllGluePoint_2(QList<GluePoint>& tPtList)
{
    int nLen = m_ComparePoint.count();
    for (int i = 0; i < nLen; i++) {
        tPtList.append(m_ComparePoint[i]);
    }
    return nLen;
}

void ElementPolyline::CalSpeedLookAhead(double& tangle, double dis, double dis2, int& nSumDis, int& nRecordIndex, int& i, QList<int>& tFlagList)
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

void ElementPolyline::CalDirChangeAhead(int nDirX, int nDirY, double dis, int i, int& nSumDis, int& nRecordIndex, QList<int>& tFlagList)
{
    if (true) {
        if (i == 1) {
            nSumDis += dis;
            tFlagList.append(0);
            //求与趋势变化节点对比，求出趋势状态
            nDirX = m_basePointList[i].x() - m_basePointList[i - 1].x();
            nDirY = m_basePointList[i].y() - m_basePointList[i - 1].y();
            if (nDirX < 0) { nDirX = -1; }
            if (nDirX > 0) { nDirX = 1; }
            if (nDirY < 0) { nDirY = -1; }
            if (nDirY > 0) { nDirY = 1; }
        }
        else {
            //对比上一个点查看曲线趋势是否有出现变向
            int tndirX = m_basePointList[i].x() - m_basePointList[i - 1].x();
            int tndirY = m_basePointList[i].y() - m_basePointList[i - 1].y();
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
void ElementPolyline::CalGluePoint(double tangle, double dis, int& nGluePointSumDis, QList<int>& tSumList)
{
    if (tangle > 30 ) {//与上一先对对比，角度变化大于30度就保留尖角点
        nGluePointSumDis += dis;
        tSumList.append(nGluePointSumDis);
        nGluePointSumDis = 0;
    }
    else {
        tSumList.append(0);
        nGluePointSumDis += dis;
    }
}

/** 鼠标经过节点时，节点放大显示
 * @brief ElementPolyline_1::ShowEditPoint
 * @param nPtIndex
 */
void ElementPolyline::ShowEditPoint(int nWidth)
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

void ElementPolyline::SelEditPoint()
{
    //    m_nCurMousePressIndex = nPtIndex;
    m_listPressPtIndex.clear();
    foreach(auto nIndex, m_listHoverPtIndex) {
        m_listPressPtIndex.append(nIndex);
    }
}

void ElementPolyline::MoveEditPoint(int nPtIndex, MPoint ptNew)
{
    int   nLen = m_basePointList.count();
    //
    for(int i=0;i<nLen;i++){
        if(i==0){//排除起点和终点
            continue;
        }
        for(int j=i+1;j<nLen;j++){
            if(j==nLen-1){
                continue;
            }
            if(m_basePointList[i]==m_basePointList[j]){
                m_listPressPtIndex.removeOne(j);
            }

        }
    }
    foreach(auto nIndex, m_listPressPtIndex) {
        if (nIndex >= nLen) {
            nIndex = nLen - 1;
        }
        MPoint ptTmp = m_basePointList[nIndex];
        m_basePointList[nIndex] = ptNew;
        for(int i=0;i<POINT_TECH_LEN;i++){
            m_basePointList[nIndex].m_TechInfoList[i]=ptTmp.m_TechInfoList[i];
        }
    }
}

void ElementPolyline::AddEditPoint(int nPtIndex)
{
    int nAddX = 300000;
    if (g_nOrigin == 1) {
        nAddX = -300000;
    }
    MPoint ptNew = MPoint(m_basePointList[nPtIndex].x() + nAddX, m_basePointList[nPtIndex].y());
    m_basePointList.insert(nPtIndex, ptNew);
}

void ElementPolyline::DeleteEditPoint(int nPtIndex)
{
    m_basePointList.removeAt(nPtIndex);
}

MPoint ElementPolyline::GetPoint(int nPtIndex)
{
    int nLen = m_basePointList.size();
    if (nPtIndex >= nLen)
        return MPoint(0, 0);

    return  m_basePointList[nPtIndex];
}

/**
 * @brief ElementPolyline::AddPoint 增加曲线节点
 * @param pt
 */
void ElementPolyline::AddPoint(MPoint pt)
{
    QMutexLocker lock(&this->_mutex);
    m_basePointList.append(pt);
}

/**
 * @brief ElementPolyline::GetEditPoint
 * @param tPtList 被编辑的节点坐标
 * @return  节点数量
 */
int ElementPolyline::GetEditPoint(QList<MPoint>& tPtList)
{
    int nLen = m_listPressPtIndex.count();
    for (int i = 0; i < nLen; i++) {
        tPtList.append(m_basePointList[m_listPressPtIndex[i]]);
    }
    return nLen;
}

int ElementPolyline::SetEditPointTechInfo(int nValue, int nIndex)
{
    int nLen = m_listPressPtIndex.count();
    for (int i = 0; i < nLen; i++)
    {
        m_basePointList[m_listPressPtIndex[i]].SetEditPointTechInfo(nValue,nIndex);
    }
    m_listPressPtIndex.clear();
    return nLen;
}

int ElementPolyline::ResetAllPointTechInfo(int nValue, int nIndex)
{
    int nLen = m_basePointList.count();
    for(int i=0;i<nLen;i++){
        m_basePointList[i].SetEditPointTechInfo(nValue,nIndex);
    }
    return nLen;
}

//修改起点
bool ElementPolyline::ModifyStartPoint(CRectEx& rcSel, MPoint logicPt)
{
    bool bRes = false;

    CRectEx rect = CalcRect();	//这里计算了边框，后面则不用计算
    if (rcSel.IsInclude(rect))				//如果包含，则直接是选中的
        return true;
    CRectEx tmp;
    if (rcSel.IntersectRect(rect, tmp) == false)//如果矩形外框不相交，直接返回没框中
        return false;

    //bool bCross = false;

    MPoint resultPt;
    bRes = FineCrossPoint(rcSel, resultPt, true);

    return bRes;
}

int ElementPolyline::BreakLine(CRectEx& rcSel, MPoint logicPt)
{
    int bRes = false;
    CRectEx rect = CalcRect();	//这里计算了边框，后面则不用计算
    if (rcSel.IsInclude(rect))				//如果包含，则直接是选中的
        return true;
    CRectEx tmp;
    if (rcSel.IntersectRect(rect, tmp) == false)//如果矩形外框不相交，直接返回没框中
        return false;

    MPoint resultPt;
    bRes = _fine_cross_point(rcSel, resultPt);

    return bRes;
}

//设置坐标系参数
void ElementPolyline::SetPaintPara(CadPaintPara* pPara)
{
    paint_para = pPara;
    ElementBase::SetPaintPara(pPara);
}

//平滑功能
void ElementPolyline::ElementSmooth()
{
    //曲线平滑参数
    //平滑距离   低中高平滑强度  看经验值来调 好
    double m_dMinDist = 50;//mm
    m_dMinDist *= DATA_UNIT;//转换成um
    //平滑平缓碎线
    double m_dFlapAngle = 45;
    //平滑尖角 也可以用角度来调整
    double m_dSharpAngle = 135;
    //超长直线倒角过度   就是看你需不需要倒角 一般都开了
    bool m_dLongMode = true;
    //这个是细分
    double dev = 40.0;
    //8段强制打断设置  平滑段数
    int MaxLevel = 16;
    //其实如果没有halcon辅助  我也做不出来 这个有用到halcon函数吗
    QVector<MPoint> CurvePoints = m_basePointList;
    int nCurvePtLen = CurvePoints.count();
    double Distance = 0;
    double theta;
    double XI = 0;
    double YI = 0;
    double t;
    double tx;
    double ty;
    QVector<MPoint> resultPoints;
    QVector<MPoint> tempPoints;
    QVector<int> a_para;
    QVector<int> tmp;
    for (int i = 0; i < nCurvePtLen; i++)
    {
        if (i > 0 && i < nCurvePtLen - 1)
        {
            QPointF ptFirst = QPointF(CurvePoints[i - 1].x(), CurvePoints[i - 1].y());
            QPointF ptSecond = QPointF(CurvePoints[i].x(), CurvePoints[i].y());
            QPointF ptThrid = QPointF(CurvePoints[i + 1].x(), CurvePoints[i + 1].y());
            double radAngle = CadMath::CalculateAngleLL(ptFirst, ptSecond, ptThrid);
            //角度转弧度
            double degAngle = 180 * radAngle / PI;
            if (tempPoints.size() > 0) {
                int tIndex = tempPoints.count() - 1;//临时链表最后一个点
                MPoint ptTempEnd = tempPoints[tIndex];
                CadMath::DistancePP(ptTempEnd.toPoint(), CurvePoints[i].toPoint(), Distance);
            }
            //距离足够就直接加入
            //距离过大的 就按照最大距离的某个比例截取   因为有些长距离的线 不平滑也不好
            //直接用最大距离截取也不好
            if (Distance <= m_dMinDist) {
                tempPoints.append(CurvePoints[i]);
            }
            else {
                //超长直线倒角过度
                if (m_dLongMode) {
                    int tIndex = tempPoints.count() - 1;
                    MPoint ptTempEnd = tempPoints[tIndex];
                    //线段与X轴方向形成的夹角弧度
                    theta = CadMath::CalculateAngleLX(ptTempEnd.toPoint(), CurvePoints[i].toPoint());

                    XI = tempPoints[(tempPoints.size()) - 1].x() - ((m_dMinDist / 5) * sin(theta));
                    YI = tempPoints[(tempPoints.size()) - 1].y() + ((m_dMinDist / 5) * cos(theta));

                    tempPoints.append(MPoint(XI, YI));

                    theta = CadMath::CalculateAngleLX(CurvePoints[i].x(), CurvePoints[i].y(), tempPoints[(tempPoints.size()) - 1].x(), tempPoints[(tempPoints.size()) - 1].y());

                    XI = CurvePoints[i].x() - ((m_dMinDist / 5) * sin(theta));
                    YI = CurvePoints[i].y() + ((m_dMinDist / 5) * cos(theta));

                    tempPoints.append(MPoint(XI, YI));
                }
            }
            bool DistMode = false;
            if (Distance > m_dMinDist) {
                if (m_dLongMode) {
                    DistMode = false;
                }
                else {
                    DistMode = true;
                }
            }
            else {
                DistMode = false;
            }
            if ((abs(degAngle) > m_dFlapAngle && abs(degAngle) < m_dSharpAngle) || tempPoints.count() >= MaxLevel || DistMode) {
                if (0 != (int((tempPoints.size()) >= 3))) {
                    //构建杨辉三角
                    a_para.resize(tempPoints.size());
                    a_para[0] = 1;
                    a_para[1] = 1;
                    for (int y = 3; y <= a_para.size(); y++) {
                        tmp.resize(y - 1);
                        for (int j = 0; j < tmp.size(); j++) {
                            tmp[j] = a_para[j];
                        }
                        a_para[0] = 1;
                        a_para[y - 1] = 1;
                        for (int j = 0; j < (y - 2); j++) {
                            a_para[j + 1] = tmp[j] + tmp[j + 1];
                        }
                    }
                    double tdev = abs((dev * (a_para.size() * 1.0)) / (MaxLevel * 1.0));
                    for (double j = 0; j <= tdev; j++) {
                        t = j / tdev;
                        tx = 0;
                        ty = 0;
                        for (int k = 0; k < a_para.size(); k++) {
                            tx += a_para[k] * pow((1 - t), (a_para.size() - 1) - k) * pow(t, k) * tempPoints[k].x();
                            ty += a_para[k] * pow((1 - t), (a_para.size() - 1) - k) * pow(t, k) * tempPoints[k].y();
                        }
                        resultPoints.append(MPoint(tx, ty));
                    }
                }
                else {
                    for (int j = 0; j < tempPoints.size(); j++) {
                        resultPoints.append(tempPoints[j]);
                    }
                }
                tempPoints.clear();
            }
        }
        else if (i == nCurvePtLen - 1) {
            //最后一点不用判断角度  因为上一点的角度过大已经清算了
            bool hv_isSuitable = false;
            if (0 != (int((tempPoints.size()) > 0))) {
                CadMath::DistancePP(tempPoints[(tempPoints.size()) - 1].x(), tempPoints[(tempPoints.size()) - 1].y(),
                    CurvePoints[i].x(), CurvePoints[i].y(), Distance);
            }
            if (Distance <= m_dMinDist && tempPoints.size() < MaxLevel) {
                tempPoints.append(MPoint(CurvePoints[i].x(), CurvePoints[i].y()));
                hv_isSuitable = true;
            }
            else {
                if (m_dLongMode) {
                    theta = CadMath::CalculateAngleLX(tempPoints[(tempPoints.size()) - 1].x(), tempPoints[(tempPoints.size()) - 1].y(), CurvePoints[i].x(), CurvePoints[i].y());
                    XI = tempPoints[(tempPoints.size()) - 1].x() - ((m_dMinDist / 5) * sin(theta));
                    YI = tempPoints[(tempPoints.size()) - 1].y() + ((m_dMinDist / 5) * cos(theta));
                    tempPoints.append(MPoint(XI, YI));
                }
            }
            //最后的清算
            if (tempPoints.size() >= 3) {
                //构建杨辉三角
                a_para.resize(tempPoints.size());
                a_para[0] = 1;
                a_para[1] = 1;
                for (int y = 3; y <= a_para.size(); y++) {
                    tmp.resize(y - 1);
                    for (int j = 0; j < tmp.size(); j++) {
                        tmp[j] = a_para[j];
                    }
                    a_para[0] = 1;
                    a_para[y - 1] = 1;
                    for (int j = 0; j < (y - 2); j++) {
                        a_para[j + 1] = tmp[j] + tmp[j + 1];
                    }
                }
                double tdev = abs((dev * (a_para.size() * 1.0)) / (MaxLevel * 1.0));
                for (double j = 0; j <= tdev; j++) {
                    t = j / tdev;
                    tx = 0;
                    ty = 0;
                    for (int k = 0; k < a_para.size(); k++) {
                        tx += a_para[k] * pow((1 - t), (a_para.size() - 1) - k) * pow(t, k) * tempPoints[k].x();
                        ty += a_para[k] * pow((1 - t), (a_para.size() - 1) - k) * pow(t, k) * tempPoints[k].y();
                    }
                    resultPoints.append(MPoint(tx, ty));
                }
            }
            else {
                for (int j = 0; j < tempPoints.size(); j++) {
                    resultPoints.append(MPoint(tempPoints[j].x(), tempPoints[j].y()));
                }
            }
            if (hv_isSuitable == false) {
                resultPoints.append(MPoint(CurvePoints[i].x(), CurvePoints[i].y()));
            }
        }
        //如果距离过大 需要先清算 最后再加入
        if (tempPoints.size() == 0) {
            tempPoints.append(CurvePoints[i]);
        }
        if (i == 0 && m_dLongMode) {
            CadMath::DistancePP(CurvePoints[i].toPoint(), CurvePoints[i + 1].toPoint(), Distance);
            if (Distance > m_dMinDist) {
                resultPoints.append(CurvePoints[i]);
                theta = CadMath::CalculateAngleLX(CurvePoints[i + 1].toPoint(), CurvePoints[i].toPoint());
                XI = CurvePoints[i + 1].x() - ((m_dMinDist / 5) * sin(theta));
                YI = CurvePoints[i + 1].y() + ((m_dMinDist / 5) * cos(theta));
                tempPoints.clear();
                tempPoints.append(MPoint(XI, YI));
            }
        }
    }
    m_basePointList.clear();
    int nResLen = resultPoints.count();
    for (int ri = 0; ri < nResLen; ri++) {
        m_basePointList.append(MPoint(resultPoints[ri].x(), resultPoints[ri].y()));
    }
}

//判断图形是否为空
bool ElementPolyline::IsCurveEmpty()
{
    bool bRes = true;
    if (m_basePointList.count() != 0)
        bRes = false;
    return bRes;
}

//判断曲线选向(1:顺时针1:逆时针-1:无法判断方向)
int ElementPolyline::GetCurveDir()
{
    int tResult = 0;

    SDPoint centerPt;
    //int nXmax = m_elementRect.Xmax;

    int nLen = m_basePointList.count();
    if (nLen < 3) {
        return 0;//节点小于3 无法判断旋向
    }

    //格林公式求出每个向量的曲线积分，计算代数和，如果为正值则是逆时针
    double sum = 0.0;
    for (int i = 0; i < nLen - 1; i++) {
        MPoint pt1 = m_basePointList[i];
        MPoint pt2 = m_basePointList[i + 1];
        sum += (-0.5 * (pt2.y() + pt1.y()) * (pt2.x() - pt1.x()));
    }
    if (sum > 0.0)//逆时针
        tResult = 1;
    else if (sum < 0.0)
        tResult = -1;

    return tResult;
}

bool ElementPolyline::setStartPoint(int ptId)
{
    auto p1 = m_basePointList[0];
    auto p2 = m_basePointList.back();
    if (!BaseGeoUtil::samePoint(p1, p2))
    {
        return false;
    }

    if (ptId == 0)
    {
        return true;
    }

    if (ptId < 0 || ptId >= m_basePointList.size())
    {
        return false;
    }
    m_basePointList.pop_back();
    int dist = ptId;

    std::rotate(m_basePointList.begin(), m_basePointList.begin() + dist, m_basePointList.end());
    m_basePointList.push_back(m_basePointList[0]);

    return true;
}

ElementBase* ElementPolyline::GetAvoidCurve(CLineEx tline, QString& strErr)
{
    ElementBase* pBase1 = new ElementPolyline();
    ElementBase* pBase2 = new ElementPolyline();
    bool bRes = false;
    //int nCurveLen = GetLength();
    int nCalLen = 0;
    int nCrossTimes = 0;
    int nCrossType = 0;//2.存在T形相交
    //int nFirstIndex = 0;
    //int nSecondIndex = 0;
    MPoint ptStart = MPoint(int(tline.pt1.x * DATA_UNIT), int(tline.pt1.y * DATA_UNIT));
    QList<MPoint> ptCrossList;//记录交点坐标
    QList<int> nCrossIndex;//记录产生交点的段号
    QList<int> nCrossSum;//记录每一段的长度
    int nLen = m_basePointList.count();

    for (int i = 1; i < nLen; i++) {//获取交点信息与段长等数据
        CLineEx tPtLine(m_basePointList[i - 1].toPoint(), m_basePointList[i].toPoint());
        //判断两线段是否有交点
        //int bCross = CadMath::IsACross(tPtLine,tline);
        int bCross = false;//CCadMath_1::IsACrossType(tPtLine,tline);
        bool bRes = tPtLine.fun(tline);
        if (bRes == true) {
            bCross = 1;
        }
        else {
            bCross = 0;
        }        //以两个交点判断作为依据认为空走线穿过避让区，但需要区分线段相交方式
        //1.如果只有一个交点的情况下，线段T形相交是允许的，线段十字相交不允许
        //2.如果有两个以上交点，线段T形相交和十字相交都是允许的
        if (bCross != 0 && nCrossTimes == 0) {
            nCrossTimes++;
            if (bCross == 2) {
                nCrossType = bCross;
            }
            nCrossIndex.append(i);
            MPoint ptCross = toMPoint(CadMath::GetCross(tPtLine, tline));
            ptCrossList.append(ptCross);
            //开始累计线段长度
        }
        else if (bCross != 0 && nCrossTimes != 0) {
            nCrossTimes++;
            if (bCross == 2) {
                nCrossType = bCross;
            }
            nCrossIndex.append(i);//记录当前交点所在段号
            MPoint ptCross = toMPoint(CadMath::GetCross(tPtLine, tline));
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
        //strErr = tr("加工曲线在避让区域内，请修改图形确保避让曲线内没有加工图形");
    }
    else if (nCrossTimes > 1 || (nCrossTimes == 1 && nCrossType == 2)) {//有两个以上的交点
        bRes = true;
        //查找离空走线段起点最近的交点
        QPoint ptStart = tline.GetQpt1();
        int nStartCount = ptCrossList.count();
        int nStartIndex = 0;
        int ndist = 99999999;
        for (int i = 0; i < nStartCount; i++) {
            int ncurdist = CadMath::ndist(ptStart, ptCrossList[i].toPoint());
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
            int ncurdist = CadMath::ndist(ptEnd, ptCrossList[i].toPoint());
            if (ncurdist < ndist) {
                ndist = ncurdist;
                nEndIndex = i;
            }
        }
        int nSrcEndPtIndex = nCrossIndex[nEndIndex];//得到末尾点所在段号

        //         pBase1->AddPoint(ptStart);
        //         pBase2->AddPoint(ptStart);
        pBase1->AddPoint(ptCrossList[nStartIndex]);//添加起始交点
        pBase2->AddPoint(ptCrossList[nStartIndex]);
        //判断起始点段号与末尾点段号的大小，求出两个方向的曲线数据，然后选出距离短的曲线作为结果数据
        if (nSrcStartPtIndex < nSrcEndPtIndex) {
            int nCurIndex = nSrcStartPtIndex;
            //正方向增加索引直到末尾点
            while (true) {
                if (nCurIndex == nSrcEndPtIndex) {
                    //pBase1->AddPoint(ptEnd);
                    break;
                }
                pBase1->AddPoint(m_basePointList[nCurIndex]);
                nCurIndex++;
            }
            //负方向减小索引直到末尾点
            nCurIndex = nSrcStartPtIndex - 1;
            if (nCurIndex < 0) {
                nCurIndex = nLen - 1;
            }
            while (true) {
                pBase2->AddPoint(m_basePointList[nCurIndex]);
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
                pBase1->AddPoint(m_basePointList[nCurIndex]);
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
                pBase2->AddPoint(m_basePointList[nCurIndex]);
                if (nCurIndex == nSrcEndPtIndex) {
                    //pBase2->AddPoint(ptEnd);
                    break;
                }
                nCurIndex--;
            }
        }
        else if (nSrcStartPtIndex == nSrcEndPtIndex) {
            pBase1->AddPoint(m_basePointList[nSrcStartPtIndex]);
        }
        pBase1->AddPoint(ptCrossList[nEndIndex]);//添加末尾交点
        pBase2->AddPoint(ptCrossList[nEndIndex]);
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

/**
 * @brief ElementPolyline::length_adjust 对对应的线段的首或者尾巴进行伸缩操作
 * @param type  伸缩类型 head:头部  tail:尾部  both: 首尾同时移动
 * @param length 长度（单位微米，整形）
 */
void ElementPolyline::length_adjust(const QString type, const int length)
{
    MPoint begin, end;
    // 当需要延长时，只需要求出对应的延长后的点，然后加进去就行
    if (length >= 0) {
        if (type == "tail") {
            const int count = m_basePointList.count();
            begin = m_basePointList.at(count - 2);
            end = m_basePointList.at(count - 1);
            m_basePointList.append(_get_flex_point(begin, end, length));
        }
        else if (type == "head") {
            begin = m_basePointList.at(1);
            end = m_basePointList.at(0);
            m_basePointList.insert(0, _get_flex_point(begin, end, length));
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
                const int count = m_basePointList.count();
                // 求得到的两点的距离
                begin = m_basePointList.at(count - 2);
                end = m_basePointList.at(count - 1);
                MPoint pdis = end - begin;
                double tlen = sqrt(pdis.x() * pdis.x() + pdis.y() * pdis.y());
                // 执行删除最后一点
                lastp = m_basePointList.takeLast();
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
            m_basePointList.append(_get_flex_point(m_basePointList.last(), lastp, -tarlen));
        }
        else if (type == "head") {
            MPoint firstp; //用于记录首端被删除的点
            // 进行缩短
            while (true) {
                const int count = m_basePointList.count();
                // 求得到的两点的距离
                begin = m_basePointList.at(1);
                end = m_basePointList.at(0);
                MPoint pdis = end - begin;
                double tlen = sqrt(pdis.x() * pdis.x() + pdis.y() * pdis.y());
                // 执行删除第一个点
                firstp = m_basePointList.takeFirst();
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
            m_basePointList.insert(0, _get_flex_point(m_basePointList.first(), firstp, -tarlen));
        }
        else if (type == "both") {
            // 先在尾巴剪短
            length_adjust("tail", length);
            // 再在开头剪短
            length_adjust("head", length);
        }
    }
}

int ElementPolyline::GetTotalDrawNum()
{
    int nPtNum = 0;
    nPtNum = m_basePointList.count();
    return nPtNum;
}

int ElementPolyline::CalGluePt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList)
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
    m_ComparePoint.clear();
    m_ComparePoint.resize(nLen - 1);

    for (int i = 1; i < nLen; i++) {
        /**npTotalPoint += */CalGluePara(dMinDist, dMaxDist, &nPrecision, tSumList[i - 1], dPointLen, &dNewDist, &nErr);
        if (tSumList[i - 1] != 0 && tSumList[i - 1] > (dPointLen * DATA_UNIT)) {
            nResidue = 0;//每个符合保留节点的拐角的起始处，清空剩余长度
        }
        else if (tSumList[i - 1] != 0 && tSumList[i - 1] < (dMinDist * DATA_UNIT)) {
            nClose = 1;//出现一段折角比较大，段长小于最小点间距，则下一个点直接忽略
            if (nResidue > dMinDist && nResidue < dMaxDist) {//点最后一个点
                m_ComparePoint[i - 1].append_point(ptList[i]);
            }

            nResidue = 0;
        }
        if (dNewDist != 0) {
            nResidue = CalGluePtCoor(i - 1, nClose, dNewDist, &nPrecision, ptList[i - 1], ptList[i], nResidue);
            nClose = 0;
        }

        if (i == nLen - 1 && nResidue > dMinDist && nResidue < dMaxDist) {//点最后一个点
            m_ComparePoint[i - 1].append_point(ptList[i]);
        }
        int nCurLen = m_ComparePoint[i - 1].get_point_count();
        if (nCurLen == 0) {
            nCurLen = m_ComparePoint[i - 1].m_PoinIdList.count();
            g_nAppendPointIndex -= nCurLen;
            m_ComparePoint[i - 1].m_PoinIdList.clear();
        }
    }

    int nGluePointLen = m_ComparePoint.count();
    for (int n = 0; n < nGluePointLen - 1; n++) {
        m_ComparePoint[n].CheckRepeatPoint();
        int nCheckLen = m_ComparePoint[n].get_point_count();
        int nCheckLen2 = m_ComparePoint[n + 1].get_point_count();
        if (n < (nGluePointLen - 2) && nCheckLen != 0 && nCheckLen2 != 0) {//与下一段的等间距链表起始点对比，查看是否与上一段末尾点重合，重合就删除下一段的起点
            MPoint pt1 = m_ComparePoint[n].get_point_value(m_ComparePoint[n].get_point_count() - 1);
            MPoint pt2 = m_ComparePoint[n + 1].get_point_value(0);
            int nDist = CadMath::ndist(pt1.toPoint(), pt2.toPoint());
            if (nDist < 100) {
                m_ComparePoint[n + 1].remove_point_at(0);
            }
        }
    }
    int nGlueLen = m_ComparePoint.count();
    for (int i = 0; i < nGlueLen; i++) {
        pGluePointList.append(&(m_ComparePoint[i]));
    }
    *npTotalPoint += nGluePointLen;
    return nRes;
}

int ElementPolyline::CalGluePara(double dMinPtLen, double dMaxPtLen, int* pnPrecision, int nSumLen, double tdPspPointLen, double* pdNewDist, int* pnErr)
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

double ElementPolyline::CalGluePtCoor(int nPtIndex, int nClose, double dNewPsplen, int* pnPrecision, MPoint pt1, MPoint pt2, double nResidue)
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
                    int nGlueCount = m_ComparePoint[nPtIndex].get_point_count();
                    if (nGlueCount != 0) {
                        int prePtx = m_ComparePoint[nPtIndex].get_point_value(nGlueCount - 1).x();
                        int prePty = m_ComparePoint[nPtIndex].get_point_value(nGlueCount - 1).y();
                        if (prePtx != nPtx || prePty != nPty) {
                            m_ComparePoint[nPtIndex].append_point(pt);
                        }
                    }
                    else {
                        m_ComparePoint[nPtIndex].append_point(pt);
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
                int nGlueCount = m_ComparePoint[nPtIndex].get_point_count();
                if (nGlueCount != 0) {
                    int prePtx = m_ComparePoint[nPtIndex].get_point_value(nGlueCount - 1).x();
                    int prePty = m_ComparePoint[nPtIndex].get_point_value(nGlueCount - 1).y();
                    if (prePtx != nPtx || prePty != nPty) {
                        m_ComparePoint[nPtIndex].append_point(pt1);
                    }
                }
                else {
                    m_ComparePoint[nPtIndex].append_point(pt1);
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
            int nGlueCount = m_ComparePoint[nPtIndex].get_point_count();
            if (nGlueCount != 0) {
                int prePtx = m_ComparePoint[nPtIndex].get_point_value(nGlueCount - 1).x();
                int prePty = m_ComparePoint[nPtIndex].get_point_value(nGlueCount - 1).y();
                if (prePtx != nPtx || prePty != nPty) {
                    m_ComparePoint[nPtIndex].append_point(pt2);
                }
            }
            else {
                m_ComparePoint[nPtIndex].append_point(pt2);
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
            int nGlueCount = m_ComparePoint[nPtIndex].get_point_count();
            if (nGlueCount != 0) {
                int prePtx = m_ComparePoint[nPtIndex].get_point_value(nGlueCount - 1).x();
                int prePty = m_ComparePoint[nPtIndex].get_point_value(nGlueCount - 1).y();
                if (prePtx != nPtx || prePty != nPty) {
                    m_ComparePoint[nPtIndex].append_point(pt);
                }
            }
            else {
                m_ComparePoint[nPtIndex].append_point(pt);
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
                        int nGlueCount = m_ComparePoint[nPtIndex].get_point_count();
                        if (nGlueCount != 0) {
                            int prePtx = m_ComparePoint[nPtIndex].get_point_value(nGlueCount - 1).x();
                            int prePty = m_ComparePoint[nPtIndex].get_point_value(nGlueCount - 1).y();
                            if (prePtx != nPtx || prePty != nPty) {
                                m_ComparePoint[nPtIndex].append_point(pt);
                            }
                        }
                        else {
                            m_ComparePoint[nPtIndex].append_point(pt);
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


int ElementPolyline::CalEquidisPt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList)
{
    int nRes = 0;
    int nErr = 0;
    QList<MPoint> ptList;
    QList<int> tFlagList;
    QList<int> tSumList;
    m_ComparePoint.clear();
    GetAllFeedPointEquidis(ptList, tFlagList, tSumList);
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
    m_ComparePoint.clear();
    m_ComparePoint.resize(nLen - 1);

    for (int i = 1; i < nLen; i++) {

        /**npTotalPoint += */CalEquidisPara(dMinDist, dMaxDist, &nPrecision, tSumList[i - 1], dPointLen, &dNewDist, &nErr);
        if (tSumList[i - 1] != 0 && tSumList[i - 1] > (dPointLen * DATA_UNIT)) {
            nResidue = 0;//每个符合保留节点的拐角的起始处，清空剩余长度
        }
        else if (tSumList[i - 1] != 0 && tSumList[i - 1] < (dMinDist * DATA_UNIT)) {
            nClose = 1;//出现一段折角比较大，段长小于最小点间距，则下一个点直接忽略
            if (nResidue > dMinDist && nResidue < dMaxDist) {//点最后一个点
                m_ComparePoint[i - 1].append_point(ptList[i]);
            }

            nResidue = 0;
        }
        if (dNewDist != 0) {
            if(ptList[i].GetEnableEquidis()==0 || ptList[i-1].GetEnableEquidis()==0){

                nResidue = 0;//实现不使能的等距点按照原本曲线保留起点终点
                /*环切线部分不生成等间距点

//                m_ComparePoint[i - 1].append_point(ptList[i]);
                continue;
                */
            }
            nResidue = CalEquidisPtCoor(i - 1, nClose, dNewDist, &nPrecision, ptList[i - 1], ptList[i], nResidue);
            nClose = 0;
        }

        if (i == nLen - 1 && nResidue > dMinDist && nResidue < dMaxDist) {//点最后一个点
            m_ComparePoint[i - 1].append_point(ptList[i]);
        }
        int nCurLen = m_ComparePoint[i - 1].get_point_count();
        if (nCurLen == 0) {
            nCurLen = m_ComparePoint[i - 1].m_PoinIdList.count();
            g_nAppendPointIndex -= nCurLen;
            m_ComparePoint[i - 1].m_PoinIdList.clear();
        }
    }

    int nGluePointLen = m_ComparePoint.count();
    for (int n = 0; n < nGluePointLen - 1; n++) {
        m_ComparePoint[n].CheckRepeatPoint();
        int nCheckLen = m_ComparePoint[n].get_point_count();
        int nCheckLen2 = m_ComparePoint[n + 1].get_point_count();
        if (n <= (nGluePointLen - 2) && nCheckLen != 0 && nCheckLen2 != 0) {//与下一段的等间距链表起始点对比，查看是否与上一段末尾点重合，重合就删除下一段的起点
            MPoint pt1 = m_ComparePoint[n].get_point_value(m_ComparePoint[n].get_point_count() - 1);
            MPoint pt2 = m_ComparePoint[n + 1].get_point_value(0);
            int nDist = CadMath::ndist(pt1.toPoint(), pt2.toPoint());
            if (nDist < 100) {
                m_ComparePoint[n + 1].remove_point_at(0);
            }
        }
    }
    int nGlueLen = m_ComparePoint.count();
    for (int i = 0; i < nGlueLen; i++) {
        pGluePointList.append(&(m_ComparePoint[i]));
    }
    *npTotalPoint += nGluePointLen;
    return nRes;
}

int ElementPolyline::CalEquidisPara(double dMinPtLen, double dMaxPtLen, int* pnPrecision, int nSumLen, double tdPspPointLen, double* pdNewDist, int* pnErr)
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

double ElementPolyline::CalEquidisPtCoor(int nPtIndex, int nClose, double dNewPsplen, int* pnPrecision, MPoint pt1, MPoint pt2, double nResidue)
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
                    int nGlueCount = m_ComparePoint[nPtIndex].get_point_count();
                    if (nGlueCount != 0) {
                        int prePtx = m_ComparePoint[nPtIndex].get_point_value(nGlueCount - 1).x();
                        int prePty = m_ComparePoint[nPtIndex].get_point_value(nGlueCount - 1).y();
                        if (prePtx != nPtx || prePty != nPty) {
                            m_ComparePoint[nPtIndex].append_point(pt);
                        }
                    }
                    else {
                        m_ComparePoint[nPtIndex].append_point(pt);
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
                int nGlueCount = m_ComparePoint[nPtIndex].get_point_count();
                if (nGlueCount != 0) {
                    int prePtx = m_ComparePoint[nPtIndex].get_point_value(nGlueCount - 1).x();
                    int prePty = m_ComparePoint[nPtIndex].get_point_value(nGlueCount - 1).y();
                    if (prePtx != nPtx || prePty != nPty) {
                        m_ComparePoint[nPtIndex].append_point(pt1);
                    }
                }
                else {
                    m_ComparePoint[nPtIndex].append_point(pt1);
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
            int nGlueCount = m_ComparePoint[nPtIndex].get_point_count();
            if (nGlueCount != 0) {
                int prePtx = m_ComparePoint[nPtIndex].get_point_value(nGlueCount - 1).x();
                int prePty = m_ComparePoint[nPtIndex].get_point_value(nGlueCount - 1).y();
                if (prePtx != nPtx || prePty != nPty) {
                    m_ComparePoint[nPtIndex].append_point(pt2);
                }
            }
            else {
                m_ComparePoint[nPtIndex].append_point(pt2);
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
            int nGlueCount = m_ComparePoint[nPtIndex].get_point_count();
            if (nGlueCount != 0) {
                int prePtx = m_ComparePoint[nPtIndex].get_point_value(nGlueCount - 1).x();
                int prePty = m_ComparePoint[nPtIndex].get_point_value(nGlueCount - 1).y();
                if (prePtx != nPtx || prePty != nPty) {
                    m_ComparePoint[nPtIndex].append_point(pt);
                }
            }
            else {
                m_ComparePoint[nPtIndex].append_point(pt);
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
                        int nGlueCount = m_ComparePoint[nPtIndex].get_point_count();
                        if (nGlueCount != 0) {
                            int prePtx = m_ComparePoint[nPtIndex].get_point_value(nGlueCount - 1).x();
                            int prePty = m_ComparePoint[nPtIndex].get_point_value(nGlueCount - 1).y();
                            if (prePtx != nPtx || prePty != nPty) {
                                m_ComparePoint[nPtIndex].append_point(pt);
                            }
                        }
                        else {
                            m_ComparePoint[nPtIndex].append_point(pt);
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


bool ElementPolyline::IsClose(double dErr)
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

bool ElementPolyline::isRectValid()
{
    if (!m_elementRect.has_value())
    {
        return false;
    }

    auto rect = CalcRect();
    return rect.isValid();
}

int ElementPolyline::getDirty() const
{
    return m_bDirty;
}

void ElementPolyline::setDirty(bool dirty)
{
    m_bDirty = dirty;
}

void ElementPolyline::SetSelected(bool bSel)
{
    m_bSelected = bSel;
    if(bSel==false){
        m_listPressPtIndex.clear();
    }
}

unsigned int ElementPolyline::setPointStartIndex(unsigned int nPointStartIndex)
{
    int nCount = m_basePointList.count();
    m_nPointStartIndex = nPointStartIndex+1;
    m_nPointEndIndex = nPointStartIndex+nCount-1;
    return m_nPointEndIndex;
}

unsigned int ElementPolyline::getPointStartIndex()
{
    return m_nPointStartIndex;
}

unsigned int ElementPolyline::getPointEndIndex()
{
    return m_nPointEndIndex;
}

int ElementPolyline::GetPtListCount() const
{
    int nCount = 0;
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    nCount = m_basePointList.count();
    //_mutex.unlock();
    return nCount;
}

QVector<MPoint> ElementPolyline::GetPts()
{
    QMutexLocker lock(&this->_mutex);
    return m_basePointList;
}

MPoint ElementPolyline::GetPtListNode(int tIndex) const
{
    MPoint pt;
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    if (tIndex < m_basePointList.size())
    {
        pt = m_basePointList[tIndex];
    }
    //_mutex.unlock();

    return pt;
}

void ElementPolyline::SetPtListNode(int tIndex, MPoint pt)
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    m_basePointList[tIndex] = pt;
    //_mutex.unlock();
}

void ElementPolyline::insertListNode(int tIndex, MPoint pt)
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    m_basePointList.insert(tIndex, pt);
    //_mutex.unlock();
}

void ElementPolyline::PushBackListNode(MPoint pt)
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    m_basePointList.push_back(pt);
    //_mutex.unlock();
}

void ElementPolyline::PopBackListNode()
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    m_basePointList.pop_back();
    //_mutex.unlock();
}

void ElementPolyline::ClearPointList()
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    m_basePointList.clear();
    //_mutex.unlock();
}

MPoint* ElementPolyline::GetPtListBegin()
{
    MPoint* pt;
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    pt = m_basePointList.begin();
    //_mutex.unlock();

    return pt;
}

MPoint* ElementPolyline::GetPtListEnd()
{
    MPoint* pt;
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    pt = m_basePointList.end();
    //_mutex.unlock();

    return pt;
}

MPoint ElementPolyline::GetPtListFirst() const
{
    MPoint pt;
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    pt = m_basePointList.first();
    //_mutex.unlock();

    return pt;
}

MPoint ElementPolyline::GetPtListLast() const
{
    MPoint pt;
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    pt = m_basePointList.last();
   //_mutex.unlock();

    return pt;
}

void ElementPolyline::SetPtList(QVector<MPoint>& pts)
{
    QMutexLocker locker(&_mutex);//lxz
    //_mutex.lock();
    m_basePointList = pts;
    //_mutex.unlock();
}

void ElementPolyline::SetDrawRectX(int nValue)
{
    m_drawRect_x = nValue;
}
void ElementPolyline::SetDrawRectY(int nValue)
{
    m_drawRect_y = nValue;
}

void ElementPolyline::SetDrawRectW(int nValue)
{
    m_drawRect_w = nValue;
}

void ElementPolyline::SetDrawRectH(int nValue)
{
    m_drawRect_h = nValue;
}

int ElementPolyline::GetDrawRectX(){
    return m_drawRect_x;
}
int ElementPolyline::GetDrawRectY(){
    return m_drawRect_y;
}
int ElementPolyline::GetDrawRectW(){
    return m_drawRect_w;
}
int ElementPolyline::GetDrawRectH(){
    return m_drawRect_h;
}


/**
 * @brief ElementPolyline::_get_flex_point 根据两个点，获得其延长之后的第三点，属于内部私有小算法
 * @param begin   起始点
 * @param end     终点
 * @param length  长度（单位微米，整形）
 * @return        延长后的点的坐标
 */
MPoint ElementPolyline::_get_flex_point(MPoint& begin, MPoint& end, int length)
{
    double x_len = end.x() - begin.x();
    double y_len = end.y() - begin.y();
    double hypotenuse = sqrt(x_len * x_len + y_len * y_len); //勾股定理，计算斜边长度

    int point_x = int((length / hypotenuse) * x_len) + end.x();
    int point_y = int((length / hypotenuse) * y_len) + end.y();

    return MPoint(point_x, point_y);
}

/**
 * @brief ElementPolyline::_fine_cross_point 查找鼠标点击点在曲线上的位置 并自动分割曲线
 * @param rcSel 鼠标点击方框范围
 * @param resultPt 返回曲线上的点
 * @return 返回值1.表示有点击到该点 0.表示没有点击到曲线
 */
int ElementPolyline::_fine_cross_point(CRectEx& rcSel, MPoint& resultPt)
{
    int bCross = 0;

    QList<CLineEx> m_LineList;
    QPoint pt1, pt2, pt3, pt4;
    pt1 = QPoint(rcSel.Xmin, rcSel.Ymin);
    pt2 = QPoint(rcSel.Xmin, rcSel.Ymax);
    pt3 = QPoint(rcSel.Xmax, rcSel.Ymax);
    pt4 = QPoint(rcSel.Xmax, rcSel.Ymin);
    CLineEx line = CLineEx(pt1, pt2);
    m_LineList.append(line);
    line = CLineEx(pt2, pt3);
    m_LineList.append(line);
    line = CLineEx(pt4, pt1);
    m_LineList.append(line);
    line = CLineEx(pt3, pt4);			//从右往左框，这条边基本是不可能的，所以放最后
    m_LineList.append(line);

    QList<CLineEx> t_BaseLineList;
    MPoint stratPt = m_basePointList.at(0);
    MPoint endPt = m_basePointList.at(m_basePointList.count() - 1);
    int nLen = m_basePointList.size();
    for (int i = 1; i < nLen; i++)
    {
        CLineEx tmpline(m_basePointList[i - 1].toPoint(), m_basePointList[i].toPoint());
        t_BaseLineList.append(tmpline);
    }

    QList<QPoint> ptArr;
    foreach(auto tline, m_LineList) {//鼠标点击的方框范围
        int nIndex = 0;
        foreach(auto secondline, t_BaseLineList) {//曲线节点组成的小线段组合
            if (CadMath::IsACross(tline, secondline)) {
                //线段有相交则求交点
                ptArr.append(CadMath::GetCross(tline, secondline));
                if (ptArr.size() == 2)
                {
                    //方框与曲线两个交点的中点作为新增加的节点
                    CRectEx tmpRc(ptArr[0], ptArr[1]);
                    tmpRc.NormalizeRect();
                    resultPt = toMPoint(tmpRc.CenterPoint());
                    //第nIndex个节点插入该点，所有节点往后移动
                    m_basePointList.insert(nIndex + 1, resultPt);

                    if (true) {//把当前点设置为起点
                        m_TmpPointList.append(resultPt);
                        while (m_basePointList.count() > nIndex + 2) {
                            m_TmpPointList.append(m_basePointList[nIndex + 2]);
                            m_basePointList.removeAt(nIndex + 2);
                        }
                    }
                    m_nTmpListLen = m_TmpPointList.count();//记录临时链表长度
                    bCross = 1;
                    t_BaseLineList.clear();
                    return bCross;
                }
            }
            nIndex++;
        }
    }
    t_BaseLineList.clear();

    return bCross;
}
