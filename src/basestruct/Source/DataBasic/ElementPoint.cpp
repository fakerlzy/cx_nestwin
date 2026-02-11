#include "DataBasic/ElementPoint.h"
#include "DataBasic/global.h"

ElementPoint::ElementPoint() {
    m_ElementType = ELEMENT_POINT;
}
ElementPoint::~ElementPoint() {
    DeleteElement();
}

void ElementPoint::DeleteElement()
{
    ElementBase::DeleteElement();
}

void ElementPoint::WriteDataFile(QDataStream& dFile)
{
    ElementBase::WriteDataFile(dFile);
    if (g_nWriteVersion >= 1) {
        m_point.WriteDataFile(dFile);
        dFile << m_bCoolDown;
    }
}

void ElementPoint::ReadDataFile(QDataStream& dFile)
{
    ElementBase::ReadDataFile(dFile);
    if (g_nReadVersion >= 1) {
        m_point.ReadDataFile(dFile);
        dFile >> m_bCoolDown;
    }
}

void ElementPoint::Draw(QPainter* painter, CadPaintPara* pPara)
{
    QColor rect_color = painter->pen().color();     //让 painter 用新的画笔来绘制
    int    rect_width = painter->pen().width() * 4;

    paint_para = pPara;

    QPainterPath path;
    path.addEllipse(ElementBase::PointToRect(m_point.toPoint(), rect_width));
    QBrush brush = pPara->m_brush;
    brush.setStyle(Qt::SolidPattern);
    brush.setColor(m_crColor);
    painter->setBrush(brush);
    painter->drawPath(path);

    brush.setColor(QColor("#00000000"));
    painter->setBrush(brush);

    //painter->drawEllipse(ElementBase::PointToRect(m_point, rect_width));
}
void ElementPoint::DrawTemplate(QPainter* painter, CadPaintPara* pPara)
{
}

void ElementPoint::DrawFirstPoint(QPainter* painter) {
}
void ElementPoint::DrawNumber(QPainter* painter, QString str, CadPaintPara* pPara) {
    QPoint pos = pPara->m_transform.map(m_point.toPoint());
    pos.setY(pos.y() - 5);
    pos.setX(pos.x() - 10);
    //MPoint pos = m_BasePointList[0];
    painter->save();        //缓存之前的缩放与平移效果
    painter->resetMatrix(); //将当前的缩放平移矩阵恢复为单位矩阵（可以理解为从微米坐标变成了都是像素坐标）
    painter->drawText(pos, str); //绘制字体
    painter->restore();     //重新使用之前的坐标系，即切换为微米坐标系
}

void ElementPoint::DrawNumber_sort(QPainter* painter, QString str, CadPaintPara* pPara)
{
    QPoint pos = pPara->m_transform.map(m_point.toPoint());
    pos.setY(pos.y() - 5);
    pos.setX(pos.x() - 10);
    //MPoint pos = m_BasePointList[0];
    painter->save();        //缓存之前的缩放与平移效果
    QPen pen = painter->pen();
    pen.setColor(QColor("red"));
    painter->setPen(pen);
    painter->resetMatrix(); //将当前的缩放平移矩阵恢复为单位矩阵（可以理解为从微米坐标变成了都是像素坐标）
    painter->drawText(pos, str); //绘制字体
    painter->restore();     //重新使用之前的坐标系，即切换为微米坐标系
}
void ElementPoint::DrawArrow(QPainter* painter, QColor color, CadPaintPara* pPara)
{
}

void ElementPoint::DrawSmallImage(QImage& tImage) {
}

void ElementPoint::HighLightElement(bool bHighLight, int iNodexIndex, MPoint ptCatch)
{
    ElementBase::HighLightElement(bHighLight, iNodexIndex, ptCatch);
}

//移动绘制
void ElementPoint::DrawMove(QPainter* painter, int offsetx, int offsety)
{
    if (offsetx == 0 && offsety == 0)
    {
        return;
    }

    QPen pen = painter->pen();
    QColor clr = pen.color();
    clr.setRed(200);
    pen.setColor(clr);
    pen.setStyle(Qt::DotLine);
    painter->save();
    painter->setPen(pen);
    MPoint pt = MPoint(m_point.x() + offsetx, m_point.y() + offsety);
    int    rect_width = painter->pen().width() * 4;
    painter->fillRect(PointToRect(pt.toPoint(), rect_width), clr);
    painter->restore();
}

//旋转绘制
void ElementPoint::DrawRotate(QPainter* painter, int cx, int cy, double angle, bool ccw)
{
    if (abs(angle) < 1e-6)
    {
        return;
    }

    QPen pen = painter->pen();
    QColor clr = pen.color();
    clr.setRed(200);
    pen.setColor(clr);
    pen.setStyle(Qt::DotLine);
    painter->setPen(pen);

    double rx1, ry1, rx0, ry0, dcx, dcy;
    dcx = cx;
    dcy = cy;

    rx0 = m_point.x();
    ry0 = m_point.y();
    rx1 = (rx0 - dcx) * cos(angle) - (ry0 - dcy) * sin(angle) + dcx;
    ry1 = (rx0 - dcx) * sin(angle) + (ry0 - dcy) * cos(angle) + dcy;
    MPoint pt = MPoint(int(rx1), int(ry1));

    int rect_width = painter->pen().width() * 4;
    painter->fillRect(PointToRect(pt.toPoint(), rect_width), clr);
}

//缩放绘制
void ElementPoint::DrawDrag(QPainter* painter, double ratiox, double ratioy, int cx, int cy)
{
    double tol = 1e-6;
    if (abs(ratiox - 1.0) < tol && abs(ratioy - 1.0) < tol)
    {
        return;
    }

    QPen pen = painter->pen();
    QColor clr = pen.color();
    clr.setRed(200);
    pen.setColor(clr);
    pen.setStyle(Qt::DotLine);
    painter->setPen(pen);

    MPoint pt = m_point;
    int tx = int((pt.x() - cx) * ratiox + cx);
    int ty = int((pt.y() - cy) * ratioy + cy);
    pt = MPoint(tx, ty);

    int    rect_width = painter->pen().width() * 4;
    painter->fillRect(PointToRect(pt.toPoint(), rect_width), clr);
}

void ElementPoint::DrawGluePoint(QPainter* painter, CadPaintPara* pPara)
{
}

//统计
CRectEx ElementPoint::CalcRect(int nType)
{
    if (m_elementRect.has_value())
    {
        return m_elementRect.value();
    }

    CRectEx tRect;

    if (paint_para)
    {
        tRect.Xmin = m_point.x() - 10 / paint_para->m_scale;
        tRect.Ymin = m_point.y() - 10 / paint_para->m_scale;
        tRect.Xmax = m_point.x() + 10 / paint_para->m_scale;
        tRect.Ymax = m_point.y() + 10 / paint_para->m_scale;
    }
    else
    {
        tRect.Xmin = m_point.x();
        tRect.Ymin = m_point.y();
        tRect.Xmax = m_point.x();
        tRect.Ymax = m_point.y();
    }

    m_elementRect = tRect;

    return tRect;
}

void ElementPoint::SetDrawPen(QString strPen, short nLayer)
{
    m_cLayer = nLayer;
    m_crColor = QColor(strPen);
}
//判断方框是否在曲线内部
bool ElementPoint::IsIncludeRect(CRectEx& tRect)
{
    bool bRes = false;

    return bRes;
}
//判断点是否再闭合曲线内
bool ElementPoint::IsPtInCurve(MPoint point)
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
int ElementPoint::IsPtOnCurve(MPoint point, MPoint& ppt)
{
    int nRes = -1;

    return nRes;
}//随机取一个节点
MPoint ElementPoint::GetRandPoint() {
    MPoint pt;
    pt = m_point;

    return pt;
}

//判断鼠标是否点击在节点上,参数2.图形内图元索引，3.图元内节点索引
bool ElementPoint::IsRectSelDrawNode(CRectEx rcSel, int& nPtIndex)
{
    bool bRes = false;

    return bRes;
}

/** 获取曲线长度
 * @brief ElementPoint::GetLength
 * @return
 */
unsigned int ElementPoint::GetLength()
{
    unsigned int nLength = 0;

    return nLength;
}

//变换(平移、旋转、缩放、镜向)
void ElementPoint::TransMove(int offsetx, int offsety)
{
    if (offsetx == 0 && offsety == 0)
    {
        return;
    }

    m_point.setX(m_point.x() + offsetx);
    m_point.setY(m_point.y() + offsety);

    m_elementRect.reset();
    CalcRect();
}

void ElementPoint::TransDrag(double ratiox, double ratioy, int x, int y)
{
    double tol = 1e-6;
    if (abs(ratiox - 1.0) < tol && abs(ratioy - 1.0) < tol)
    {
        return;
    }

    MPoint pt = m_point;
    int tx = int((pt.x() - x) * ratiox + x);
    int ty = int((pt.y() - y) * ratioy + y);
    m_point = MPoint(tx, ty);

    m_elementRect.reset();
    CalcRect();
}

void ElementPoint::TransRotate(int cx, int cy, double angle, bool ccw)
{
    double tol = 1e-6;
    if (abs(angle) < tol)
    {
        return;
    }

    double rx1, ry1, rx0, ry0, dcx, dcy;
    dcx = cx;
    dcy = cy;

    rx0 = m_point.x();
    ry0 = m_point.y();
    rx1 = (rx0 - dcx) * cos(angle) - (ry0 - dcy) * sin(angle) + dcx;
    ry1 = (rx0 - dcx) * sin(angle) + (ry0 - dcy) * cos(angle) + dcy;
    m_point = MPoint(int(rx1), int(ry1));

    m_elementRect.reset();
    CalcRect();
}

void ElementPoint::TransDir()
{
}

int ElementPoint::mousePressEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
    m_point = toMPoint(paint_para->m_transform.inverted().map(event->pos()));

    return 0;
}

int ElementPoint::CatchOnElement(CRectEx rt, QTransform screenTrans, MPoint* ptCross)
{
    int iPtIndex = -1;
    return iPtIndex;
}

int ElementPoint::mouseReleaseEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
    Q_UNUSED(event)
        this->m_bFinished = true;
    return 0;
}

int ElementPoint::IsLineCrossCurve(CLineEx line) {
    int bRes = -1;

    return  bRes;
}

MPoint ElementPoint::GetFirstPoint() const
{
    return m_point;
}

MPoint ElementPoint::GetLastPoint() const
{
    return m_point;
}

void ElementPoint::SetFirstPoint(MPoint pt)
{
}

void ElementPoint::SetLastPoint(MPoint pt)
{
}

double ElementPoint::GetCurveLen() const
{
    double sumLen = 0;

    return sumLen;
}

int ElementPoint::GetCurvePulLen(double dPul) const
{
    return 0;
}

void ElementPoint::XMirror(int x) {

    int tlen = m_point.x() - x;
    int tx = m_point.x() - 2 * tlen;
    m_point.setX(tx);
    m_elementRect.reset();

}

void ElementPoint::YMirror(int y) {
    int tlen = m_point.y() - y;
    int ty = m_point.y() - 2 * tlen;
    m_point.setY(ty);
    m_elementRect.reset();

}

void ElementPoint::XMirrorLayer(int x, unsigned char cLayer)
{
    if(m_cLayer!=cLayer){
        return;
    }
    int tlen = m_point.x() - x;
    int tx = m_point.x() - 2 * tlen;
    m_point.setX(tx);
    m_elementRect.reset();


}

void ElementPoint::YMirrorLayer(int y, unsigned char cLayer)
{
    if(m_cLayer!=cLayer){
        return;
    }
    int tlen = m_point.y() - y;
    int ty = m_point.y() - 2 * tlen;
    m_point.setY(ty);
    m_elementRect.reset();
}

ElementBase* ElementPoint::Clone(void)
{
    ElementPoint* pBase = new ElementPoint();

    paint_para = this->paint_para;
    pBase->m_point = m_point;

    m_bCoolDown = pBase->m_bCoolDown;
    m_cTechType = pBase->m_cTechType;

    pBase->cloneLeadIn(this);
    pBase->cloneLeadOut(this);

    return (ElementBase*)pBase;
}

int ElementPoint::GetAllPoint(QList<MPoint>& tPtList)
{
    tPtList.append(m_point);
    return  1;
}

int ElementPoint::GetCatchPoint(QList<MPoint>& tPtList)
{
    tPtList.append(m_point);

    return 1;
}

int ElementPoint::GetAllFeedPoint(QList<MPoint>& tPtList, QList<int>& tFlagList)
{
    return 0;
}
int ElementPoint::GetAllFeedPoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList)
{
    return 0;
}

int ElementPoint::GetAllGluePoint(QList<GluePoint>& tPtList)
{
    int nLen = m_ComparePoint.count();
    for (int i = 0; i < nLen; i++) {
        tPtList.append(m_ComparePoint[i]);
    }
    return nLen;
}

int ElementPoint::GetAllGluePoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList)
{
    return 0;
}

int ElementPoint::GetAllGluePoint_2(QList<GluePoint>& tPtList)
{
    return 0;
}

void ElementPoint::ShowEditPoint(int nWidth)
{
    //m_nCurMouseHoverIndex = nPtIndex;
}

void ElementPoint::SelEditPoint()
{
    //m_nCurMousePressIndex = nPtIndex;
}

void ElementPoint::MoveEditPoint(int nPtIndex, MPoint ptNew)
{
}

void ElementPoint::AddEditPoint(int nPtIndex)
{
}

void ElementPoint::DeleteEditPoint(int nPtIndex)
{
}

MPoint ElementPoint::GetPoint(int nPtIndex)
{
    return m_point;
}

void ElementPoint::AddPoint(MPoint pt)
{
    m_point = pt;
}

/**
 * @brief ElementPoint::GetEditPoint
 * @param tPtList 被编辑的节点坐标
 * @return  节点数量
 */
int ElementPoint::GetEditPoint(QList<MPoint>& tPtList)
{
    int nLen = m_listHoverPtIndex.count();
    if(nLen!=0){
        tPtList.append(m_point);
    }
    return nLen;
}

int ElementPoint::SetEditPointTechInfo(int nValue, int nIndex)
{
    int nLen = m_listHoverPtIndex.count();
    if(nLen!=0){
        m_point.SetEditPointTechInfo(nValue,nIndex);
    }
    m_listPressPtIndex.clear();
    return nLen;

}

int ElementPoint::ResetAllPointTechInfo(int nValue, int nIndex)
{
    m_point.SetEditPointTechInfo(nValue,nIndex);
    return 1;
}

//修改起点
bool ElementPoint::ModifyStartPoint(CRectEx& rcSel, MPoint logicPt)
{
    bool bRes = false;

    return bRes;
}

int ElementPoint::BreakLine(CRectEx& rcSel, MPoint logicPt)
{
    int bRes = false;

    return bRes;
}

//设置坐标系参数
void ElementPoint::SetPaintPara(CadPaintPara* pPara)
{
    paint_para = pPara;
    ElementBase::SetPaintPara(pPara);
}

//平滑功能
void ElementPoint::ElementSmooth() {
}

//判断图形是否为空
bool ElementPoint::IsCurveEmpty() {
    bool bRes = true;
    bRes = false;
    return bRes;
}
//判断曲线选向(-1:顺时针1:逆时针0:无法判断方向)
int ElementPoint::GetCurveDir() {
    int nRes = 0;

    return nRes;
}

ElementBase* ElementPoint::GetAvoidCurve(CLineEx tline, QString& strErr)
{
    return nullptr;
}

void ElementPoint::length_adjust(QString type, int length)
{
}

int ElementPoint::GetTotalDrawNum()
{
    return 1;
}

int ElementPoint::CalGluePt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList)
{
    return 0;
}

bool ElementPoint::isRectValid()
{
    if (!m_elementRect.has_value())
    {
        return false;
    }

    auto rect = CalcRect();
    return rect.isValid();
}

int ElementPoint::getDirty() const
{
    return m_bDirty;
}

void ElementPoint::setDirty(bool dirty)
{
    m_bDirty = dirty;
}

void ElementPoint::SetSelected(bool bSel)
{
    m_bSelected = bSel;
    if(bSel==false){
        m_listPressPtIndex.clear();
    }

}

unsigned int ElementPoint::setPointStartIndex(unsigned int nPointStartIndex)
{
    m_nPointStartIndex = nPointStartIndex+1;
    m_nPointEndIndex = m_nPointStartIndex;
    return m_nPointEndIndex;
}

unsigned int ElementPoint::getPointStartIndex()
{
    return m_nPointStartIndex;
}

unsigned int ElementPoint::getPointEndIndex()
{
    return m_nPointEndIndex;
}
