#include "DataBasic/ElementBase.h"

#include <QDebug>

#include "DataBasic/ElementPoint.h"
#include "DataBasic/ElementPolyline.h"
#include "DataBasic/ElementSpline.h"
#include "DataBasic/ElementArc.h"
#include "DataBasic/ElementCircle.h"
#include "DataBasic/ElementEllipse.h"
#include "DataBasic/ElementImage.h"
#include "DataBasic/ElementText.h"
#include "DataBasic/global.h"

MPoint::MPoint() {
    xp = 0;
    yp = 0;
   /* zp = 0;
    up = 0;
    vp = 0;
    wp = 0;*/
    //m_dAngle = 0;
    m_cEnableEquidis = 0;
    for (int i = 0; i < POINT_TECH_LEN; i++) {
        m_TechInfoList[i] = -1;
    }
}
MPoint::MPoint(int xpos, int ypos) {
    xp = xpos;
    yp = ypos;
    /*zp = 0;
    up = 0;
    vp = 0;
    wp = 0;*/
    //m_dAngle = 0;
    m_cEnableEquidis = 0;
    for (int i = 0; i < POINT_TECH_LEN; i++) {
        m_TechInfoList[i] = -1;
    }
}

void MPoint::WriteDataFile(QDataStream& dFile)
{
    dFile << xp;
    dFile << yp;
   /* dFile << zp;
    dFile << up;
    dFile << vp;
    dFile << wp;*/
    for (int i = 0; i < 8; i++) {
        dFile << m_TechInfoList[i];
    }
}

void MPoint::ReadDataFile(QDataStream& dFile)
{
    dFile >> xp;
    dFile >> yp;
   /* dFile >> zp;
    dFile >> up;
    dFile >> vp;
    dFile >> wp;*/
    for (int i = 0; i < POINT_TECH_LEN; i++) {
        dFile >> m_TechInfoList[i];
    }
}

void MPoint::SetEnableEquidis(unsigned char cEnableEquidis)
{
    m_cEnableEquidis = cEnableEquidis;
}

unsigned char MPoint::GetEnableEquidis()
{
    return m_cEnableEquidis;
}

//void MPoint::SetRadius(int nRadius)
//{
//    m_nRadius = nRadius;
//}

//int MPoint::GetRadius()
//{
//    return m_nRadius;
//}

//void MPoint::SetAngle(double dAngle)
//{
//    m_dAngle = dAngle;
//}
//
//double MPoint::GetAngle()
//{
//    return m_dAngle;
//}

QPoint MPoint::toPoint() const
{
    return QPoint(xp, yp);
}

SDPoint MPoint::toSDPoint() const
{
    double dXp = xp;
    double dYp = yp;
    return SDPoint(dXp / DATA_UNIT, dYp / DATA_UNIT);
}

bool MPoint::isNull()
{
    return xp == 0 && yp == 0;
}

/** 判断节点是否带工艺
 * @brief MPoint::isTechEnable
 * @return -1.不带工艺 非-1.带工艺，数值表示工艺变量数量
 */
int MPoint::GetTechEnableStd()
{
    int nEnable = 0;
    nEnable = m_TechInfoList[0];
    return nEnable;
}

void MPoint::SetEditPointTechInfo(int nValue, int nIndex)
{
    m_TechInfoList[nIndex] = nValue;
}

int MPoint::x() const
{
    return xp;
}
int MPoint::y() const
{
    return yp;
}

void MPoint::setX(int xpos)
{
    xp = xpos;
}
void MPoint::setY(int ypos)
{
    yp = ypos;
}

int  MPoint::manhattanLength()
{
    return qAbs(x()) + qAbs(y());
}
int& MPoint::rx()
{
    return xp;
}
int& MPoint::ry()
{
    return yp;
}

GluePoint::GluePoint(MPoint pt, int nPtType, int nptDir, double dAngle) {
    m_PointList.append(pt);
    g_ptSimulate.append(pt);//模拟功能专用点坐标数据
    m_nPtType = nPtType;
    m_nPtDirect = nptDir;
    m_dAngle = dAngle;
    m_PoinIdList.append(g_nAppendPointIndex);
    g_nAppendPointIndex++;//模拟功能点坐标对应的节点顺序
}
GluePoint::GluePoint() {
    //    m_PointList.append(MPoint(0, 0));
    //    g_ptSimulate.append(MPoint(0, 0));
    m_nPtType = 0;
    m_nPtDirect = 0;
    m_dAngle = 0;
    //    m_PoinIdList.append(m_nAppendPointIndex);
    //    m_nAppendPointIndex++;
}
GluePoint::~GluePoint()
{
}

void GluePoint::append_point(MPoint pt, int nPtType)
{
    m_PointList.append(pt);
    g_ptSimulate.append(pt);
    m_nPtType = nPtType;
    m_PoinIdList.append(g_nAppendPointIndex);
    g_nAppendPointIndex++;
}

void GluePoint::set_point_value(int nIndex, MPoint pt, int nPtType)
{
    m_PointList[nIndex] = pt;
    m_nPtType = nPtType;
}

MPoint GluePoint::get_point_value(int nIndex)
{
    return m_PointList[nIndex];
}

int GluePoint::get_point_count()
{
    return m_PointList.count();
}

void GluePoint::remove_point_at(int nIndex)
{
    int nTotalNum = g_ptSimulate.count();
    for (int i = 0; i < nTotalNum; i++) {
        if (g_ptSimulate[i] == m_PointList[nIndex]) {
            g_ptSimulate.removeAt(i);
            m_PoinIdList.removeAt(i);
            g_nAppendPointIndex--;
            break;
        }
    }
    m_PointList.removeAt(nIndex);
}

void GluePoint::TransMove(int offsetx, int offsety)
{
    int nListLen = m_PointList.count();
    for (int j = 0; j < nListLen; j++) {
        m_PointList[j] = (MPoint(m_PointList[j].x() + offsetx, m_PointList[j].y() + offsety));
    }
}

void GluePoint::TransDrag(double ratiox, double ratioy, int x, int y)
{
    int nListLen = m_PointList.count();
    for (int j = 0; j < nListLen; j++) {
        int tx = int((m_PointList[j].x() - x) * ratiox + x);
        int ty = int((m_PointList[j].y() - y) * ratioy + y);

        m_PointList[j] = (MPoint(tx, ty));
    }
}

void GluePoint::TransRotate(int cx, int cy, double angle, bool ccw)
{
    double rx1, ry1, rx0, ry0, dcx, dcy;
    dcx = cx / DATA_UNIT;
    dcy = cy / DATA_UNIT;
    int nListLen = m_PointList.count();
    for (int j = 0; j < nListLen; j++) {
        rx0 = double(m_PointList[j].x()) / DATA_UNIT;
        ry0 = double(m_PointList[j].y()) / DATA_UNIT;
        rx1 = (rx0 - dcx) * cos(angle) - (ry0 - dcy) * sin(angle) + dcx;
        ry1 = (rx0 - dcx) * sin(angle) + (ry0 - dcy) * cos(angle) + dcy;
        rx1 *= DATA_UNIT;
        ry1 *= DATA_UNIT;
        rx1 += 0.5;//实现四舍五入
        ry1 += 0.5;
        m_PointList[j] = (MPoint(int(rx1), int(ry1)));
    }
}

void GluePoint::DrawGluePoint(QPainter* painter, CadPaintPara* pPara, unsigned char cTechType)
{
    int    rect_width = painter->pen().width() * 3;
    if (m_nPtType != 0) {

        int nListLen = m_PointList.count();
        for (int j = 0; j < nListLen; j++) {
            painter->drawEllipse(ElementBase::PointToRect(m_PointList[j].toPoint(), rect_width));
        }

        if (g_nSystemProcessStd != SYSTEM_PROCESS_STD_STOP) {

            for (int j = 0; j < nListLen; j++) {
                if (m_PoinIdList[j] <= g_nCurPointIndex && cTechType != TECH_FAST_MOVE) {
                    painter->save();

                    QPainterPath path;
                    path.addEllipse(ElementBase::PointToRect(m_PointList[j].toPoint(), rect_width));
                    QBrush brush = pPara->m_brush;
                    brush.setStyle(Qt::SolidPattern);
                    brush.setColor(painter->pen().color());//设置颜色
                    painter->setBrush(brush);
                    painter->drawPath(path);

                    painter->restore();
                }
            }

        }

    }
}

void GluePoint::DrawSimulatePoint(QPainter* painter, CadPaintPara* pPara, unsigned char cTechType)
{
    if (m_nPtType != 0) {
        int nListLen = m_PointList.count();
        for (int j = 0; j < nListLen; j++) {
            if (m_PoinIdList[j] <= g_nCurPointIndex && cTechType != TECH_FAST_MOVE) {
                painter->save();
                QPen pen = painter->pen();
                pen.setWidth(pen.width() * 2);
                painter->setPen(pen);
                painter->drawPoint(m_PointList[j].toPoint());
                painter->restore();
            }
        }
    }
}

void GluePoint::CheckRepeatPoint()
{
    int nListLen = m_PointList.count();
    for (int j = 1; j < nListLen; j++) {
        int nDist = CadMath::ndist(m_PointList[j - 1].toPoint(), m_PointList[j].toPoint());
        if (nDist < 100) {
            m_PointList.removeAt(j);
            nListLen--;
        }
    }
}

void GluePoint::SetCurPointIndex(int nCurPointIndex)
{
    g_nCurPointIndex = nCurPointIndex;
}
int GluePoint::GetCurPointIndex()
{
    return g_nCurPointIndex;
}

void GluePoint::ClearAppendPointIndex()
{
    g_nAppendPointIndex = 0;
    g_ptSimulate.clear();
}

int GluePoint::GetAppendPointIndex()
{
    return g_nAppendPointIndex;
}
void GluePoint::SetSimulateState(int nSimulate)
{
    g_nSimulateState = nSimulate;
}
int GluePoint::GetSimulateState()
{
    return g_nSimulateState;
}

MPoint GluePoint::GetSimulatePoint(int nIndex)
{
    return g_ptSimulate[nIndex];
}

ElementBase::ElementBase() {
    //paint_para = PaintPara::get_instance();
    m_ElementType = ELEMENT_UNDEFINE;
    m_bFinished = false;
}

ElementBase::~ElementBase() {
    DeleteElement();
}

void ElementBase::resetRect()
{
    m_elementRect.reset();
}

void ElementBase::DeleteElement()
{
    m_ComparePoint.clear();
    m_listHoverPtIndex.clear();
    m_listPressPtIndex.clear();

    if (m_leaderInList.size() > 0)
    {
        foreach(auto ele, m_leaderInList) {
            ele->DeleteElement();
        }
        m_leaderInList.clear();
    }

    if (m_leaderOutList.size() > 0)
    {
        foreach(auto ele, m_leaderOutList) {
            ele->DeleteElement();
        }

        m_leaderOutList.clear();
    }
}

void ElementBase::ClearLeaderLine()
{
    if (m_leaderInList.size() > 0)
    {
        foreach(auto ele, m_leaderInList) {
            ele->DeleteElement();
        }
        m_leaderInList.clear();
    }

    if (m_leaderOutList.size() > 0)
    {
        foreach(auto ele, m_leaderOutList) {
            ele->DeleteElement();
        }
        m_leaderOutList.clear();
    }
}

QRect ElementBase::PointToRect(QPoint point, int width) {
    return QRect(QPoint(point.x() - width, point.y() - width), QPoint(point.x() + width, point.y() + width));
}

int ElementBase::GetCatchPoint(QList<MPoint>& tPtList)
{
    if (m_leaderInList.size() > 0)
    {
        foreach(auto ele, m_leaderInList) {
            ele->GetCatchPoint(tPtList);
        }
    }

    if (m_leaderOutList.size() > 0)
    {
        foreach(auto ele, m_leaderOutList) {
            ele->GetCatchPoint(tPtList);
        }
    }

    return 0;
}

void ElementBase::SetPaintPara(CadPaintPara* pPara)
{
    if (m_leaderInList.size() > 0)
    {
        foreach(auto ele, m_leaderInList) {
            ele->SetPaintPara(pPara);
        }
    }

    if (m_leaderOutList.size() > 0)
    {
        foreach(auto ele, m_leaderOutList) {
            ele->SetPaintPara(pPara);
        }
    }
}

void ElementBase::ClearGluePt()
{
    m_ComparePoint.clear();
}

void ElementBase::CloneBase(ElementBase* pBase)
{
    pBase->paint_para = paint_para;
    pBase->m_bFinished = m_bFinished;
    pBase->m_ElementType = m_ElementType;
    pBase->m_cDrawStep = m_cDrawStep;
    pBase->m_bCurveNode = m_bCurveNode;
    pBase->m_cLayer = m_cLayer;
    pBase->m_crColor = m_crColor;
    pBase->m_cLaserHead = m_cLaserHead;
    pBase->m_cLaserOpen = m_cLaserOpen;
    pBase->m_cEmptyMove = m_cEmptyMove;
    pBase->m_ptMouseCurveNode = m_ptMouseCurveNode;
    pBase->m_Painter = m_Painter;
    pBase->m_ComparePoint = m_ComparePoint;
    pBase->m_cTechType = m_cTechType;

    pBase->cloneLeadIn(this);
    pBase->cloneLeadOut(this);
}

void ElementBase::cloneLeadIn(ElementBase* pEle)
{
    auto leadInEles = pEle->getLeadInElements();
    if (leadInEles.size() == 0)
    {
        return;
    }

    QList<ElementBase*> clonedLeadInEles;

    for (auto pLeadIn : leadInEles)
    {
        auto pClone = pLeadIn->Clone();
        clonedLeadInEles.append(pClone);
    }

    setLeadInElements(clonedLeadInEles);
}

void ElementBase::cloneLeadOut(ElementBase* pEle)
{
    auto leadOutEles = pEle->getLeadOutElements();
    if (leadOutEles.size() == 0)
    {
        return;
    }

    QList<ElementBase*> clonedLeadOutEles;

    for (auto pLeadOut : leadOutEles)
    {
        auto pClone = pLeadOut->Clone();
        clonedLeadOutEles.append(pClone);
    }

    setLeadOutElements(clonedLeadOutEles);
}

void ElementBase::reset_gcode_std_vec(int nGcodeLineNum, unsigned char cCrdNum)
{
    _nGcodeLineTotalNum = nGcodeLineNum;
    for (int i = 0; i < cCrdNum; i++) {
        g_cGcodeLineRunStdList[i].clear();
        g_cGcodeLineRunStdList[i].resize(nGcodeLineNum);
        for (int j = 0; j < nGcodeLineNum; j++) {
            g_cGcodeLineRunStdList[i][j] = 0;
        }
    }
}

void ElementBase::set_gcode_std_vec(int nLineIndex, int nCrdIndex, unsigned char cValue)
{
    g_cGcodeLineRunStdList[nCrdIndex][nLineIndex] = cValue;
}

CadColor* ElementBase::get_cad_color()
{
    return &(g_CadColor);
}

/** 显示起点
 * @brief ElementBase::SetShowStart
 * @param sShowStart
 */
void ElementBase::SetShowStart(unsigned char sShowStart)
{
    g_sShowStart = sShowStart;
}

/** 显示方向
 * @brief ElementBase::SetShowCurvePath
 * @param sShowCurvePath
 */
void ElementBase::SetShowCurvePath(unsigned char sShowCurvePath)
{
    g_sShowCurvePath = sShowCurvePath;
}

/** 是否显示外框
 * @brief ElementBase::SetShowRect
 * @param sShowRect
 */
void ElementBase::SetShowRect(unsigned char sShowRect)
{
    g_sShowRect = sShowRect;
}

/** 是否红色显示不闭合图形
 * @brief ElementBase::SetShowNoClose
 * @param sShowNoClose
 */
void ElementBase::SetShowNoClose(unsigned char sShowNoClose)
{
    g_sShowNoClose = sShowNoClose;
}

/** 显示节点
 * @brief ElementBase::SetShowNode
 * @param sShowNode
 */
void ElementBase::SetShowNode(unsigned char sShowNode)
{
    g_sShowNode = sShowNode;
}

/** 显示图形序号
 * @brief ElementBase::SetShowNum
 * @param sShowNum
 */
void ElementBase::SetShowNum(unsigned char sShowNum)
{
    g_sShowNum = sShowNum;
}

/** 按图形显示序号
 * @brief ElementBase::SetShowCurveNum
 * @param sShowCurveNum
 */
void ElementBase::SetShowCurveNum(unsigned char sShowCurveNum)
{
    g_sShowCurveNum = sShowCurveNum;
}

/** 显示零件、群组内部序号
 * @brief ElementBase::SetShowPieceNum
 * @param sShowPieceNum
 */
void ElementBase::SetShowPieceNum(unsigned char sShowPieceNum)
{
    g_sShowPieceNum = sShowPieceNum;
}

/** 按图形显示序号
 * @brief ElementBase::SetCurveNumIndex
 * @param nCurveNumIndex
 */
void ElementBase::SetCurveNumIndex(unsigned int nCurveNumIndex)
{
    g_nCurveNumIndex = nCurveNumIndex;
}

/** 显示零件、群组内部序号
 * @brief ElementBase::SetPieceNumIndex
 * @param nPieceNumIndex
 */
void ElementBase::SetPieceNumIndex(unsigned int nPieceNumIndex)
{
    g_nPieceNumIndex = nPieceNumIndex;
}

/** 按图形显示序号
 * @brief ElementBase::SetCurveNumIndex_sort
 * @param nCurveNumIndex
 */
void ElementBase::SetCurveNumIndex_sort(unsigned int nCurveNumIndex)
{
    g_nCurveNumIndex_sort = nCurveNumIndex;
}

/** 显示零件、群组内部序号
 * @brief ElementBase::SetPieceNumIndex_sort
 * @param nPieceNumIndex
 */
void ElementBase::SetPieceNumIndex_sort(unsigned int nPieceNumIndex)
{
    g_nPieceNumIndex_sort = nPieceNumIndex;
}

/** 显示裁片外观
 * @brief ElementBase::SetShowPiece
 * @param sShowPiece
 */
void ElementBase::SetShowPiece(unsigned char sShowPiece)
{
    g_sShowPiece = sShowPiece;
}

/** 显示喷胶点
 * @brief ElementBase::SetShowEquidisPoint
 * @param sShowEquidisPoint
 */
void ElementBase::SetShowEquidisPoint(unsigned char sShowEquidisPoint)
{
    g_sShowEquidisPoint = sShowEquidisPoint;
}

/** 启用节点编辑
 * @brief ElementBase::SetEnableEditPoint
 * @param bEnableEditPoint
 */
void ElementBase::SetEnableEditPoint(unsigned char bEnableEditPoint)
{
    g_bEnableEditPoint = bEnableEditPoint;
}

/** 记录键盘Ctrl是否按下
 * @brief ElementBase::SetKeyboardCtrl
 * @param bKeyboardCtrl 0.抬起 1.按下
 */
void ElementBase::SetKeyboardCtrl(unsigned char bKeyboardCtrl)
{
    g_bKeyboardCtrl = bKeyboardCtrl;
}

/** 记录键盘Shift是否按下
 * @brief ElementBase::SetKeyboardShift
 * @param bKeyboardShift
 */
void ElementBase::SetKeyboardShift(unsigned char bKeyboardShift)
{
    g_bKeyboardShift = bKeyboardShift;
}

/** 当前已经运行完成的节点编号
 * @brief ElementBase::SetCurRunGluePointIndex
 * @param nCurRunGluePointIndex
 */
void ElementBase::SetCurRunGluePointIndex(int nCurRunGluePointIndex)
{
    g_nCurRunGluePointIndex = nCurRunGluePointIndex;
}

/** 绘制节点图形时对此变量进行递增，该节点所在的值小于m_nCurRunGluePointIndex则把节点变成实心
 * @brief ElementBase::SetCalCompareIndex
 * @param nCalCompareIndex
 */
void ElementBase::SetCalCompareIndex(int nCalCompareIndex)
{
    g_nCalCompareIndex = nCalCompareIndex;
}

void ElementBase::SetCurRunLayerList(QList<int> tCurRunLayerList)
{
    g_CurRunLayerList = tCurRunLayerList;
}

/** 0.左上 1.右上 2.右下 3.左下
 * @brief ElementBase::SetOrigin
 * @param nOrigin
 */
void ElementBase::SetOrigin(int nOrigin)
{
    g_nOrigin = nOrigin;
}

/** 小图尺寸,单位毫米
 * @brief ElementBase::SetSmallSize
 * @param dSmallSize
 */
void ElementBase::SetSmallSize(double dSmallSize)
{
    g_dSmallSize = dSmallSize;
}

/** 记录默认CAD显示时的标刻值
 * @brief ElementBase::SetScale
 * @param dScale
 */
void ElementBase::SetScale(double dScale)
{
    g_dScale = dScale;
}

/** 数据结构发生变化时，为了避免读取旧的二进制文件出现内存冲突，每变化一次数据结构此变量值递增
 * @brief ElementBase::GetWriteVersion
 * @return
 */
unsigned int ElementBase::GetWriteVersion()
{
    return g_nWriteVersion;
}

/** 数据结构发生变化时，为了避免读取旧的二进制文件出现内存冲突，每变化一次数据结构此变量值递增
 * @brief ElementBase::GetReadVersion
 * @return
 */
unsigned int ElementBase::GetReadVersion()
{
    return g_nReadVersion;
}

/** 显示起点
 * @brief ElementBase::GetShowStart
 * @return
 */
unsigned char ElementBase::GetShowStart()
{
    return g_sShowStart;
}

/** 显示方向
 * @brief ElementBase::GetShowCurvePath
 * @return
 */
unsigned char ElementBase::GetShowCurvePath()
{
    return g_sShowCurvePath;
}

/** 是否显示外框
 * @brief ElementBase::GetShowRect
 * @return
 */
unsigned char ElementBase::GetShowRect()
{
    return g_sShowRect;
}

/** 是否红色显示不闭合图形
 * @brief ElementBase::GetShowNoClose
 * @return
 */
unsigned char ElementBase::GetShowNoClose()
{
    return g_sShowNoClose;
}

/** 显示节点
 * @brief ElementBase::GetShowNode
 * @return
 */
unsigned char ElementBase::GetShowNode()
{
    return g_sShowNode;
}

/** 显示图形序号
 * @brief ElementBase::GetShowNum
 * @return
 */
unsigned char ElementBase::GetShowNum()
{
    //return m_sShowNum;
    return 0;
}

/** 按图形显示序号
 * @brief ElementBase::GetShowCurveNum
 * @return
 */
unsigned char ElementBase::GetShowCurveNum()
{
    return g_sShowCurveNum;
}

/** 显示零件、群组内部序号
 * @brief ElementBase::GetShowPieceNum
 * @return
 */
unsigned char ElementBase::GetShowPieceNum()
{
    return g_sShowPieceNum;
}

/** 按图形显示序号
 * @brief ElementBase::GetCurveNumIndex
 * @return
 */
int ElementBase::GetCurveNumIndex()
{
    return g_nCurveNumIndex;
}

/** 显示零件、群组内部序号
 * @brief ElementBase::GetPieceNumIndex
 * @return
 */
int ElementBase::GetPieceNumIndex()
{
    return g_nPieceNumIndex;
}
/** 按图形显示序号
 * @brief ElementBase::GetCurveNumIndex_sort
 * @return
 */
int ElementBase::GetCurveNumIndex_sort()
{
    return g_nCurveNumIndex_sort;
}

/** 显示零件、群组内部序号
 * @brief ElementBase::GetPieceNumIndex_sort
 * @return
 */
int ElementBase::GetPieceNumIndex_sort()
{
    return g_nPieceNumIndex_sort;
}

/** 获取是否显示裁片外观
 * @brief ElementBase::GetShowPiece
 * @return
 */
unsigned char ElementBase::GetShowPiece()
{
    return g_sShowPiece;
}

/** 获取是否显示等间距点
 * @brief ElementBase::GetShowEquidisPoint
 * @return
 */
unsigned char ElementBase::GetShowEquidisPoint()
{
    return g_sShowEquidisPoint;
}

/** 获取是否启用节点编辑
 * @brief ElementBase::GetEnableEditPoint
 * @return
 */
unsigned char ElementBase::GetEnableEditPoint()
{
    return g_bEnableEditPoint;
}

/** 记录键盘Ctrl是否按下
 * @brief ElementBase::GetKeyboardCtrl
 * @return  0.抬起 1.按下
 */
unsigned char ElementBase::GetKeyboardCtrl()
{
    return g_bKeyboardCtrl;
}
/** 记录键盘Shift是否按下
 * @brief ElementBase::GetKeyboardShift
 * @return
 */
unsigned char ElementBase::GetKeyboardShift()
{
    return g_bKeyboardShift;
}

/** 当前已经运行完成的节点编号
 * @brief ElementBase::GetCurRunGluePointIndex
 * @return
 */
int ElementBase::GetCurRunGluePointIndex()
{
    return g_nCurRunGluePointIndex;
}
/** 绘制节点图形时对此变量进行递增，该节点所在的值小于g_nCurRunGluePointIndex则把节点变成实心
 * @brief ElementBase::GetCalCompareIndex
 * @return
 */
int ElementBase::GetCalCompareIndex()
{
    return g_nCalCompareIndex;
}

void ElementBase::GetCurRunLayerList(QList<int>& tCurRunLayerList)
{
    tCurRunLayerList = g_CurRunLayerList;
}

/** 获取原点方位
 * @brief ElementBase::GetOrigin
 * @return 0.左上 1.右上 2.右下 3.左下
 */
int ElementBase::GetOrigin()
{
    return g_nOrigin;
}

/** 获取小图尺寸,单位毫米
 * @brief ElementBase::GetSmallSize
 * @return
 */
double ElementBase::GetSmallSize()
{
    return g_dSmallSize;
}
/** 获取CAD显示时的标刻值
 * @brief ElementBase::GetScale
 * @return
 */
double ElementBase::GetScale()
{
    return g_dScale;
}

/** 引线颜色
 * @brief ElementBase::SetClrLeaderLine
 * @param clrValue
 */
void ElementBase::SetClrLeaderLine(QColor clrValue)
{
    g_clrLeaderLine = clrValue;
}
/** 微连线
 * @brief ElementBase::SetClrMicro
 * @param clrValue
 */
void ElementBase::SetClrMicro(QColor clrValue)
{
    g_clrMicro = clrValue;
}
/** 过切颜色
 * @brief ElementBase::SetClrOvercut
 * @param clrValue
 */
void ElementBase::SetClrOvercut(QColor clrValue)
{
    g_clrOvercut = clrValue;
}
/** 缺口颜色
 * @brief ElementBase::SetClrGapcut
 * @param clrValue
 */
void ElementBase::SetClrGapcut(QColor clrValue)
{
    g_clrGapcut = clrValue;
}

/** 未闭合加亮显示
 * @brief ElementBase::SetClrUnCloseBorder
 * @param clrValue
 */
void ElementBase::SetClrUnCloseBorder(QColor clrValue)
{
    g_clrUnCloseBorder = clrValue;
}

/** 起点颜色
 * @brief ElementBase::SetClrStartPoint
 * @param clrValue
 */
void ElementBase::SetClrStartPoint(QColor clrValue)
{
    g_clrStartPoint = clrValue;
}

/** 环切线
 * @brief ElementBase::SetClrRingCut
 * @param clrValue
 */
void ElementBase::SetClrRingCut(QColor clrValue)
{
    g_clrRingCut = clrValue;
}

/** 空移线
 * @brief ElementBase::SetClrFastMove
 * @param clrValue
 */
void ElementBase::SetClrFastMove(QColor clrValue)
{
    g_clrFastMove = clrValue;
}

/** 飞切关光线
 * @brief ElementBase::SetClrFlycutOff
 * @param clrValue
 */
void ElementBase::SetClrFlycutOff(QColor clrValue)
{
    g_clrFlycutOff = clrValue;
}

/** 临时曲线颜色
 * @brief ElementBase::SetClrTemporary
 * @param clrValue
 */
void ElementBase::SetClrTemporary(QColor clrValue)
{
    g_clrTemporary = clrValue;
}

/** 测量直线
 * @brief ElementBase::SetClrMeasureDist
 * @param clrValue
 */
void ElementBase::SetClrMeasureDist(QColor clrValue)
{
    g_clrMeasureDist = clrValue;
}

/** 测量曲线
 * @brief ElementBase::SetClrMeasureCurve
 * @param clrValue
 */
void ElementBase::SetClrMeasureCurve(QColor clrValue)
{
    g_clrMeasureCurve = clrValue;
}

/** CAD背景色
 * @brief ElementBase::SetClrCadBk
 * @param clrValue
 */
void ElementBase::SetClrCadBk(QColor clrValue)
{
    g_clrCadBk = clrValue;
}

/** CAD工作区外围背景
 * @brief ElementBase::SetClrCadBkFram
 * @param clrValue
 */
void ElementBase::SetClrCadBkFram(QColor clrValue)
{
    g_clrCadBkFram = clrValue;
}

/** 刻度尺背景色
 * @brief ElementBase::SetClrRulerBkFram
 * @param clrValue
 */
void ElementBase::SetClrRulerBkFram(QColor clrValue)
{
    g_clrRulerBkFram = clrValue;
}

/** 网格线颜色
 * @brief ElementBase::SetClrCadGrid
 * @param clrValue
 */
void ElementBase::SetClrCadGrid(QColor clrValue)
{
    g_clrCadGrid = clrValue;
}

/** 刻度尺背景色
 * @brief ElementBase::SetClrRulerBk
 * @param clrValue
 */
void ElementBase::SetClrRulerBk(QColor clrValue)
{
    g_clrRulerBk = clrValue;
}

/** 刻度尺字体颜色
 * @brief ElementBase::SetClrRulerText
 * @param clrValue
 */
void ElementBase::SetClrRulerText(QColor clrValue)
{
    g_clrRulerText = clrValue;
}

/** 完成加工曲线颜色
 * @brief ElementBase::SetClrFinishProcess
 * @param clrValue
 */
void ElementBase::SetClrFinishProcess(QColor clrValue)
{
    g_clrFinishProcess = clrValue;
}

/** 模拟加工过程曲线颜色
 * @brief ElementBase::SetClrSimulateProcess
 * @param clrValue
 */
void ElementBase::SetClrSimulateProcess(QColor clrValue)
{
    g_clrSimulateProcess = clrValue;
}

/** 网格节点颜色
 * @brief ElementBase::SetClrGridCatch
 * @param clrValue
 */
void ElementBase::SetClrGridCatch(QColor clrValue)
{
    g_clrGridCatch = clrValue;
}

/** 图形节点颜色
 * @brief ElementBase::SetClrDrawCatch
 * @param clrValue
 */
void ElementBase::SetClrDrawCatch(QColor clrValue)
{
    g_clrDrawCatch = clrValue;
}

/** 极轴提示线颜色
 * @brief ElementBase::SetClrAxisLine
 * @param clrValue
 */
void ElementBase::SetClrAxisLine(QColor clrValue)
{
    g_clrAxisLine = clrValue;
}

/** cad页面提示 字体颜色
 * @brief ElementBase::SetClrCadInfo
 * @param clrValue
 */
void ElementBase::SetClrCadInfo(QColor clrValue)
{
    g_clrCadInfo = clrValue;
}

void ElementBase::SetClrCadWorkFrame(QColor clrValue)
{
    g_clrCadWorkFrame = clrValue;
}
QColor ElementBase::GetClrLeaderLine()//引线颜色
{
    return g_clrLeaderLine;
}
QColor ElementBase::GetClrMicro()//微连线
{
    return g_clrMicro;
}
QColor ElementBase::GetClrOvercut()//过切颜色
{
    return g_clrOvercut;
}
QColor ElementBase::GetClrGapcut()//缺口颜色
{
    return g_clrGapcut;
}
QColor ElementBase::GetClrUnCloseBorder()//未闭合加亮显示
{
    return g_clrUnCloseBorder;
}
QColor ElementBase::GetClrStartPoint()//未闭合加亮显示
{
    return g_clrStartPoint;
}
QColor ElementBase::GetClrRingCut()//环切线
{
    return  g_clrRingCut;
}
QColor ElementBase::GetClrFastMove()//空移线
{
    return g_clrFastMove;
}
QColor ElementBase::GetClrFlycutOff()//飞切关光线
{
    return g_clrFlycutOff;
}
QColor ElementBase::GetClrTemporary()//临时曲线颜色
{
    return g_clrTemporary;
}
QColor ElementBase::GetClrMeasureDist()//测量直线
{
    return g_clrMeasureDist;
}
QColor ElementBase::GetClrMeasureCurve()//测量曲线
{
    return g_clrMeasureCurve;
}
QColor ElementBase::GetClrCadBk()//CAD背景色
{
    return g_clrCadBk;
}

/** CAD工作区外围背景
 * @brief ElementBase::GetClrCadBkFram
 * @return
 */
QColor ElementBase::GetClrCadBkFram()
{
    return g_clrCadBkFram;
}

/** 刻度尺背景色
 * @brief ElementBase::GetClrRulerBkFram
 * @return
 */
QColor ElementBase::GetClrRulerBkFram()
{
    return g_clrRulerBkFram;
}
QColor ElementBase::GetClrCadGrid()//网格线颜色
{
    return g_clrCadGrid;
}
QColor ElementBase::GetClrRulerBk()//刻度尺背景色
{
    return g_clrRulerBk;
}
QColor ElementBase::GetClrRulerText()//刻度尺字体颜色
{
    return g_clrRulerText;
}
QColor ElementBase::GetClrFinishProcess()//完成加工曲线颜色
{
    return g_clrFinishProcess;
}
QColor ElementBase::GetClrSimulateProcess()//模拟加工过程曲线颜色
{
    return g_clrSimulateProcess;
}
QColor ElementBase::GetClrGridCatch()//网格节点颜色
{
    return g_clrGridCatch;
}
QColor ElementBase::GetClrDrawCatch()//图形节点颜色
{
    return g_clrDrawCatch;
}

/** 极轴提示线颜色
 * @brief ElementBase::GetClrAxisLine
 * @return
 */
QColor ElementBase::GetClrAxisLine()
{
    return g_clrAxisLine;
}

QColor ElementBase::GetClrCadInfo()
{
    return g_clrCadInfo;
}

QColor ElementBase::GetClrCadWorkFrame()
{
    return g_clrCadWorkFrame;
}

int ElementBase::GetAlgorithmRunStd()
{
    return g_nAlgorithmRuning;
}

void ElementBase::SetAlgorithmRunStd(int nAlgorithmRunint)
{
    g_nAlgorithmRuning = nAlgorithmRunint;
}

void ElementBase::length_adjust(QString type, int length)
{
    //qDebug() << "Element Base 需要移动" << type << length << "微米";
}

void ElementBase::WriteDataFile(QDataStream& dFile)
{
    unsigned int nVersion = g_nWriteVersion;

    auto rect = CalcRect();
    rect.WriteDataFile(dFile);

    dFile << nVersion;
    if (g_nWriteVersion >= 1) {
        dFile << m_bFinished;     //鼠标操作结束的标志量
        dFile << m_ElementType;
        dFile << m_crColor;
        dFile << m_cLayer;
        dFile << m_cTechType;

        int nLen = m_leaderInList.count();
        dFile << nLen;
        for (int i = 0; i < nLen; i++) {
            dFile << m_leaderInList[i]->m_ElementType;
            m_leaderInList[i]->WriteDataFile(dFile);
        }
        nLen = m_leaderOutList.count();
        dFile << nLen;
        for (int i = 0; i < nLen; i++) {
            dFile << m_leaderOutList[i]->m_ElementType;
            m_leaderOutList[i]->WriteDataFile(dFile);
        }
    }
}

void ElementBase::ReadDataFile(QDataStream& dFile)
{
    unsigned int nVersion = 0;

    auto rect = CalcRect();
    rect.ReadDataFile(dFile);
    m_elementRect = rect;

    dFile >> nVersion;
    g_nReadVersion = nVersion;
    if (g_nReadVersion >= 1) {
        dFile >> m_bFinished;     //鼠标操作结束的标志量
        dFile >> m_ElementType;
        dFile >> m_crColor;
        dFile >> m_cLayer;
        dFile >> m_cTechType;

        int nLen = 0;
        dFile >> nLen;
        ElementBase* pBase;
        for (int i = 0; i < nLen; i++) {
            unsigned char nElementType = 0;
            dFile >> nElementType;
            if (nElementType == ELEMENT_POLYLINE) {
                ElementPolyline* pTmp = new ElementPolyline();
                pTmp->ReadDataFile(dFile);
                pBase = (ElementBase*)pTmp;
                m_leaderInList.append(pBase);
            }
            else if (nElementType == ELEMENT_ARC) {
                ElementArc* pTmp = new ElementArc();
                pTmp->ReadDataFile(dFile);
                pBase = (ElementBase*)pTmp;
                m_leaderInList.append(pBase);
            }
            else if (nElementType == ELEMENT_CIRCLE) {
                ElementCircle* pTmp = new ElementCircle();
                pTmp->ReadDataFile(dFile);
                pBase = (ElementBase*)pTmp;
                m_leaderInList.append(pBase);
            }
            else if (nElementType == ELEMENT_ELLIPSE) {
                ElementEllipse* pTmp = new ElementEllipse();
                pTmp->ReadDataFile(dFile);
                pBase = (ElementBase*)pTmp;
                m_leaderInList.append(pBase);
            }
            else if (nElementType == ELEMENT_DIB) {
                ElementImage* pTmp = new ElementImage();
                pTmp->ReadDataFile(dFile);
                pBase = (ElementBase*)pTmp;
                m_leaderInList.append(pBase);
            }
            else if (nElementType == ELEMENT_POINT) {
                ElementPoint* pTmp = new ElementPoint();
                pTmp->ReadDataFile(dFile);
                pBase = (ElementBase*)pTmp;
                m_leaderInList.append(pBase);
            }
            else if (nElementType == ELEMENT_SPLINE) {
                ElementSpline* pTmp = new ElementSpline();
                pTmp->ReadDataFile(dFile);
                pBase = (ElementBase*)pTmp;
                m_leaderInList.append(pBase);
            }
            else if (nElementType == ELEMENT_TEXT) {
                ElementText* pTmp = new ElementText();
                pTmp->ReadDataFile(dFile);
                pBase = (ElementBase*)pTmp;
                m_leaderInList.append(pBase);
            }
        }

        dFile >> nLen;
        for (int i = 0; i < nLen; i++) {
            unsigned char nElementType = 0;
            dFile >> nElementType;
            if (nElementType == ELEMENT_POLYLINE) {
                ElementPolyline* pTmp = new ElementPolyline();
                pTmp->ReadDataFile(dFile);
                pBase = (ElementBase*)pTmp;
                m_leaderOutList.append(pBase);
            }
            else if (nElementType == ELEMENT_ARC) {
                ElementArc* pTmp = new ElementArc();
                pTmp->ReadDataFile(dFile);
                pBase = (ElementBase*)pTmp;
                m_leaderOutList.append(pBase);
            }
            else if (nElementType == ELEMENT_CIRCLE) {
                ElementCircle* pTmp = new ElementCircle();
                pTmp->ReadDataFile(dFile);
                pBase = (ElementBase*)pTmp;
                m_leaderOutList.append(pBase);
            }
            else if (nElementType == ELEMENT_ELLIPSE) {
                ElementEllipse* pTmp = new ElementEllipse();
                pTmp->ReadDataFile(dFile);
                pBase = (ElementBase*)pTmp;
                m_leaderOutList.append(pBase);
            }
            else if (nElementType == ELEMENT_DIB) {
                ElementImage* pTmp = new ElementImage();
                pTmp->ReadDataFile(dFile);
                pBase = (ElementBase*)pTmp;
                m_leaderOutList.append(pBase);
            }
            else if (nElementType == ELEMENT_POINT) {
                ElementPoint* pTmp = new ElementPoint();
                pTmp->ReadDataFile(dFile);
                pBase = (ElementBase*)pTmp;
                m_leaderOutList.append(pBase);
            }
            else if (nElementType == ELEMENT_SPLINE) {
                ElementSpline* pTmp = new ElementSpline();
                pTmp->ReadDataFile(dFile);
                pBase = (ElementBase*)pTmp;
                m_leaderOutList.append(pBase);
            }
            else if (nElementType == ELEMENT_TEXT) {
                ElementText* pTmp = new ElementText();
                pTmp->ReadDataFile(dFile);
                pBase = (ElementBase*)pTmp;
                m_leaderOutList.append(pBase);
            }
        }
    }
}

void ElementBase::DrawArrow(QPainter* painter, QColor color, CadPaintPara* pPara)
{
    foreach(auto ele, m_leaderInList) {
        ele->DrawArrow(painter, color, pPara);
    }
    foreach(auto ele, m_leaderOutList) {
        ele->DrawArrow(painter, color, pPara);
    }
}

/** 绘制引线
 * @brief ElementBase::DrawBase
 * @param painter
 * @param pPara
 */
void ElementBase::DrawBase(QPainter* painter, CadPaintPara* pPara)
{
    int nLeaderInLen = getLeadInCount();
    int nLeaderOutLen = getLeadOutCount();

    if (nLeaderInLen != 0 || nLeaderOutLen != 0) {
        foreach(auto ele, m_leaderInList) {
            ele->m_cTechType = TECH_LEADIN;
            ele->Draw(painter, pPara);
        }
        foreach(auto ele, m_leaderOutList) {
            ele->m_cTechType = TECH_LEADOUT;
            ele->Draw(painter, pPara);
        }
    }

    return;
}

void ElementBase::DrawMove(QPainter* painter, int offsetx, int offsety)
{
    foreach(auto ele, m_leaderInList) {
        ele->DrawMove(painter, offsetx, offsety);
    }

    foreach(auto ele, m_leaderOutList) {
        ele->DrawMove(painter, offsetx, offsety);
    }
}

void ElementBase::DrawRotate(QPainter* painter, int cx, int cy, double angle, bool ccw)
{
    foreach(auto ele, m_leaderInList) {
        ele->DrawRotate(painter, cx, cy, angle, ccw);
    }

    foreach(auto ele, m_leaderOutList) {
        ele->DrawRotate(painter, cx, cy, angle, ccw);
    }
}

void ElementBase::HighLightElement(bool bHighLight, int iNodexIndex, MPoint ptCatch)
{
    m_bHighLight = bHighLight;
    m_ptCatch = ptCatch;
    m_iCatchIndex = iNodexIndex;
}

void ElementBase::SetCrdIndex(unsigned char cCrdIndex)
{
    m_cCrdIndex = cCrdIndex;
}

void ElementBase::SetProcessStd(int nIndex, unsigned char cProcessStd)
{
    m_cProcessStd[nIndex] = cProcessStd;

}

// for lead in & lead out
CRectEx ElementBase::CalcRect(int nType)
{
    CRectEx rect;

    if (nType == 0) {
        int nLen = m_leaderInList.count();
        if (nLen != 0) {
            CRectEx tRect = m_leaderInList.at(0)->CalcRect();

            for (int i = 0; i < nLen; i++)
            {
                auto element = m_leaderInList[i];

                if (element)
                {
                    tRect = tRect.UnionRect(element->CalcRect(), tRect);
                }
            }

            rect = tRect;
        }

        nLen = m_leaderOutList.count();
        if (nLen != 0) {
            CRectEx tRect = m_leaderOutList.at(0)->CalcRect();
            for (int i = 0; i < nLen; i++)
            {
                auto element = m_leaderOutList[i];
                if (element)
                {
                    tRect = tRect.UnionRect(element->CalcRect(), tRect);
                }
            }

            if (rect.isValid())
            {
                rect = rect.UnionRect(rect, tRect);
            }
            else
            {
                rect = tRect;
            }
        }
    }

    if (rect.EqualRect(CRectEx()) && m_elementRect.has_value())
    {
        rect = m_elementRect.value();
    }

    return rect;
}

void ElementBase::TransMove(int offsetx, int offsety)
{
    foreach(auto ele, m_leaderInList) {
        ele->TransMove(offsetx, offsety);
    }

    foreach(auto ele, m_leaderOutList) {
        ele->TransMove(offsetx, offsety);
    }

    int nGlueLen = m_ComparePoint.count();
    for (int i = 0; i < nGlueLen; i++) {
        m_ComparePoint[i].TransMove(offsetx, offsety);
    }

    return;
}

void ElementBase::TransDrag(double ratiox, double ratioy, int x, int y)
{
    foreach(auto ele, m_leaderInList) {
        ele->TransDrag(ratiox, ratioy, x, y);
    }

    foreach(auto ele, m_leaderOutList) {
        ele->TransDrag(ratiox, ratioy, x, y);
    }

    int nGlueLen = m_ComparePoint.count();
    for (int i = 0; i < nGlueLen; i++) {
        m_ComparePoint[i].TransDrag(ratiox, ratioy, x, y);
    }

    return;
}

void ElementBase::TransRotate(int cx, int cy, double angle, bool ccw)
{
    foreach(auto ele, m_leaderInList) {
        ele->TransRotate(cx, cy, angle, ccw);
    }
    foreach(auto ele, m_leaderOutList) {
        ele->TransRotate(cx, cy, angle, ccw);
    }
    int nGlueLen = m_ComparePoint.count();
    for (int i = 0; i < nGlueLen; i++) {
        m_ComparePoint[i].TransRotate(cx, cy, angle, ccw);
    }

    return;
}

void ElementBase::TransDir()
{
    QVector<GluePoint> tGlueVec;
    int nGlueLen = m_ComparePoint.count();
    tGlueVec.resize(nGlueLen);
    for (int i = nGlueLen - 1; i >= 0; i--) {
        tGlueVec[nGlueLen - 1 - i] = m_ComparePoint[i];
    }
    for (int i = 0; i < nGlueLen; i++) {
        m_ComparePoint[i] = tGlueVec[i];
    }
    tGlueVec.clear();
}

#if USE_LIGHT_DB
MxElementId ElementBase::getId()
{
    return m_id;
}

void ElementBase::setId(const MxElementId& id)
{
    m_id = id;
}
#endif
