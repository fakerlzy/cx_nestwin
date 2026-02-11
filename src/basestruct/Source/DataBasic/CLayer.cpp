#include "DataBasic/CLayer.h"

#include "DataBasic/CCurve.h"
#include "DataBasic/CPiece.h"
#include <DataBasic/CDraw.h>
#include <DataBasic/CommonHeader.h>
#include <DataBasic/CRectEx.h>
#include <DataBasic/ElementBase.h>
#include <DataBasic/FiberLaserTech.h>
#include "DataBasic/global.h"

#include <qdatastream.h>
#include <qglobal.h>
#include <qlist.h>
#include <qnamespace.h>
#include <qpoint.h>
#include <qstring.h>
#include <qvector.h>
#include <qcolor.h>
#include <qevent.h>
#include <qimage.h>
#include <qpainter.h>
#include <qpen.h>
#include <qpixmap.h>
#include <qtransform.h>

CLayer::CLayer() {
    m_bFinished = true;
    m_cDrawType = DRAWTYPE_LAYER;
    m_bCurveNode = false;
    m_bMouseOver = false;
}

CLayer::~CLayer() {
    // 清空图元里面基础数据类型的数据
    //clear();
    foreach(auto pDraw, m_LayerList) {
        delete pDraw;
    }

    m_LayerList.clear();
    // 清空其它类里面的数据
}

void CLayer::WriteDataFile(QDataStream& dFile)
{
    CDraw::WriteDataFile(dFile);
    if (g_nWriteVersion >= 1) {
        int nLen = m_LayerList.size();
        dFile << nLen;
        for (int i = 0; i < nLen; i++) {
            unsigned char nType = m_LayerList[i]->getDrawType();
            dFile << nType;
            m_LayerList[i]->WriteDataFile(dFile);
        }
        dFile << m_strGroupName;
    }
}

void CLayer::ReadDataFile(QDataStream& dFile)
{
    CDraw::ReadDataFile(dFile);
    if (g_nReadVersion >= 1) {
        int nLen = 0;
        dFile >> nLen;
        for (int i = 0; i < nLen; i++) {
            unsigned char nDrawType = 0;
            dFile >> nDrawType;
            if (nDrawType == DRAWTYPE_CURVE) {
                Curve* pCurve = new Curve();
                pCurve->ReadDataFile(dFile);
                m_LayerList.append((CDraw*)pCurve);
            }
            else if (nDrawType == DRAWTYPE_GROUP) {
                CLayer* pGroup = new CLayer();
                pGroup->ReadDataFile(dFile);
                m_LayerList.append((CDraw*)pGroup);
            }
            else if (nDrawType == DRAWTYPE_PIECE) {
                CPiece* pPiece = new CPiece();
                pPiece->ReadDataFile(dFile);
                m_LayerList.append((CDraw*)pPiece);
            }
            else if (nDrawType == DRAWTYPE_TEXT) {
                Curve* pCurve = new Curve();
                pCurve->ReadDataFile(dFile);
                m_LayerList.append((CDraw*)pCurve);
            }
        }
        dFile >> m_strGroupName;
    }
}
void CLayer::Draw(QPainter* painter, CadPaintPara* pPara) {
    int nLen = m_LayerList.size();

    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_LayerList[i];
        pDraw->Draw(painter, pPara);
    }
}
void CLayer::DrawTemplate(QPainter* painter, CadPaintPara* pPara)
{
}

void CLayer::DrawSmallImage(QImage& tImage)
{
    //m_DrawImage = get_thumbnail(60,60);
    tImage = m_DrawImage;
}

//移动绘制
void CLayer::DrawMove(QPainter* painter, int offsetx, int offsety) {
    foreach(CDraw * pDraw, m_LayerList) {
        pDraw->DrawMove(painter, offsetx, offsety);
    }
}

//旋转绘制
void CLayer::DrawRotate(QPainter* painter, int cx, int cy, double angle, bool ccw) {
    foreach(CDraw * pDraw, m_LayerList) {
        pDraw->DrawRotate(painter, cx, cy, angle, ccw);
    }
}

//缩放绘制
void CLayer::DrawDrag(QPainter* painter, double ratiox, double ratioy, int cx, int cy) {
    foreach(CDraw * pDraw, m_LayerList) {
        pDraw->DrawDrag(painter, ratiox, ratioy, cx, cy);
    }
}

void CLayer::DrawGluePoint(QPainter* painter, CadPaintPara* pPara)
{
    foreach(CDraw * pDraw, m_LayerList) {
        pDraw->DrawGluePoint(painter, pPara);
    }
}

void CLayer::DrawEquidisPoint(QPainter* painter, CadPaintPara* pPara)
{
    foreach(CDraw * pDraw, m_LayerList) {
        pDraw->DrawEquidisPoint(painter, pPara);
    }
}

void CLayer::SetDrawPen(QString strPen, short nLayer) {
    m_cLayer = nLayer;
    m_crColor = QColor(strPen);

    foreach(auto pDraw, m_LayerList) {
        pDraw->SetDrawPen(strPen, nLayer);
    }
}
void CLayer::SetMouseOver(bool bIsMouseOver) {
    m_bMouseOver = bIsMouseOver;

    foreach(auto pDraw, m_LayerList) {
        pDraw->SetMouseOver(bIsMouseOver);
    }
}

void CLayer::GetLayerArr(int* nLayerArr)
{
    foreach(auto pDraw, m_LayerList) {
        pDraw->GetLayerArr(nLayerArr);
    }
}

//统计
CRectEx CLayer::CalcRect(int nType) {
    if (m_LayerList.count() == 0)
        return CRectEx();

    CRectEx tRect = m_LayerList[0]->CalcRect(nType);
    foreach(auto pDraw, m_LayerList) {
        if (pDraw->getDrawType() == DRAWTYPE_CURVE) {
            if (pDraw->m_bVisible == 0) {
                continue;
            }
        }
        tRect = m_DrawRect.UnionRect(pDraw->CalcRect(nType), tRect);
    }
    m_DrawRect = tRect;
    return m_DrawRect;
}

//判断方框是否在曲线内部
bool CLayer::IsIncludeRect(CRectEx& tRect)
{
    bool bRes = false;
    foreach(auto pDraw, m_LayerList) {
        bRes = pDraw->IsIncludeRect(tRect);
        if (bRes) {
            return bRes;
        }
    }
    return  bRes;
}
bool CLayer::IsPtInCurve(QPoint point)
{
    bool bRes = false;
    foreach(auto pDraw, m_LayerList) {
        bRes = pDraw->IsPtInCurve(point);
        if (bRes) {
            return bRes;
        }
    }
    return  bRes;
}
/**
 * @brief Curve::IsPtOnCurve 判断点是否再曲线上
 * @param point 用于判断的目标点
 * @param ppt 垂足
 * @return 0.不在曲线上  1.在曲线上
 */
int CLayer::IsPtOnCurve(QPoint point, MPoint& ppt)
{
    int bRes = 0;
    foreach(auto pDraw, m_LayerList) {
        bRes = pDraw->IsPtOnCurve(point, ppt);
        if (bRes) {
            return bRes;
        }
    }
    return  bRes;
}
//判断参数指针指向的图元是否被包含在当前图元内
int CLayer::IsCurveInCurve(CDraw* pDraw) {
    int nRes = 0;
    foreach(auto tDraw, m_LayerList) {
        int tn = tDraw->IsCurveInCurve(pDraw);
        if (tn == 1) {
            return 1;
        }
    }

    return nRes;
}
//随机取一个节点
QPoint CLayer::GetRandPoint() {
    QPoint pt;

    return pt;
}

//判断鼠标是否有在节点上 参数2.图形内图元索引，3.图元内节点索引
bool CLayer::IsRectSelDrawNode(CRectEx rcSel, CDraw* pDraw, QList<int>& listEleIndex)
{
    bool bRes = false;

    int nLen = m_LayerList.size();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_LayerList[i];
        bRes = pDraw->IsRectSelDrawNode(rcSel, pDraw, listEleIndex);
        if (bRes) {
            return bRes;
        }
    }

    return bRes;
}

/** 获取曲线长度
 * @brief CLayer::GetLength
 * @return 曲线长度值
 */
unsigned int CLayer::GetLength()
{
    int nLength = 0;
    int nLen = m_LayerList.count();
    for (int i = 0; i < nLen; i++) {
        nLength += m_LayerList[i]->GetLength();
    }
    return nLength;
}

unsigned int CLayer::GetLengthFastMove()
{
    int nLength = 0;
    int nLen = m_LayerList.count();
    for (int i = 0; i < nLen; i++) {
        nLength += m_LayerList[i]->GetLengthFastMove();
    }
    return nLength;
}

//变换(平移、旋转、缩放、镜向)
void CLayer::TransMove(int offsetx, int offsety) {
    foreach(CDraw * pDraw, m_LayerList) {
        pDraw->TransMove(offsetx, offsety);
    }
}
void CLayer::TransDrag(double ratiox, double ratioy, int x, int y) {
    foreach(CDraw * pDraw, m_LayerList) {
        pDraw->TransDrag(ratiox, ratioy, x, y);
    }
}

void CLayer::TransRotate(int cx, int cy, double angle, bool ccw) {
    foreach(CDraw * pDraw, m_LayerList) {
        pDraw->TransRotate(cx, cy, angle, ccw);
    }
}

void CLayer::TransDir()
{
    foreach(CDraw * pDraw, m_LayerList) {
        pDraw->TransDir();
    }
}

int CLayer::mousePressEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
    int nErr = 0;
    foreach(CDraw * pDraw, m_LayerList) {
        nErr = pDraw->mousePressEvent(event, ptLogic, ptList);
        if (nErr != 0) {
            break;
        }
    }
    return nErr;
}

int CLayer::mouseMoveEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
    int nErr = 0;
    foreach(CDraw * pDraw, m_LayerList) {
        nErr = pDraw->mouseMoveEvent(event, ptLogic, ptList);
        if (nErr != 0) {
            break;
        }
    }
    return nErr;
}

int CLayer::mouseReleaseEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
    int nErr = 0;
    this->m_bFinished = true;
    foreach(CDraw * pDraw, m_LayerList) {
        nErr = pDraw->mouseReleaseEvent(event, ptLogic, ptList);
        if (nErr != 0) {
            break;
        }
    }
    return nErr;
}

void CLayer::SetSelected(bool bSel) {
    m_bSelected = bSel;
    foreach(CDraw * pDraw, m_LayerList) {
        pDraw->SetSelected(bSel);
    }
}

void CLayer::SetVisible(bool bVisible)
{
    m_bVisible = bVisible;
    foreach(CDraw * pDraw, m_LayerList) {
        pDraw->SetVisible(bVisible);
    }
}
//此函数用于显示各个图元使用的颜色，用于打开图层参数时弹出对应的图层编号
void CLayer::SetLayer(QVector<bool>& tHaveLayer, QVector<QString>& strColor) {
    tHaveLayer[m_cLayer] = true;
    foreach(CDraw * pDraw, m_LayerList) {
        pDraw->SetLayer(tHaveLayer, strColor);
    }
}

void CLayer::clear() {
    foreach(auto pDraw, m_LayerList) {
        pDraw->clear();
    }
}

void CLayer::DrawNumber(QPainter* painter, CadPaintPara* pPara, QString str) {
    if (m_cLayer == 0)
    {
        return;
    }

    int nLen = m_LayerList.count();

    if (nLen == 0) {
        return;
    }
    bool bShowNum = true;
    if (g_sShowNum == 1) {
        for (int i = 0; i < nLen; i++) {
            CDraw* pDraw = m_LayerList[i];
            pDraw->m_strSortIndex = str + QString("-%1").arg(i + 1);
            pDraw->m_nSortIndex = i;
            pDraw->DrawNumber(painter, pPara, pDraw->m_strSortIndex);
        }
        bShowNum = false;
    }
    else if (g_sShowPieceNum) {
        QPen pen = pPara->m_pen;
        g_nPieceNumIndex++;
        m_strSortIndex = QString("%1").arg(g_nPieceNumIndex);
        m_LayerList[0]->DrawNumber(painter, pPara, m_strSortIndex);
        painter->save();
        QPen tpen = painter->pen();
        tpen.setColor(QColor(0, 255, 255));
        painter->setPen(tpen);
        QFont tFont = QFont("Tahoma", 11);
        painter->setFont(tFont);
        //如果不是特殊群组，放大图形得显示群组内部的排序
        for (int i = 1; i < nLen; i++)
        {
            if (pPara->m_scale < 5 * 0.00001) {
                break;
            }
            CDraw* pDraw = m_LayerList[i];
            QString strNum = QString("%1").arg(i + 1);
            pDraw->DrawNumber(painter, pPara, strNum);
        }
        painter->restore();
    }
    else if (g_sShowCurveNum) {
        for (int i = 0; i < nLen; i++) {
            CDraw* pDraw = m_LayerList[i];
            pDraw->DrawNumber(painter, pPara, "");
        }
    }
    //    if(bShowNum)
    //    {
    //        m_GroupList[0]->DrawNumber(painter,pPara,str);
    //    }
}

void CLayer::DrawNumber_sort(QPainter* painter, CadPaintPara* pPara, QString str)
{
    int nLen = m_LayerList.count();

    if (nLen == 0) {
        return;
    }
    bool bShowNum = true;
    if (g_sShowNum == 1) {
        for (int i = 0; i < nLen; i++) {
            CDraw* pDraw = m_LayerList[i];
            pDraw->m_strSortIndex = str + QString("-%1").arg(i + 1);
            pDraw->m_nSortIndex = i;
            pDraw->DrawNumber_sort(painter, pPara, pDraw->m_strSortIndex);
        }
        bShowNum = false;
    }
    else if (g_sShowPieceNum) {
        QPen pen = pPara->m_pen;
        g_nPieceNumIndex_sort++;
        m_strSortIndex = QString("%1").arg(g_nPieceNumIndex);
        m_LayerList[0]->DrawNumber_sort(painter, pPara, m_strSortIndex);
        painter->save();
        QPen tpen = painter->pen();
        tpen.setColor(QColor(0, 255, 255));
        painter->setPen(tpen);
        QFont tFont = QFont("Tahoma", 11);
        painter->setFont(tFont);
        //如果不是特殊群组，放大图形得显示群组内部的排序
        for (int i = 1; i < nLen; i++)
        {
            if (pPara->m_scale < 5 * 0.00001) {
                break;
            }
            CDraw* pDraw = m_LayerList[i];
            QString strNum = QString("%1").arg(i + 1);
            pDraw->DrawNumber_sort(painter, pPara, strNum);
        }
        painter->restore();
    }
    else if (g_sShowCurveNum) {
        for (int i = 0; i < nLen; i++) {
            CDraw* pDraw = m_LayerList[i];
            pDraw->DrawNumber_sort(painter, pPara, "");
        }
    }
}
void CLayer::SetTechName(QString strTechName) {
    m_strTechName = strTechName;
    foreach(auto pDraw, m_LayerList) {
        pDraw->SetTechName(strTechName);
    }
}

MPoint CLayer::GetFirstPoint() {
    MPoint pt;
    CDraw* pDraw = m_LayerList.first();
    pt = pDraw->GetFirstPoint();
    return pt;
}
MPoint CLayer::GetLastPoint() {
    MPoint pt;
    CDraw* pDraw = m_LayerList.last();
    pt = pDraw->GetLastPoint();
    return pt;
}

int CLayer::GetAllPoint(QList<MPoint>& tPtList)
{
    int nLen = m_LayerList.count();
    int nPt = 0;
    for (int i = 0; i < nLen; i++) {
        nPt += m_LayerList[i]->GetAllPoint(tPtList);
    }
    return nPt;
}

int CLayer::GetCatchPoint(QList<MPoint>& tPtList)
{
    int nLen = m_LayerList.count();
    int nPt = 0;
    for (int i = 0; i < nLen; i++) {
        nPt += m_LayerList[i]->GetCatchPoint(tPtList);
    }

    QPoint pt = m_DrawRect.CenterPoint();
    MPoint cenPt(pt.x(),pt.y());
    cenPt.m_TechInfoList[POINT_TECH_LEN-1] = 4;//标记此节点是捕捉中点
    tPtList.append(cenPt);

    return nPt;
}
void CLayer::XMirror(int x) {
    foreach(CDraw * pDraw, m_LayerList) {
        pDraw->XMirror(x);
    }
}
void CLayer::YMirror(int y) {
    foreach(CDraw * pDraw, m_LayerList) {
        pDraw->YMirror(y);
    }
}

void CLayer::XMirrorLayer(int x, unsigned char cLayer)
{
    foreach(CDraw * pDraw, m_LayerList) {
        pDraw->XMirrorLayer(x,cLayer);
    }
}

void CLayer::YMirrorLayer(int y, unsigned char cLayer)
{
    foreach(CDraw * pDraw, m_LayerList) {
        pDraw->YMirrorLayer(y,cLayer);
    }
}

CDraw* CLayer::Clone(int* pNum)
{
    CLayer* pGroup = new CLayer();
    pGroup->m_cLayer = m_cLayer;
    pGroup->m_cDrawType = DRAWTYPE_GROUP;
    int nLen = m_LayerList.size();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_LayerList[i];
        pGroup->m_LayerList.append(pDraw->Clone(pNum));
    }
    return (CDraw*)pGroup;
}

//修改起点
bool CLayer::ModifyStartPoint(CRectEx& rcSel, QPoint logicPt)
{
    bool bRes = false;
    foreach(auto pDraw, m_LayerList) {
        bRes = pDraw->ModifyStartPoint(rcSel, logicPt);
    }
    return bRes;
}

bool CLayer::BreakLine(CRectEx& rcSel, QPoint logicPt)
{
    bool bRes = false;
    foreach(auto pDraw, m_LayerList) {
        bRes = pDraw->BreakLine(rcSel, logicPt);
    }
    return bRes;
}

/**
 * @brief CLayer::UnpackCurve 曲线打断后会出现多条线段，执行此函数用于把打断的各个线段独立成曲线
 * @param ppCurve 指向图元指针的指针
 * @return
 */
int CLayer::UnpackCurve(CDraw** ppCurve)
{
    int err = 0;
    int nLen = m_LayerList.count();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_LayerList[i];
        err = pDraw->UnpackCurve(ppCurve);
        if (err == 1 && *ppCurve != nullptr) {//拆分得到新曲线存放再ppCurve，直接插入到当前链表
            m_LayerList.insert(i + 1, *ppCurve);
            *ppCurve = nullptr;
            i--;//一个图形存在可拆分线条则回退一步，下一次循环再次查看是否还有线段可才分，直到返回值不为1
        }
    }

    return err;
}

//设置坐标系参数
void CLayer::SetPaintPara(CadPaintPara* pPara)
{
    foreach(auto pDraw, m_LayerList) {
        pDraw->SetPaintPara(pPara);
    }
}

bool CLayer::IsClosed(double dErr) {
    foreach(auto pDraw, m_LayerList) {
        if (pDraw->IsClosed(dErr) == false) {
            m_bClosed = false;
            return m_bClosed;
        }
    }
    m_bClosed = true;
    return m_bClosed;
}

void CLayer::CloseDraw(double dErr)
{
}

//判断曲线是否为空
bool CLayer::IsCurveEmpty() {
    bool bRes = true;
    foreach(auto pDraw, m_LayerList) {
        bRes = pDraw->IsCurveEmpty();
        if (bRes == false) {
            return bRes;
        }
    }
    return bRes;
}

/**
 * @brief CLayer::ClearFlagDelete 图元再算法处理过程中需要被删除，则直接标记删除，等算法计算全部结束后再统一删除被标记的图元
 */
void CLayer::ClearFlagDelete()
{
    int nLen = m_LayerList.count();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_LayerList[i];
        if (pDraw->getDrawType() == DRAWTYPE_GROUP || pDraw->getDrawType() == DRAWTYPE_PIECE) {
            pDraw->ClearFlagDelete();
        }
        else {
            if (m_LayerList[i]->m_bNeedToBeDeleted == true) {
                m_LayerList.removeAt(i);
                delete pDraw;
                nLen--;
                i--;
            }
        }
    }
}

/**
 * @brief CLayer::GetTotalDrawNum
 * @return
 */
int CLayer::GetTotalDrawNum()
{
    int nLen = 0;
    foreach(auto pDraw, m_LayerList) {
        nLen += (pDraw->GetTotalDrawNum());
    }
    return nLen;
}
/**
 * @brief CLayer::GetTotalDrawLenght 获取图元路径总长度
 * @return
 */
int CLayer::GetTotalDrawLenght()
{
    int nCurvelen = 0;
    foreach(auto pDraw, m_LayerList) {
        nCurvelen += pDraw->GetTotalDrawLenght();
    }
    return nCurvelen;
}
void CLayer::CurveSmooth() {
    foreach(auto pDraw, m_LayerList) {
        pDraw->CurveSmooth();
    }
}

void CLayer::CreateFastMoveCurve(MPoint ptLast, QList<CDraw*>& tAvoidanceList, QString& strErr, int nType)
{
    foreach(auto pDraw, m_LayerList) {
        pDraw->CreateFastMoveCurve(ptLast, tAvoidanceList, strErr, nType);
        ptLast = pDraw->GetLastPoint();
    }
}

//设置填充功能
void CLayer::SetFill(int bFillCurve) {
    int nLen = m_LayerList.count();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_LayerList[i];
        if (bFillCurve == 1) {
            if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
                CPiece* pPiece = (CPiece*)pDraw;
                pPiece->SetFill(bFillCurve);
            }
        }
        else if (bFillCurve == 0) {
            pDraw->SetFill(bFillCurve);//全部设置为不填充状态
        }
    }
}
int CLayer::GetFill() {
    int bRes = 0;
    int nLen = m_LayerList.count();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_LayerList[i];
        if (pDraw->GetFill() == 1) {
            return 1;
        }
    }

    return bRes;
}

int CLayer::CalGluePt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList, unsigned char cEnableProcess)
{
    int nErr = 0;
    foreach(auto pDraw, m_LayerList) {
        nErr = pDraw->CalGluePt(dMaxDist, dMinDist, dPointLen, npTotalPoint, pGluePointList, cEnableProcess);
        if (nErr != 0) {
            return nErr;
        }
    }

    return nErr;
}

void CLayer::ClearGluePt()
{
    foreach(auto pDraw, m_LayerList) {
        pDraw->ClearGluePt();
    }
}

int CLayer::CalEquidisPt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList, unsigned char cEnableProcess)
{
    int nErr = 0;
    foreach(auto pDraw, m_LayerList) {
        nErr = pDraw->CalEquidisPt(dMaxDist, dMinDist, dPointLen, npTotalPoint, pGluePointList, cEnableProcess);
        if (nErr != 0) {
            return nErr;
        }
    }
    return nErr;
}

void CLayer::ClearEquidisPt()
{
    foreach(auto pDraw, m_LayerList) {
        pDraw->ClearEquidisPt();
    }
}

void CLayer::CreatProcessData(unsigned char cType)
{
    foreach(auto pDraw, m_LayerList) {
        pDraw->CreatProcessData(cType);
    }
}

void CLayer::ClearProcessData()
{
    foreach(auto pDraw, m_LayerList) {
        pDraw->ClearProcessData();
    }
}

void CLayer::SelDrawPen(int nLayer, QList<CDraw*>& tSelList)
{
    foreach(auto pDraw, m_LayerList) {
        pDraw->SelDrawPen(nLayer, tSelList);
    }
}

/** 当该群组是一个填充类型时，可以调用此函数用于生成一张重叠的位图
 * @brief CLayer::CreatGroupBmp
 */
void CLayer::CreatGroupBmp()
{
}
QImage CLayer::GetGroupImage() {
    CRectEx tRect;
    tRect = CalcRect();
    QPoint cenpt = tRect.CenterPoint();
    if (g_cOrigin == 1 || g_cOrigin == 2) {
        //水平镜像
        XMirror(cenpt.x());
    }
    if (g_cOrigin == 2 || g_cOrigin == 3) {
        //垂直镜像
        YMirror(cenpt.y());
    }
    QImage tImage;// = get_thumbnail(int(tRect.Width()*0.01),int(tRect.Height()*0.01));

    //把图形恢复
    if (g_cOrigin == 1 || g_cOrigin == 2) {
        //水平镜像
        XMirror(cenpt.x());
    }
    if (g_cOrigin == 2 || g_cOrigin == 3) {
        //垂直镜像
        YMirror(cenpt.y());
    }

    return tImage;
}

/** 生成缩略图
 * @brief CLayer::get_thumbnail_demo  获取缩略图
 * @param twidth   缩略图像素宽度
 * @param theight  缩略图像素高度
 * @return         返回生产的QImage图片
 */
QImage CLayer::get_thumbnail(int twidth, int theight, CadPaintPara* paint_para) {
    /******************** 关键位置1：设置缩略图范围 ************************/
    QPoint ptCen;            //单位为微米
    double nPageX;
    double nPageY;
    CalcRect();                                // 获取所有图形外轮廓
    ptCen = m_DrawRect.CenterPoint();            //单位为微米
    nPageX = double(m_DrawRect.Width()) / DATA_UNIT;  //单位被转为了毫米
    nPageY = double(m_DrawRect.Height()) / DATA_UNIT; //单位被转为了毫米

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

    paint_para->m_scale = ratio / DATA_UNIT;
    paint_para->m_transform.reset();
    paint_para->m_transform.scale(paint_para->m_scale, paint_para->m_scale);
    paint_para->m_pen.setWidthF(1 / paint_para->m_scale);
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
    QPainter* _painter = new QPainter();
    QPixmap pic = QPixmap(twidth, theight);
    pic.fill(QColor("#FFFFFF"));
    _painter->begin(&pic);

    /********************** 关键位置2：绘制缩略图的内容 **************************/
    // 绘制刻度尺，网板
    //paint_basic(_painter);
    // 绘制图形数据部分
    _painter->setPen(paint_para->m_pen);
    _painter->setTransform(paint_para->m_transform);

    Draw(_painter, paint_para);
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

    // 将图像写入文件中
    //pic.save("thumbnail.png");
    // 返回图像
    return pic.toImage();
}

void CLayer::SetCrdIndex(unsigned char cCrdIndex)
{
    m_cCrdIndex = cCrdIndex;
    foreach(auto pDraw, m_LayerList) {
        pDraw->SetCrdIndex(cCrdIndex);
    }
}

void CLayer::SetProcessStd(int nIndex, unsigned char cProcessStd)
{
    m_cProcessStd[nIndex] = cProcessStd;
    foreach(auto pDraw, m_LayerList) {
        pDraw->SetProcessStd(nIndex, cProcessStd);
    }
}

void CLayer::HighLightElement(int iElementIndex, int iNodexIndex, QPoint ptCatch)
{
    foreach(auto pDraw, m_LayerList) {
        pDraw->HighLightElement(iElementIndex, iNodexIndex, ptCatch);
    }
}

void CLayer::ClearLeaderLine()
{
    foreach(auto pDraw, m_LayerList) {
        pDraw->ClearLeaderLine();
    }
}

bool CLayer::HasLeadEdges()
{
    for (auto pDraw : m_LayerList)
    {
        if (pDraw->HasLeadEdges())
        {
            return true;
        }
    }

    return false;
}

void CLayer::OperatorLearderLine(int nType)
{
    foreach(auto pDraw, m_LayerList) {
        pDraw->OperatorLearderLine(nType);
    }
}

void CLayer::SetParaLearderLine(FiberLaserTech tLaserTech)
{
    foreach(auto pDraw, m_LayerList) {
        pDraw->SetParaLearderLine(tLaserTech);
    }
}

unsigned int CLayer::setPointStartIndex(unsigned int nPointStartIndex)
{
    int nTmpStartIndex = 0;
    int nTmpEndIndex = 0;
    m_nPointStartIndex = nPointStartIndex;
    nTmpStartIndex = nPointStartIndex;

    int nLen = m_LayerList.count();
    if(nLen!=0){
        nTmpEndIndex = m_LayerList[0]->setPointStartIndex(nTmpStartIndex);
        nTmpStartIndex = nTmpEndIndex;
    }
    m_nPointEndIndex = nTmpEndIndex;
    return m_nPointEndIndex;
}

unsigned int CLayer::getPointStartIndex()
{
    return m_nPointStartIndex;
}

unsigned int CLayer::getPointEndIndex()
{
    return m_nPointEndIndex;
}

void CLayer::setShortBitValue(QString strValueName, char __bit, char __val)
{
    setShortBitValue(strValueName, __bit, __val);
    foreach(auto pDraw, m_LayerList) {
        pDraw->setShortBitValue(strValueName, __bit, __val);
    }
}

void CLayer::setCharBitValue(QString strValueName, char __bit, char __val)
{
    setCharBitValue(strValueName, __bit, __val);
    foreach(auto pDraw, m_LayerList) {
        pDraw->setCharBitValue(strValueName, __bit, __val);
    }
}

void CLayer::setShortValue(QString strValueName, unsigned short value, int nType)
{
    setShortValue(strValueName, value, nType);
    foreach(auto pDraw, m_LayerList) {
        pDraw->setShortValue(strValueName, value, nType);
    }
}

void CLayer::setCharValue(QString strValueName, unsigned char value, int nType)
{
    setCharValue(strValueName, value, nType);
    foreach(auto pDraw, m_LayerList) {
        pDraw->setCharValue(strValueName, value, nType);
    }
}

void CLayer::setFloatValue(QString strValueName, float value, int nType)
{
    setFloatValue(strValueName, value, nType);
    foreach(auto pDraw, m_LayerList) {
        pDraw->setFloatValue(strValueName, value, nType);
    }
}

void CLayer::setIntValue(QString strValueName, int value, int nType)
{
    setIntValue(strValueName, value, nType);
    foreach(auto pDraw, m_LayerList) {
        pDraw->setIntValue(strValueName, value, nType);
    }
}
