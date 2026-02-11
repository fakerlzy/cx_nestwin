#include "DataBasic/ElementSpline.h"

#include "DataBasic/global.h"
#include "DataBasic/ElementPolyline.h"
#include <SPLineSrc/tinysplinecxx.h>
#include <DataBasic/CadMath.h>
#include <SPLineSrc/CBSpline_1.h>

#include <qdatetime.h>

using namespace std;

ElementSpline::ElementSpline() {
    state = 0;
    m_ElementType = ELEMENT_SPLINE;
    m_bCurveNode = false;
}

ElementSpline::~ElementSpline() {
    DeleteElement();
}

void ElementSpline::DeleteElement()
{
    m_MouseClkList.clear();//存放 鼠标点击坐标
    m_BasePointList.clear();
    m_controlNodes.clear();
    m_TempMouseClkList.clear();//存放临时鼠标节点
    m_TempCurveSegmentNodes.clear();
    ElementBase::DeleteElement();
}

void ElementSpline::WriteDataFile(QDataStream& dFile)
{
    int nLen = m_BasePointList.size();
    ElementBase::WriteDataFile(dFile);

    if (g_nWriteVersion >= 1) {
        dFile << nLen;
        for (int i = 0; i < nLen; i++) {
            m_BasePointList[i].WriteDataFile(dFile);
        }

        nLen = m_MouseClkList.size();
        dFile << nLen;
        for (int i = 0; i < nLen; i++) {
            m_MouseClkList[i].WriteDataFile(dFile);
        }

        nLen = m_controlNodes.size();
        dFile << nLen;
        for (int i = 0; i < nLen; i++) {
            m_controlNodes[i].WriteDataFile(dFile);
        }
    }
}

void ElementSpline::ReadDataFile(QDataStream& dFile)
{
    int nLen = 0;
    ElementBase::ReadDataFile(dFile);

    if (g_nReadVersion >= 1) {
        dFile >> nLen;
        for (int i = 0; i < nLen; i++) {
            MPoint pt;
            pt.ReadDataFile(dFile);
            m_BasePointList.append(pt);
        }

        dFile >> nLen;
        for (int i = 0; i < nLen; i++) {
            MPoint pt;
            pt.ReadDataFile(dFile);
            m_MouseClkList.append(pt);
        }
        dFile >> nLen;
        for (int i = 0; i < nLen; i++) {
            MPoint pt;
            pt.ReadDataFile(dFile);
            m_controlNodes.append(pt);
        }
    }

    return;
}

void ElementSpline::Draw(QPainter* painter, CadPaintPara* pPara)
{
    QMutexLocker locker(&_spline_mutex);//lxz
    //_spline_mutex.lock();
    paint_para = pPara;
    //[1]绘制对应的折线
    QVector<QPoint> tmpList;
    int nLen = m_BasePointList.count();
    tmpList.resize(nLen);
    for (int i = 0; i < nLen; i++) {
        tmpList[i] = m_BasePointList[i].toPoint();
    }
    painter->drawPolyline(tmpList.data(), nLen);
    tmpList.clear();
    if (g_sShowNode || m_bFinished == false) {
        //[2]绘制线上的点
        int    rect_width = painter->pen().width() * 2;
        int nLen = m_MouseClkList.size();
        for (int i = 0; i < nLen; i++) {
            MPoint point = m_MouseClkList[i];
            painter->drawRect(PointToRect(point.toPoint(), rect_width));
        }
        if (m_MouseClkList.size() < 4)
        {
            int nLen = m_MouseClkList.count();
            tmpList.resize(nLen);
            for (int i = 0; i < nLen; i++) {
                tmpList[i] = m_MouseClkList[i].toPoint();
            }
            painter->drawPolyline(tmpList.data(), nLen);
            tmpList.clear();
        }

        //[3]绘制控制点
        rect_width = painter->pen().width() * 2;
        QColor rect_color = QColor("#ff00ff");
        foreach(auto point, m_controlNodes) {
            painter->fillRect(PointToRect(point.toPoint(), rect_width), rect_color);
        }
    }

    if (ElementBase::GetEnableEditPoint() == 1) {
        int nSelPtLen = m_listHoverPtIndex.count();

        int nLen = m_MouseClkList.count();
        for (int i = 0; i < nLen; i++) {
            int    rect_width;

            for (int j = 0; j < nSelPtLen; j++) {
                if (i == m_listHoverPtIndex[j]) {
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
                    painter->fillRect(PointToRect(m_MouseClkList[i].toPoint(), rect_width), brush);
                    brush.setColor(QColor("#00000000"));
                    painter->setBrush(brush);
                }
            }
            rect_width = painter->pen().width() * 4;
            painter->drawRect(PointToRect(m_MouseClkList[i].toPoint(), rect_width));
        }
    }

    ElementBase::DrawBase(painter, pPara);
    //_spline_mutex.unlock();
    return;
}

void ElementSpline::DrawTemplate(QPainter* painter, CadPaintPara* pPara)
{
}

void ElementSpline::DrawFirstPoint(QPainter* painter)
{
    QColor rect_color = painter->pen().color();     //让 painter 用新的画笔来绘制
    int    rect_width = painter->pen().width() * 3;
    if (m_MouseClkList.count() == 0) {
        return;
    }
    QPainterPath path;
    MPoint ptStart = m_MouseClkList[0];
    path.addEllipse(ElementBase::PointToRect(ptStart.toPoint(), rect_width));
    QBrush brush = paint_para->m_brush;
    brush.setStyle(Qt::SolidPattern);
    brush.setColor(g_clrStartPoint);
    painter->setBrush(brush);
    painter->drawPath(path);

    brush.setColor(QColor("#00000000"));
    painter->setBrush(brush);

    return;
}

void ElementSpline::DrawNumber(QPainter* painter, QString str, CadPaintPara* pPara)
{
    if (m_MouseClkList.size() > 0) {
        QPoint pos = pPara->m_transform.map(m_MouseClkList[0].toPoint());
        pos.setY(pos.y() - 5);
        pos.setX(pos.x() - 10);
        //MPoint pos = m_BasePointList[0];
        painter->save();        //缓存之前的缩放与平移效果
        painter->resetMatrix(); //将当前的缩放平移矩阵恢复为单位矩阵（可以理解为从微米坐标变成了都是像素坐标）
        painter->drawText(pos, str); //绘制字体
        painter->restore();     //重新使用之前的坐标系，即切换为微米坐标系
    }

    return;
}

void ElementSpline::DrawNumber_sort(QPainter* painter, QString str, CadPaintPara* pPara)
{
    if (m_MouseClkList.size() > 0) {
        QPoint pos = pPara->m_transform.map(m_MouseClkList[0].toPoint());
        pos.setY(pos.y() - 5);
        pos.setX(pos.x() - 10);
        //MPoint pos = m_BasePointList[0];
        painter->save();        //缓存之前的缩放与平移效果
        painter->resetMatrix(); //将当前的缩放平移矩阵恢复为单位矩阵（可以理解为从微米坐标变成了都是像素坐标）
        painter->drawText(pos, str); //绘制字体
        painter->restore();     //重新使用之前的坐标系，即切换为微米坐标系
    }
}

void ElementSpline::DrawArrow(QPainter* painter, QColor color, CadPaintPara* pPara)
{
    int nLen = m_BasePointList.size();
    for (int i = 1; i < nLen - 10; i += 10)
    {
        CLineEx m_Line(m_BasePointList[i - 1].toPoint(), m_BasePointList[i].toPoint());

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
}

void ElementSpline::DrawSmallImage(QImage& tImage)
{
}

void ElementSpline::HighLightElement(bool bHighLight, int iNodexIndex, MPoint ptCatch)
{
    ElementBase::HighLightElement(bHighLight, iNodexIndex, ptCatch);
}

//移动绘制
void ElementSpline::DrawMove(QPainter* painter, int offsetx, int offsety)
{
    if (offsetx == 0 && offsety == 0)
    {
        return;
    }

    QVector<QPoint> tVector;
    int nLen = m_BasePointList.size();
    tVector.resize(nLen);
    for (int i = 0; i < nLen; i++) {
        tVector[i] = QPoint(m_BasePointList.at(i).x() + offsetx, m_BasePointList.at(i).y() + offsety);
    }
    painter->drawPolyline(tVector.data(), nLen);
    tVector.clear();

    int    rect_width = painter->pen().width() * 2;
    QColor rect_color = painter->pen().color();     //让 painter 用新的画笔来绘制
    nLen = m_MouseClkList.size();
    tVector.resize(nLen);
    for (int i = 0; i < nLen; i++) {
        tVector[i] = QPoint(m_MouseClkList.at(i).x() + offsetx, m_MouseClkList.at(i).y() + offsety);
        painter->fillRect(PointToRect(tVector[i], rect_width), rect_color);
    }
    tVector.clear();

    rect_width = painter->pen().width() * 4;
    rect_color = QColor("#ff00ff");
    nLen = m_controlNodes.size();
    tVector.resize(nLen);
    for (int i = 0; i < nLen; i++) {
        tVector[i] = QPoint(m_controlNodes.at(i).x() + offsetx, m_controlNodes.at(i).y() + offsety);
        painter->fillRect(PointToRect(tVector[i], rect_width), rect_color);
    }
    tVector.clear();
}

//旋转绘制
void ElementSpline::DrawRotate(QPainter* painter, int cx, int cy, double angle, bool ccw)
{
    if (abs(angle) < 1e-6)
    {
        return;
    }

    QVector<QPoint> tVector;
    int nLen = m_BasePointList.size();
    tVector.resize(nLen);
    double rx1, ry1, rx0, ry0, dcx, dcy;
    dcx = cx / DATA_UNIT;
    dcy = cy / DATA_UNIT;
    for (int i = 0; i < nLen; i++) {
        rx0 = m_BasePointList.at(i).x() / DATA_UNIT;
        ry0 = m_BasePointList.at(i).y() / DATA_UNIT;
        rx1 = (rx0 - dcx) * cos(angle) - (ry0 - dcy) * sin(angle) + dcx;
        ry1 = (rx0 - dcx) * sin(angle) + (ry0 - dcy) * cos(angle) + dcy;
        rx1 *= DATA_UNIT;
        ry1 *= DATA_UNIT;
        tVector[i] = QPoint(int(rx1), int(ry1));
    }
    painter->drawPolyline(tVector.data(), nLen);
    tVector.clear();

    int    rect_width = painter->pen().width() * 2;
    QColor rect_color = painter->pen().color();     //让 painter 用新的画笔来绘制
    nLen = m_MouseClkList.size();
    tVector.resize(nLen);
    dcx = cx / DATA_UNIT;
    dcy = cy / DATA_UNIT;
    for (int i = 0; i < nLen; i++) {
        rx0 = m_MouseClkList.at(i).x() / DATA_UNIT;
        ry0 = m_MouseClkList.at(i).y() / DATA_UNIT;
        rx1 = (rx0 - dcx) * cos(angle) - (ry0 - dcy) * sin(angle) + dcx;
        ry1 = (rx0 - dcx) * sin(angle) + (ry0 - dcy) * cos(angle) + dcy;
        rx1 *= DATA_UNIT;
        ry1 *= DATA_UNIT;
        tVector[i] = QPoint(int(rx1), int(ry1));
        painter->fillRect(PointToRect(tVector[i], rect_width), rect_color);
    }
    tVector.clear();

    rect_width = painter->pen().width() * 4;
    rect_color = QColor("#ff00ff");
    nLen = m_controlNodes.size();
    tVector.resize(nLen);
    dcx = cx / DATA_UNIT;
    dcy = cy / DATA_UNIT;
    for (int i = 0; i < nLen; i++) {
        rx0 = m_controlNodes.at(i).x() / DATA_UNIT;
        ry0 = m_controlNodes.at(i).y() / DATA_UNIT;
        rx1 = (rx0 - dcx) * cos(angle) - (ry0 - dcy) * sin(angle) + dcx;
        ry1 = (rx0 - dcx) * sin(angle) + (ry0 - dcy) * cos(angle) + dcy;
        rx1 *= DATA_UNIT;
        ry1 *= DATA_UNIT;
        tVector[i] = QPoint(int(rx1), int(ry1));
        painter->fillRect(PointToRect(tVector[i], rect_width), rect_color);
    }
    tVector.clear();

    return;
}

//缩放绘制
void ElementSpline::DrawDrag(QPainter* painter, double ratiox, double ratioy, int cx, int cy)
{
    double tol = 1e-6;
    if (abs(ratiox - 1.0) < tol && abs(ratioy - 1.0) < tol)
    {
        return;
    }

    QVector<QPoint> tVector;
    int nLen = m_BasePointList.size();
    tVector.resize(nLen);
    for (int i = 0; i < nLen; i++) {
        MPoint pt1 = m_BasePointList.at(i);
        int tx = int((pt1.x() - cx) * ratiox + cx);
        int ty = int((pt1.y() - cy) * ratioy + cy);

        tVector[i] = QPoint(tx, ty);
    }
    painter->drawPolyline(tVector.data(), nLen);
    tVector.clear();

    int    rect_width = painter->pen().width() * 2;
    QColor rect_color = painter->pen().color();     //让 painter 用新的画笔来绘制
    nLen = m_MouseClkList.size();
    tVector.resize(nLen);
    for (int i = 0; i < nLen; i++) {
        MPoint pt1 = m_MouseClkList.at(i);
        int tx = int((pt1.x() - cx) * ratiox + cx);
        int ty = int((pt1.y() - cy) * ratioy + cy);

        tVector[i] = QPoint(tx, ty);
        painter->fillRect(PointToRect(tVector[i], rect_width), rect_color);
    }
    tVector.clear();

    rect_width = painter->pen().width() * 4;
    rect_color = QColor("#ff00ff");
    nLen = m_controlNodes.size();
    tVector.resize(nLen);
    for (int i = 0; i < nLen; i++) {
        MPoint pt1 = m_controlNodes.at(i);
        int tx = int((pt1.x() - cx) * ratiox + cx);
        int ty = int((pt1.y() - cy) * ratioy + cy);

        tVector[i] = QPoint(tx, ty);
        painter->fillRect(PointToRect(tVector[i], rect_width), rect_color);
    }
    tVector.clear();

    return;
}

void ElementSpline::DrawGluePoint(QPainter* painter, CadPaintPara* pPara)
{
    if (g_sShowEquidisPoint == 1) {
        int nLen = m_ComparePoint.count();
        for (int i = 0; i < nLen; i++) {
            QColor rect_color = painter->pen().color();     //让 painter 用新的画笔来绘制
            int    rect_width = painter->pen().width() * 1;
            painter->drawEllipse(ElementBase::PointToRect(m_ComparePoint[i].get_point_value(0).toPoint(), rect_width));

            //            if (m_GluePoint[i].m_nPtType != 0) {
            //                    int nRes = 0;
            //                    foreach(auto nCompare, m_CurRunLayerList) {
            //                        if (nCompare == m_nLayer) {
            //                            nRes = 1;
            //                        }
            //                    }
            //                    if (nRes == 1) {
            //                        if (m_nCalCompareIndex <= m_nCurRunGluePointIndex) {
            //                            //绘制实心圆圈
            //                            painter->drawEllipse(ElementBase::PointToRect(m_GluePoint[i].m_Point, rect_width));
            //                            //                            painter->drawEllipse(ElementBase::PointToRect(m_GluePoint[i].m_Point, rect_width/2));
            //                        }
            //                        else {
            //                            //                            painter->drawEllipse(ElementBase::PointToRect(m_GluePoint[i].m_Point, rect_width));
            //                        }
            //                        m_nCalCompareIndex++;
            //                    }
            //            }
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
CRectEx ElementSpline::CalcRect(int nType)
{
    if (m_elementRect.has_value())
    {
        return m_elementRect.value();
    }

    CRectEx rect;

    //遍历所有节点
    if (m_BasePointList.size() == 0)
        return rect;

    rect.Xmin = rect.Xmax = m_BasePointList.at(0).x();
    rect.Ymin = rect.Ymax = m_BasePointList.at(0).y();

    foreach(auto pt2, m_BasePointList) {
        rect.Xmin = qMin(rect.Xmin, pt2.x());
        rect.Xmax = qMax(rect.Xmax, pt2.x());
        rect.Ymin = qMin(rect.Ymin, pt2.y());
        rect.Ymax = qMax(rect.Ymax, pt2.y());
    }

    m_elementRect = rect;
    auto baseRect = ElementBase::CalcRect(nType);
    if (baseRect.isValid())
    {
        rect = rect.UnionRect(rect, baseRect);
    }

    m_elementRect = rect;
    return rect;
}

void ElementSpline::SetDrawPen(QString strPen, short nLayer)
{
    m_cLayer = nLayer;
    m_crColor = QColor(strPen);
}

//判断方框是否在曲线内部
bool ElementSpline::IsIncludeRect(CRectEx& tRect)
{
    bool bRes = false;

    return bRes;
}

//判断点是否再闭合曲线内
bool ElementSpline::IsPtInCurve(MPoint point)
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
int ElementSpline::IsPtOnCurve(MPoint point, MPoint& ppt)
{
    int nRes = -1;

    return nRes;
}//随机取一个节点

MPoint ElementSpline::GetRandPoint()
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
bool ElementSpline::IsRectSelDrawNode(CRectEx rcSel, int& nPtIndex)
{
    //判断点是否在方框内
    bool bRes = false;
    m_bCurveNode = bRes;
    int nLen = m_MouseClkList.size();
    m_listHoverPtIndex.clear();
    for (int i = 0; i < nLen; i++) {
        bRes = rcSel.PtInRect(m_MouseClkList[i].toPoint());
        if (bRes) {
            nPtIndex = i;
            m_bCurveNode = bRes;
            m_ptMouseCurveNode = m_MouseClkList[i];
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
 * @brief ElementSpline::GetLength
 * @return
 */
unsigned int ElementSpline::GetLength()
{
    unsigned int nLength = 0;
    int nLen = m_BasePointList.count();
    for (int i = 1; i < nLen; i++) {
        nLength += CadMath::ndist(m_BasePointList[i - 1].toPoint(), m_BasePointList[i].toPoint());
    }
    return nLength;
}

//变换(平移、旋转、缩放、镜向)
void ElementSpline::TransMove(int offsetx, int offsety)
{
    if (offsetx == 0 && offsety == 0)
    {
        return;
    }

    int nLen = m_BasePointList.size();
    for (int i = 0; i < nLen; i++) {
        m_BasePointList[i] = MPoint(m_BasePointList.at(i).x() + offsetx, m_BasePointList.at(i).y() + offsety);
    }

    nLen = m_MouseClkList.size();
    for (int i = 0; i < nLen; i++) {
        m_MouseClkList[i] = MPoint(m_MouseClkList.at(i).x() + offsetx, m_MouseClkList.at(i).y() + offsety);
    }

    nLen = m_controlNodes.size();
    for (int i = 0; i < nLen; i++) {
        m_controlNodes[i] = MPoint(m_controlNodes.at(i).x() + offsetx, m_controlNodes.at(i).y() + offsety);
    }

    m_elementRect.reset();
    CalcRect();
}

void ElementSpline::TransDrag(double ratiox, double ratioy, int x, int y)
{
    double tol = 1e-6;
    if (abs(ratiox - 1.0) < tol && abs(ratioy - 1.0) < tol)
    {
        return;
    }

    int nLen = m_BasePointList.size();
    for (int i = 0; i < nLen; i++) {
        MPoint pt1 = m_BasePointList.at(i);
        int tx = int((pt1.x() - x) * ratiox + x);
        int ty = int((pt1.y() - y) * ratioy + y);
        m_BasePointList[i] = MPoint(tx, ty);
    }

    nLen = m_MouseClkList.size();
    for (int i = 0; i < nLen; i++) {
        MPoint pt1 = m_MouseClkList.at(i);
        int tx = int((pt1.x() - x) * ratiox + x);
        int ty = int((pt1.y() - y) * ratioy + y);
        m_MouseClkList[i] = MPoint(tx, ty);
    }

    nLen = m_controlNodes.size();
    for (int i = 0; i < nLen; i++) {
        MPoint pt1 = m_controlNodes.at(i);
        int tx = int((pt1.x() - x) * ratiox + x);
        int ty = int((pt1.y() - y) * ratioy + y);
        m_controlNodes[i] = MPoint(tx, ty);
    }

    m_elementRect.reset();
    CalcRect();

    return;
}

void ElementSpline::TransRotate(int cx, int cy, double angle, bool ccw)
{
    double tol = 1e-6;
    if (abs(angle) < tol)
    {
        return;
    }

    int nLen = m_BasePointList.size();
    double rx1, ry1, rx0, ry0, dcx, dcy;
    dcx = cx / DATA_UNIT;
    dcy = cy / DATA_UNIT;
    for (int i = 0; i < nLen; i++) {
        rx0 = double(m_BasePointList.at(i).x()) / DATA_UNIT;
        ry0 = double(m_BasePointList.at(i).y()) / DATA_UNIT;
        rx1 = (rx0 - dcx) * cos(angle) - (ry0 - dcy) * sin(angle) + dcx;
        ry1 = (rx0 - dcx) * sin(angle) + (ry0 - dcy) * cos(angle) + dcy;
        rx1 *= DATA_UNIT;
        ry1 *= DATA_UNIT;
        rx1 += 0.5;
        ry1 += 0.5;
        m_BasePointList[i] = MPoint(int(rx1), int(ry1));
    }

    nLen = m_MouseClkList.size();
    dcx = cx / DATA_UNIT;
    dcy = cy / DATA_UNIT;
    for (int i = 0; i < nLen; i++) {
        rx0 = double(m_MouseClkList.at(i).x()) / DATA_UNIT;
        ry0 = double(m_MouseClkList.at(i).y()) / DATA_UNIT;
        rx1 = (rx0 - dcx) * cos(angle) - (ry0 - dcy) * sin(angle) + dcx;
        ry1 = (rx0 - dcx) * sin(angle) + (ry0 - dcy) * cos(angle) + dcy;
        rx1 *= DATA_UNIT;
        ry1 *= DATA_UNIT;
        rx1 += 0.5;
        ry1 += 0.5;
        m_MouseClkList[i] = MPoint(int(rx1), int(ry1));
    }

    nLen = m_controlNodes.size();
    dcx = cx / DATA_UNIT;
    dcy = cy / DATA_UNIT;
    for (int i = 0; i < nLen; i++) {
        rx0 = double(m_controlNodes.at(i).x()) / DATA_UNIT;
        ry0 = double(m_controlNodes.at(i).y()) / DATA_UNIT;
        rx1 = (rx0 - dcx) * cos(angle) - (ry0 - dcy) * sin(angle) + dcx;
        ry1 = (rx0 - dcx) * sin(angle) + (ry0 - dcy) * cos(angle) + dcy;
        rx1 *= DATA_UNIT;
        ry1 *= DATA_UNIT;
        rx1 += 0.5;
        ry1 += 0.5;
        m_controlNodes[i] = MPoint(int(rx1), int(ry1));
    }

    m_elementRect.reset();
    CalcRect();

    return;
}

void ElementSpline::TransDir()
{
    QVector<MPoint> tVec;
    int nLen = m_BasePointList.size();
    tVec.resize(nLen);
    for (int i = nLen - 1; i >= 0; i--) {
        tVec[nLen - 1 - i] = m_BasePointList[i];
    }
    for (int i = 0; i < nLen; i++) {
        m_BasePointList[i] = tVec[i];
    }
    tVec.clear();

    nLen = m_MouseClkList.size();
    tVec.resize(nLen);
    for (int i = nLen - 1; i >= 0; i--) {
        tVec[nLen - 1 - i] = m_MouseClkList[i];
    }
    for (int i = 0; i < nLen; i++) {
        m_MouseClkList[i] = tVec[i];
    }
    tVec.clear();

    nLen = m_controlNodes.size();
    tVec.resize(nLen);
    for (int i = nLen - 1; i >= 0; i--) {
        tVec[nLen - 1 - i] = m_controlNodes[i];
    }
    for (int i = 0; i < nLen; i++) {
        m_controlNodes[i] = tVec[i];
    }
    tVec.clear();
}

void ElementSpline::create_spline_pt()
{
}

int ElementSpline::mousePressEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList)
{
    // 创建起始点
    if (event->buttons() == Qt::LeftButton) {
        QMutexLocker locker(&_spline_mutex);//lxz
        //_spline_mutex.lock();
        if (m_bCurveNode == false || m_MouseClkList.size() == 0) {
            //            MPoint point = paint_para->m_transform.inverted().map(event->pos());
            m_MouseClkList.append(ptLogic);
        }
        else {
            if (m_ptMouseCurveNode != m_MouseClkList.last())
                m_MouseClkList.append(m_ptMouseCurveNode);
        }

        if (m_MouseClkList.size() >= 4)
        {
            vector<Vector3d> vecFitVec3ds(m_MouseClkList.size());

            for (int v = 0; v < vecFitVec3ds.size(); v++)
            {
                vecFitVec3ds[v] = Vector3d(m_MouseClkList[v].x(), m_MouseClkList[v].y(), 0);
            }

            CBSpline_1 controlPoint = CBSpline_1::CubicInterpolate(vecFitVec3ds);

            m_controlNodes.clear();
            int n = (int)controlPoint.m_vecCVs.size();
            m_controlNodes.resize(n);

            QVector<MPoint> t_controlNodes(n);
            for (int v = 0; v < m_controlNodes.size(); v++)
            {
                m_controlNodes[v] = MPoint(controlPoint.m_vecCVs[v].x(), controlPoint.m_vecCVs[v].y());
                t_controlNodes[v] = MPoint(controlPoint.m_vecCVs[v].x(), controlPoint.m_vecCVs[v].y());
            }
            this->EvalNurbsCurve(t_controlNodes, controlPoint.m_vecKnots, m_BasePointList);
        }
       // _spline_mutex.unlock();
    }
    // 单击鼠标右键清空控制点
    else if (event->buttons() == Qt::RightButton) {
        this->m_bFinished = true;
    }

    return 0;
}

int ElementSpline::mouseMoveEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList)
{
    if (state == 1) {
        end_point = toMPoint(paint_para->m_transform.inverted().map(event->pos()));
    }
    else if (state == 2) {
        ctrl_point = toMPoint(paint_para->m_transform.inverted().map(event->pos()));
    }

    if (ElementBase::GetEnableEditPoint() == 1) {
        if (m_listPressPtIndex.count() != 0) {
            QPoint point = paint_para->m_transform.inverted().map(event->pos());
            int tIndex = 0;
            MoveEditPoint(tIndex, toMPoint(point));

            int nLen = m_MouseClkList.count();
            foreach(auto nIndex, m_listPressPtIndex) {
                if (nIndex == 0 || nIndex == nLen - 1) {
                    //表示移动的是最后一个节点
                    return 1;
                }
            }
        }
    }

    return 0;
}

int ElementSpline::mouseReleaseEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList)
{
    if (ElementBase::GetEnableEditPoint() == 1) {
        int nLen = m_MouseClkList.count();
        foreach(auto nIndex, m_listPressPtIndex) {
            if (nIndex == 0 || nIndex == nLen - 1) {
                //表示移动的是最后一个节点
                m_listPressPtIndex.clear();
                return 1;
            }
        }

        m_listPressPtIndex.clear();
    }
    else {
        if (state == 1) {
            state++;
        }
        else if (state == 2) {
            this->m_bFinished = true;
        }
    }

    return 0;
}

int ElementSpline::IsLineCrossCurve(CLineEx line)
{
    QList<CLineEx> t_BaseLineList;
    for (int i = 1; i < m_BasePointList.count(); i++)
    {
        CLineEx tmpline(m_BasePointList[i - 1].toPoint(), m_BasePointList[i].toPoint());
        t_BaseLineList.append(tmpline);
    }
    //    if(m_bIsClose==true)
    //        t_BaseLineList.append(CLineEx(endPt,stratPt));

    foreach(auto tline, t_BaseLineList) {
        if (CadMath::IsACross(line, tline)) {
            t_BaseLineList.clear();
            return 1;
        }
    }
    t_BaseLineList.clear();

    return -1;
}

int ElementSpline::CatchOnElement(CRectEx rt, QTransform screenTrans, MPoint* ptCross)
{
    int iPtIndex = -1;
    return iPtIndex;
}

MPoint ElementSpline::GetFirstPoint() const
{
    if (m_BasePointList.size() > 0)
    {
        return m_BasePointList.front();
    }

    return {};
}

MPoint ElementSpline::GetLastPoint() const
{
    if (m_BasePointList.size() > 0)
    {
        return m_BasePointList.last();
    }

    return {};
}

void ElementSpline::SetFirstPoint(MPoint pt)
{
}

void ElementSpline::SetLastPoint(MPoint pt)
{
}

double ElementSpline::GetCurveLen() const
{
    double sumLen = 0;

    int nLen = m_BasePointList.count();
    for (int i = 0; i < nLen - 1; i++) {
        sumLen += CadMath::ndist(m_BasePointList[i].toPoint(), m_BasePointList[i + 1].toPoint());
    }

    return sumLen;
}

int ElementSpline::GetCurvePulLen(double dPul) const
{
    return 0;
}

void ElementSpline::XMirror(int x) {
    int nLen = m_BasePointList.size();
    for (int i = 0; i < nLen; i++) {
        int tlen = m_BasePointList[i].x() - x;
        int tx = m_BasePointList[i].x() - 2 * tlen;
        m_BasePointList[i].setX(tx);
    }

    nLen = m_MouseClkList.size();
    for (int i = 0; i < nLen; i++) {
        int tlen = m_MouseClkList[i].x() - x;
        int tx = m_MouseClkList[i].x() - 2 * tlen;
        m_MouseClkList[i].setX(tx);
    }

    nLen = m_controlNodes.size();
    for (int i = 0; i < nLen; i++) {
        int tlen = m_controlNodes[i].x() - x;
        int tx = m_controlNodes[i].x() - 2 * tlen;
        m_controlNodes[i].setX(tx);
    }
}

void ElementSpline::YMirror(int y)
{
    int nLen = m_BasePointList.size();
    for (int i = 0; i < nLen; i++) {
        int tlen = m_BasePointList[i].y() - y;
        int ty = m_BasePointList[i].y() - 2 * tlen;
        m_BasePointList[i].setY(ty);
    }

    nLen = m_MouseClkList.size();
    for (int i = 0; i < nLen; i++) {
        int tlen = m_MouseClkList[i].y() - y;
        int ty = m_MouseClkList[i].y() - 2 * tlen;
        m_MouseClkList[i].setY(ty);
    }

    nLen = m_controlNodes.size();
    for (int i = 0; i < nLen; i++) {
        int tlen = m_controlNodes[i].y() - y;
        int ty = m_controlNodes[i].y() - 2 * tlen;
        m_controlNodes[i].setY(ty);
    }
}

void ElementSpline::XMirrorLayer(int x, unsigned char cLayer)
{
    if(m_cLayer!=cLayer){
        return;
    }
    int nLen = m_BasePointList.size();
    for (int i = 0; i < nLen; i++) {
        int tlen = m_BasePointList[i].x() - x;
        int tx = m_BasePointList[i].x() - 2 * tlen;
        m_BasePointList[i].setX(tx);
    }

    nLen = m_MouseClkList.size();
    for (int i = 0; i < nLen; i++) {
        int tlen = m_MouseClkList[i].x() - x;
        int tx = m_MouseClkList[i].x() - 2 * tlen;
        m_MouseClkList[i].setX(tx);
    }

    nLen = m_controlNodes.size();
    for (int i = 0; i < nLen; i++) {
        int tlen = m_controlNodes[i].x() - x;
        int tx = m_controlNodes[i].x() - 2 * tlen;
        m_controlNodes[i].setX(tx);
    }

}

void ElementSpline::YMirrorLayer(int y, unsigned char cLayer)
{
    if(m_cLayer!=cLayer){
        return;
    }
    int nLen = m_BasePointList.size();
    for (int i = 0; i < nLen; i++) {
        int tlen = m_BasePointList[i].y() - y;
        int ty = m_BasePointList[i].y() - 2 * tlen;
        m_BasePointList[i].setY(ty);
    }

    nLen = m_MouseClkList.size();
    for (int i = 0; i < nLen; i++) {
        int tlen = m_MouseClkList[i].y() - y;
        int ty = m_MouseClkList[i].y() - 2 * tlen;
        m_MouseClkList[i].setY(ty);
    }

    nLen = m_controlNodes.size();
    for (int i = 0; i < nLen; i++) {
        int tlen = m_controlNodes[i].y() - y;
        int ty = m_controlNodes[i].y() - 2 * tlen;
        m_controlNodes[i].setY(ty);
    }
}

ElementBase* ElementSpline::Clone(void)
{
    ElementSpline* pBase = new ElementSpline();
    int nLen = m_BasePointList.size();
    for (int i = 0; i < nLen; i++) {
        pBase->m_BasePointList.append(m_BasePointList[i]);
    }
    nLen = m_MouseClkList.size();
    for (int i = 0; i < nLen; i++) {
        pBase->m_MouseClkList.append(m_MouseClkList[i]);
    }
    nLen = m_controlNodes.size();
    for (int i = 0; i < nLen; i++) {
        pBase->m_controlNodes.append(m_controlNodes[i]);
    }

    pBase->cloneLeadIn(this);
    pBase->cloneLeadOut(this);

    return (ElementBase*)pBase;
}

int ElementSpline::GetAllPoint(QList<MPoint>& tPtList)
{
    int nLen = m_BasePointList.size();
    for (int i = 0; i < nLen; i++) {
        MPoint pt = m_BasePointList[i];
        if (m_cTechType != TECH_RING_CUT) {
            pt.SetEnableEquidis(1);
        }
        else {
            pt.SetEnableEquidis(0);
        }
        tPtList.append(pt);
    }
    return nLen;
}

int ElementSpline::GetCatchPoint(QList<MPoint>& tPtList)
{
    int nLen = m_MouseClkList.size();
    for (int i = 0; i < nLen; i++) {
        tPtList.append(m_MouseClkList[i]);
    }
    ElementBase::GetCatchPoint(tPtList);
    return  nLen;
}

int ElementSpline::GetAllFeedPoint(QList<MPoint>& tPtList, QList<int>& tFlagList)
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
            if (dis < 10 && i <= nLen - 1 /*&&tangle>30*/) {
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

int ElementSpline::GetAllFeedPoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList)
{
    int nSumDis = 0;
    int nGluePointSumDis = 0;
    int nLen = m_BasePointList.size();
    int nCount = 0;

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

    return  nCount;
}

int ElementSpline::GetAllGluePoint(QList<GluePoint>& tPtList)
{
    int nLen = m_ComparePoint.count();
    for (int i = 0; i < nLen; i++) {
        tPtList.append(m_ComparePoint[i]);
    }
    return nLen;
}

int ElementSpline::GetAllGluePoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList)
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

int ElementSpline::GetAllGluePoint_2(QList<GluePoint>& tPtList)
{
    int nLen = m_ComparePoint.count();
    for (int i = 0; i < nLen; i++) {
        tPtList.append(m_ComparePoint[i]);
    }
    return nLen;
}

void ElementSpline::CalSpeedLookAhead(double& tangle, double dis, double dis2, int& nSumDis, int& nRecordIndex, int& i, QList<int>& tFlagList)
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

void ElementSpline::CalDirChangeAhead(int nDirX, int nDirY, double dis, int i, int& nSumDis, int& nRecordIndex, QList<int>& tFlagList)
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
void ElementSpline::CalGluePoint(double tangle, double dis, int& nGluePointSumDis, QList<int>& tSumList)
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

void ElementSpline::EvalNurbsCurve(const QVector<MPoint> pointList, vector<double> vecKnots, QVector<MPoint>& resultList)
{
    // Use bezier curves, supported by pcbnew, to approximate the spline
    tinyspline_1::BSpline_1 dxfspline(pointList.size(),/* coord dim */ 2, 3);
    std::vector<double> ctrlp;
    for (int i = 0; i < pointList.size(); i++)
    {
        ctrlp.push_back(pointList[i].x());
        ctrlp.push_back(pointList[i].y());
    }
    dxfspline.setControlPoints(ctrlp);
    //Knots 必须要<=1.0000，Knots中每个值除以最大值
    //使用std  不能够 加const
    std::vector<double>::iterator itMax = std::max_element(vecKnots.begin(), vecKnots.end());
    std::vector<double>Knots111;
    for (int i = 0; i < vecKnots.size(); i++)
    {
        Knots111.push_back((vecKnots.at(i) * 1.00000) / (*itMax));
    }
    dxfspline.setKnots(Knots111);

    tinyspline_1::BSpline_1 beziers(dxfspline.toBeziers());

    //按照现有幅面  500细分足够使用
//    int PolyNum = 500;
    int PolyNum = pointList.size() * 20;

    resultList.resize(PolyNum + 1);

    for (int n = 0; n <= PolyNum; n++) //画拟合点
    {
        tinyspline_1::DeBoorNet deBoorNet = beziers.eval((n * 1.00000) / (PolyNum * 1.00000));
        std::vector<tinyspline_1::real> aaa;
        aaa = deBoorNet.result();
        resultList[n] = MPoint(aaa[0], aaa[1]);
    }

    return;
}

//生成临时节点
void ElementSpline::CreateTempSegmentNodes()
{
    vector<Vector3d> vecFitVec3ds(m_TempMouseClkList.count());
    if (vecFitVec3ds.size() < 4)
        return;

    for (unsigned int v = 0; v < vecFitVec3ds.size(); v++)
    {
        vecFitVec3ds[v] = Vector3d(m_TempMouseClkList[v].x(), m_TempMouseClkList[v].y(), 0);
    }

    CBSpline_1 controlPoint = CBSpline_1::CubicInterpolate(vecFitVec3ds);

    m_TempControlNodes.clear();
    int n = (int)controlPoint.m_vecCVs.size();
    m_TempControlNodes.resize(n);

    QVector<MPoint> t_controlNodes(n);
    for (int v = 0; v < m_TempControlNodes.size(); v++)
    {
        m_TempControlNodes[v] = MPoint(int(controlPoint.m_vecCVs[v].x()), controlPoint.m_vecCVs[v].y());
        t_controlNodes[v] = MPoint(int(controlPoint.m_vecCVs[v].x()), controlPoint.m_vecCVs[v].y());
    }

    this->EvalNurbsCurve(t_controlNodes, controlPoint.m_vecKnots, m_TempCurveSegmentNodes);

    return;
}

void ElementSpline::CreateSegmentNodes()
{
    vector<Vector3d> vecFitVec3ds(m_TempMouseClkList.count());

    for (unsigned int v = 0; v < vecFitVec3ds.size(); v++)
    {
        vecFitVec3ds[v] = Vector3d(m_TempMouseClkList[v].x(), m_TempMouseClkList[v].y(), 0);
    }

    CBSpline_1 controlPoint;
    controlPoint.generateKnots(vecFitVec3ds);

    m_TempControlNodes.clear();
    int n = (int)controlPoint.m_vecCVs.size();
    m_TempControlNodes.resize(n);

    QVector<MPoint> t_controlNodes(n);
    for (int v = 0; v < m_TempControlNodes.size(); v++)
    {
        m_TempControlNodes[v] = MPoint(int(controlPoint.m_vecCVs[v].x()), controlPoint.m_vecCVs[v].y());
        t_controlNodes[v] = MPoint(int(controlPoint.m_vecCVs[v].x()), controlPoint.m_vecCVs[v].y());
    }

    this->EvalNurbsCurve(t_controlNodes, controlPoint.m_vecKnots, m_BasePointList);

    m_controlNodes = t_controlNodes;

    return;
}

void ElementSpline::ShowEditPoint(int nWidth)
{
    if (nWidth == -1) {
        m_listHoverPtIndex.clear();
        m_listPressPtIndex.clear();
    }
    int nLen = m_listHoverPtIndex.count();
    if (nLen == 0) {
        m_cCurMouseHoverWidth = 0;
    }
    else {
        m_cCurMouseHoverWidth = nWidth;
    }
}

void ElementSpline::SelEditPoint()
{
    m_listPressPtIndex.clear();
    foreach(auto nIndex, m_listHoverPtIndex) {
        m_listPressPtIndex.append(nIndex);
    }
}

void ElementSpline::MoveEditPoint(int nPtIndex, MPoint ptNew)
{
    int   nLen = m_BasePointList.count();
    foreach(auto nIndex, m_listPressPtIndex) {
        if (nIndex >= nLen) {
            nIndex = nLen - 1;
        }
        m_MouseClkList[nIndex] = ptNew;
    }
    if (m_MouseClkList.size() >= 4)
    {
        vector<Vector3d> vecFitVec3ds(m_MouseClkList.size());

        for (int v = 0; v < vecFitVec3ds.size(); v++)
        {
            vecFitVec3ds[v] = Vector3d(m_MouseClkList[v].x(), m_MouseClkList[v].y(), 0);
        }

        CBSpline_1 controlPoint = CBSpline_1::CubicInterpolate(vecFitVec3ds);
        m_controlNodes.clear();
        int n = (int)controlPoint.m_vecCVs.size();
        m_controlNodes.resize(n);

        QVector<MPoint> t_controlNodes(n);
        for (int v = 0; v < m_controlNodes.size(); v++)
        {
            m_controlNodes[v] = MPoint(controlPoint.m_vecCVs[v].x(), controlPoint.m_vecCVs[v].y());
            t_controlNodes[v] = MPoint(controlPoint.m_vecCVs[v].x(), controlPoint.m_vecCVs[v].y());
        }

        this->EvalNurbsCurve(t_controlNodes, controlPoint.m_vecKnots, m_BasePointList);
    }

    return;
}

void ElementSpline::AddEditPoint(int nPtIndex)
{
    int nAddX = 400000;
    if (g_nOrigin == 1) {
        nAddX = -400000;
    }
    MPoint ptNew = MPoint(m_MouseClkList[nPtIndex].x() + nAddX, m_MouseClkList[nPtIndex].y());
    m_MouseClkList.insert(nPtIndex, ptNew);
    if (m_MouseClkList.size() >= 4)
    {
        vector<Vector3d> vecFitVec3ds(m_MouseClkList.size());

        for (int v = 0; v < vecFitVec3ds.size(); v++)
        {
            vecFitVec3ds[v] = Vector3d(m_MouseClkList[v].x(), m_MouseClkList[v].y(), 0);
        }
        CBSpline_1 controlPoint = CBSpline_1::CubicInterpolate(vecFitVec3ds);
        m_controlNodes.clear();
        m_controlNodes.resize(controlPoint.m_vecCVs.size());

        QVector<MPoint> t_controlNodes(controlPoint.m_vecCVs.size());
        for (int v = 0; v < m_controlNodes.size(); v++)
        {
            m_controlNodes[v] = MPoint(controlPoint.m_vecCVs[v].x(), controlPoint.m_vecCVs[v].y());
            t_controlNodes[v] = MPoint(controlPoint.m_vecCVs[v].x(), controlPoint.m_vecCVs[v].y());
        }
        this->EvalNurbsCurve(t_controlNodes, controlPoint.m_vecKnots, m_BasePointList);
    }
}

void ElementSpline::DeleteEditPoint(int nPtIndex)
{
    int nLen = m_MouseClkList.count();
    if (nLen <= 4) {
        return;
    }
    m_MouseClkList.removeAt(nPtIndex);
    if (m_MouseClkList.count() >= 4)
    {
        vector<Vector3d> vecFitVec3ds(m_MouseClkList.size());

        for (int v = 0; v < vecFitVec3ds.size(); v++)
        {
            vecFitVec3ds[v] = Vector3d(m_MouseClkList[v].x(), m_MouseClkList[v].y(), 0);
        }
        CBSpline_1 controlPoint = CBSpline_1::CubicInterpolate(vecFitVec3ds);
        m_controlNodes.clear();
        m_controlNodes.resize(controlPoint.m_vecCVs.size());

        QVector<MPoint> t_controlNodes(controlPoint.m_vecCVs.size());
        for (int v = 0; v < m_controlNodes.size(); v++)
        {
            m_controlNodes[v] = MPoint(controlPoint.m_vecCVs[v].x(), controlPoint.m_vecCVs[v].y());
            t_controlNodes[v] = MPoint(controlPoint.m_vecCVs[v].x(), controlPoint.m_vecCVs[v].y());
        }
        this->EvalNurbsCurve(t_controlNodes, controlPoint.m_vecKnots, m_BasePointList);
    }
}

MPoint ElementSpline::GetPoint(int nPtIndex)
{
    int nLen = m_MouseClkList.size();
    if (nPtIndex >= nLen)
        return MPoint(0, 0);

    return  m_MouseClkList[nPtIndex];
}

void ElementSpline::AddPoint(MPoint pt)
{
}
/**
 * @brief ElementSpline::GetEditPoint
 * @param tPtList 被编辑的节点坐标
 * @return  节点数量
 */
int ElementSpline::GetEditPoint(QList<MPoint>& tPtList)
{
    int nLen = m_listHoverPtIndex.count();
    for (int i = 0; i < nLen; i++) {
        tPtList.append(m_BasePointList[m_listHoverPtIndex[i]]);
    }
    return nLen;
}

int ElementSpline::SetEditPointTechInfo(int nValue, int nIndex)
{
    int nLen = m_listPressPtIndex.count();
    for (int i = 0; i < nLen; i++)
    {
        m_BasePointList[m_listPressPtIndex[i]].SetEditPointTechInfo(nValue,nIndex);
    }
    m_listPressPtIndex.clear();
    return nLen;
}

int ElementSpline::ResetAllPointTechInfo(int nValue, int nIndex)
{
    int nLen = m_BasePointList.count();
    for(int i=0;i<nLen;i++){
        m_BasePointList[i].SetEditPointTechInfo(nValue,nIndex);
    }
    return nLen;
}

//修改起点
bool ElementSpline::ModifyStartPoint(CRectEx& rcSel, MPoint logicPt)
{
    bool bRes = false;

    return bRes;
}

int ElementSpline::BreakLine(CRectEx& rcSel, MPoint logicPt)
{
    int bRes = false;

    return bRes;
}

//设置坐标系参数
void ElementSpline::SetPaintPara(CadPaintPara* pPara)
{
    paint_para = pPara;
    ElementBase::SetPaintPara(pPara);
}

//平滑功能
void ElementSpline::ElementSmooth() {
}
//判断图形是否为空
bool ElementSpline::IsCurveEmpty() {
    bool bRes = true;
    if (m_MouseClkList.count() != 0)
        bRes = false;
    return bRes;
}
//判断曲线选向(-1:顺时针1:逆时针0:无法判断方向)
int ElementSpline::GetCurveDir() {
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

ElementBase* ElementSpline::GetAvoidCurve(CLineEx tline, QString& strErr)
{
    ElementBase* pBase1 = new ElementPolyline();
    ElementBase* pBase2 = new ElementPolyline();
    bool bRes = false;
    int nCalLen = 0;
    int nCrossTimes = 0;
    int nCrossType = 0;//2.存在T形相交

    MPoint ptStart = MPoint(int(tline.pt1.x * DATA_UNIT), int(tline.pt1.y * DATA_UNIT));
    QList<MPoint> ptCrossList;//记录交点坐标
    QList<int> nCrossIndex;//记录产生交点的段号
    QList<int> nCrossSum;//记录每一段的长度

    int nLen = m_BasePointList.count();
    for (int i = 1; i < nLen; i++) {//获取交点信息与段长等数据
        CLineEx tPtLine(m_BasePointList[i - 1].toPoint(), m_BasePointList[i].toPoint());
        //判断两线段是否有交点
        //int bCross = CadMath::IsACross(tPtLine,tline);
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
            ptCrossList.append(toMPoint(ptCross));
            //开始累计线段长度
        }
        else if (bCross != 0 && nCrossTimes != 0) {
            nCrossTimes++;
            if (bCross == 2) {
                nCrossType = bCross;
            }
            nCrossIndex.append(i);//记录当前交点所在段号
            QPoint ptCross = CadMath::GetCross(tPtLine, tline);
            ptCrossList.append(toMPoint(ptCross));//记录交点坐标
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

void ElementSpline::length_adjust(QString type, int length)
{
}

int ElementSpline::GetTotalDrawNum()
{
    int nPtNum = 0;
    nPtNum = m_BasePointList.count();
    return nPtNum;
}

int ElementSpline::CalGluePt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList)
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

int ElementSpline::CalGluePara(double dMinPtLen, double dMaxPtLen, int* pnPrecision, int nSumLen, double tdPspPointLen, double* pdNewDist, int* pnErr)
{
    int tempPtNum = 0;
    double tdPul = 1;
    *pnErr = -1;
    if (nSumLen != 0) {
        *pdNewDist = 0;
        double dSumlen = nSumLen / DATA_UNIT;//毫米为单位的分段段长
        double dNodeLen = dSumlen * tdPul;//脉冲为单位的分段段长
        if (dNodeLen < tdPspPointLen * tdPul) {
            *pnErr = 1;
            return 0;
        }
        tempPtNum = int(dNodeLen / (tdPspPointLen * tdPul));//均匀化后的点个数，不整除直接进行整除处理
        double dNewDist = dNodeLen / tempPtNum;
        if (dNewDist > dMaxPtLen * tdPul) {//如果点间距大于极限值则增加一个点
            tempPtNum++;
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
double ElementSpline::CalGluePtCoor(int nClose, double dNewPsplen, int* pnPrecision, MPoint pt1, MPoint pt2, double nResidue)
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
                    m_ComparePoint.append(GluePoint(pt, GLUE_WORK_POINT));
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
            m_ComparePoint.append(GluePoint(pt1, GLUE_WORK_POINT));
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
            m_ComparePoint.append(GluePoint(pt2, GLUE_WORK_POINT));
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
            m_ComparePoint.append(GluePoint(pt, GLUE_WORK_POINT));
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
                        m_ComparePoint.append(GluePoint(pt, GLUE_WORK_POINT));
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

bool ElementSpline::IsClose(double dErr)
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

bool ElementSpline::isRectValid()
{
    if (!m_elementRect.has_value())
    {
        return false;
    }

    auto rect = CalcRect();
    return rect.isValid();
}

int ElementSpline::getDirty() const
{
    return m_bDirty;
}

void ElementSpline::setDirty(bool dirty)
{
    m_bDirty = dirty;
}

void ElementSpline::SetSelected(bool bSel)
{
    m_bSelected = bSel;
    if(bSel==false){
        m_listPressPtIndex.clear();
    }

}

unsigned int ElementSpline::setPointStartIndex(unsigned int nPointStartIndex)
{
    m_nPointStartIndex = nPointStartIndex;

    return m_nPointEndIndex;
}

unsigned int ElementSpline::getPointStartIndex()
{
    return m_nPointStartIndex;
}

unsigned int ElementSpline::getPointEndIndex()
{
    return m_nPointEndIndex;
}
