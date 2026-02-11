#include "DataBasic/ElementImage.h"

#include "DataBasic/global.h"

#include <DataBasic/CadMath.h>

#include <qdir.h>

ElementImage::ElementImage() {
    m_ElementType = ELEMENT_DIB;
}

ElementImage::~ElementImage() {
    DeleteElement();
}

void ElementImage::DeleteElement()
{
    ElementBase::DeleteElement();
}
void ElementImage::WriteDataFile(QDataStream& dFile)
{
    ElementBase::WriteDataFile(dFile);
    if (g_nWriteVersion >= 1) {
        dFile << m_Image << m_ShowImage;
    }
}
void ElementImage::ReadDataFile(QDataStream& dFile)
{
    ElementBase::ReadDataFile(dFile);
    if (g_nReadVersion >= 1) {
        dFile >> m_Image >> m_ShowImage;
    }
}

void ElementImage::Draw(QPainter* painter, CadPaintPara* pPara)
{
    m_Painter = painter;

    auto rect = CalcRect();
    QRect curRect(rect.Xmin, rect.Ymin, rect.Width(), rect.Height());

    painter->drawImage(curRect, m_ShowImage);
}
void ElementImage::DrawTemplate(QPainter* painter, CadPaintPara* pPara)
{
    m_Painter = painter;
    paint_para = pPara;
}

void ElementImage::DrawFirstPoint(QPainter* painter) {
}

void ElementImage::DrawNumber(QPainter* painter, QString str, CadPaintPara* pPara)
{
    auto rect = CalcRect();
    QPoint pos = pPara->m_transform.map(QPoint(rect.Xmin, rect.Ymin));

    pos.setY(pos.y() - 5);
    pos.setX(pos.x() - 10);
    //MPoint pos = m_BasePointList[0];
    painter->save();        //缓存之前的缩放与平移效果
    painter->resetMatrix(); //将当前的缩放平移矩阵恢复为单位矩阵（可以理解为从微米坐标变成了都是像素坐标）
    painter->drawText(pos, str); //绘制字体
    painter->restore();     //重新使用之前的坐标系，即切换为微米坐标系
}

void ElementImage::DrawNumber_sort(QPainter* painter, QString str, CadPaintPara* pPara)
{
    auto rect = CalcRect();
    QPoint pos = pPara->m_transform.map(QPoint(rect.Xmin, rect.Ymin));

    pos.setY(pos.y() - 5);
    pos.setX(pos.x() - 10);
    //MPoint pos = m_BasePointList[0];
    painter->save();        //缓存之前的缩放与平移效果
    painter->resetMatrix(); //将当前的缩放平移矩阵恢复为单位矩阵（可以理解为从微米坐标变成了都是像素坐标）
    painter->drawText(pos, str); //绘制字体
    painter->restore();     //重新使用之前的坐标系，即切换为微米坐标系
}

void ElementImage::DrawArrow(QPainter* painter, QColor color, CadPaintPara* pPara)
{
}

void ElementImage::DrawSmallImage(QImage& tImage) {
}

void ElementImage::HighLightElement(bool bHighLight, int iNodexIndex, MPoint ptCatch)
{
    ElementBase::HighLightElement(bHighLight, iNodexIndex, ptCatch);
}

//移动绘制
void ElementImage::DrawMove(QPainter* painter, int offsetx, int offsety)
{
    if (offsetx == 0 && offsety == 0)
    {
        return;
    }

    auto rect = CalcRect();
    QRect curRect(rect.Xmin + offsetx, rect.Ymin + offsety, rect.Width(), rect.Height());
    painter->drawImage(curRect, m_ShowImage);
}

//旋转绘制
void ElementImage::DrawRotate(QPainter* painter, int cx, int cy, double angle, bool ccw)
{
    if (abs(angle) < 1e-6)
    {
        return;
    }

    double td = CadMath::RadianToAngle(angle);
    double tAbsd = qAbs(td);
    QImage tImage;
    CRectEx tRect = CalcRect();
    int x = tRect.CenterPoint().x();
    int y = tRect.CenterPoint().y();
    if (tAbsd >= 90 && tAbsd < 180) {
        //与原图相比只旋转90度
        if (angle < 0) {
            tImage = anticlockwise(qAbs(90));
            tRect.Rotate(x, y, CadMath::AngleToRadian(-90));
        }
        else {
            tImage = clockwise(qAbs(qAbs(90)));
            tRect.Rotate(x, y, CadMath::AngleToRadian(90));
        }
    }
    else if (tAbsd >= 180 && tAbsd < 270) {
        if (angle < 0) {
            tImage = anticlockwise(qAbs(180));
            tRect.Rotate(x, y, CadMath::AngleToRadian(-180));
        }
        else {
            tImage = clockwise(qAbs(qAbs(180)));
            tRect.Rotate(x, y, CadMath::AngleToRadian(180));
        }
    }
    else if (tAbsd >= 270 && tAbsd < 360) {
        if (angle < 0) {
            tImage = anticlockwise(qAbs(270));
            tRect.Rotate(x, y, CadMath::AngleToRadian(-270));
        }
        else {
            tImage = clockwise(qAbs(qAbs(270)));
            tRect.Rotate(x, y, CadMath::AngleToRadian(270));
        }
    }
    else if (tAbsd >= 0 && tAbsd < 90) {
        if (angle < 0) {
            tImage = anticlockwise(qAbs(0));
        }
        else {
            tImage = clockwise(qAbs(qAbs(0)));
        }
    }

    tRect.NormalizeRect();
    QRect curRect(tRect.Xmin, tRect.Ymin, tRect.Width(), tRect.Height());
    painter->drawImage(curRect, tImage);
}

/** 顺时针翻转
 * @brief ElementImage::clockwise
 */
QImage ElementImage::clockwise(double dRadian) {
    QMatrix matrix;
    QImage tImage;
    matrix.rotate(dRadian);
    tImage = m_ShowImage.transformed(matrix, Qt::FastTransformation);
    return tImage;
}
/** 逆时针翻转
 * @brief ElementImage::anticlockwise
 */
QImage ElementImage::anticlockwise(double dRadian) {
    QMatrix matrix;
    QImage tImage;
    matrix.rotate(-dRadian);
    tImage = m_ShowImage.transformed(matrix, Qt::FastTransformation);
    return tImage;
}

//缩放绘制
void ElementImage::DrawDrag(QPainter* painter, double ratiox, double ratioy, int cx, int cy)
{
    double tol = 1e-6;
    if (abs(ratiox - 1.0) < tol && abs(ratioy - 1.0) < tol)
    {
        return;
    }

    auto rect = CalcRect();
    int tx = int((rect.Xmax - cx) * ratiox);
    int ty = int((rect.Ymax - cy) * ratioy);

    QRect curRect(rect.Xmin, rect.Ymin, tx, ty);

    painter->drawImage(curRect, m_ShowImage);
}

void ElementImage::DrawGluePoint(QPainter* painter, CadPaintPara* pPara)
{
}

//统计
CRectEx ElementImage::CalcRect(int nType)
{
    if (m_elementRect.has_value())
    {
        return m_elementRect.value();
    }

    CRectEx tRect;

    return tRect;
}

void ElementImage::SetDrawPen(QString strPen, short nLayer)
{
    m_cLayer = nLayer;
    m_crColor = QColor(strPen);
}
//判断方框是否在曲线内部
bool ElementImage::IsIncludeRect(CRectEx& tRect)
{
    bool bRes = false;

    return bRes;
}

//判断点是否再闭合曲线内
bool ElementImage::IsPtInCurve(MPoint point)
{
    bool bRes = false;

    auto rect = CalcRect();
    bRes = rect.PtInRect(point.toPoint());

    return bRes;
}

/**
 * @brief Curve::IsPtOnCurve 判断点是否再曲线上
 * @param point 用于判断的目标点
 * @param ppt
 * @return 0.不在曲线上  1.在曲线上
 */
int ElementImage::IsPtOnCurve(MPoint point, MPoint& ppt)
{
    int nRes = -1;

    return nRes;
}//随机取一个节点
MPoint ElementImage::GetRandPoint() {
    MPoint pt;

    return pt;
}

//判断鼠标是否点击在节点上,参数2.图形内图元索引，3.图元内节点索引
bool ElementImage::IsRectSelDrawNode(CRectEx rcSel, int& nPtIndex)
{
    bool bRes = false;

    return bRes;
}

/** 获取曲线长度
 * @brief ElementImage::GetLength
 * @return
 */
unsigned int ElementImage::GetLength()
{
    unsigned int nLength = 0;

    return nLength;
}

//变换(平移、旋转、缩放、镜向)
void ElementImage::TransMove(int offsetx, int offsety)
{
    if (offsetx == 0 && offsety == 0)
    {
        return;
    }

    auto rect = CalcRect();

    rect.Xmin += offsetx;
    rect.Xmax += offsetx;
    rect.Ymin += offsety;
    rect.Ymax += offsety;

    m_elementRect = rect;

    //SetShowImage(m_Image);

    m_elementRect.reset();
    CalcRect();
}
void ElementImage::TransDrag(double ratiox, double ratioy, int x, int y)
{
    double tol = 1e-6;
    if (abs(ratiox - 1.0) < tol && abs(ratioy - 1.0) < tol)
    {
        return;
    }

    auto rect = CalcRect();

    rect.Xmax = int((rect.Xmax - x) * ratiox + x);
    rect.Ymax = int((rect.Ymax - y) * ratioy + y);

    m_elementRect = rect;

    SetShowImage(m_Image);

    m_elementRect.reset();
    CalcRect();
}

void ElementImage::TransRotate(int cx, int cy, double angle, bool ccw)
{
    double tol = 1e-6;
    if (abs(angle) < tol)
    {
        return;
    }

    double td = CadMath::RadianToAngle(angle);
    double tAbsd = qAbs(td);
    tAbsd += 0.001;
    QImage tImage;

    auto tRect = CalcRect();
    int x = tRect.CenterPoint().x();
    int y = tRect.CenterPoint().y();

    if (tAbsd >= 90 && tAbsd < 180) {
        //与原图相比只旋转90度
        if (angle < 0) {
            tImage = anticlockwise(qAbs(90));
            tRect.Rotate(x, y, CadMath::AngleToRadian(-90));
        }
        else {
            tImage = clockwise(qAbs(qAbs(90)));
            tRect.Rotate(x, y, CadMath::AngleToRadian(90));
        }
    }
    else if (tAbsd >= 180 && tAbsd < 270) {
        if (angle < 0) {
            tImage = anticlockwise(qAbs(180));
            tRect.Rotate(x, y, CadMath::AngleToRadian(-180));
        }
        else {
            tImage = clockwise(qAbs(qAbs(180)));
            tRect.Rotate(x, y, CadMath::AngleToRadian(180));
        }
    }
    else if (tAbsd >= 270 && tAbsd < 360) {
        if (angle < 0) {
            tImage = anticlockwise(qAbs(270));
            tRect.Rotate(x, y, CadMath::AngleToRadian(-270));
        }
        else {
            tImage = clockwise(qAbs(qAbs(270)));
            tRect.Rotate(x, y, CadMath::AngleToRadian(270));
        }
    }
    else if (tAbsd >= 0 && tAbsd < 90) {
        if (angle < 0) {
            tImage = anticlockwise(qAbs(0));
        }
        else {
            tImage = clockwise(qAbs(qAbs(0)));
        }
    }

    tRect.NormalizeRect();
    m_elementRect = tRect;
    m_Image = tImage;

    SetShowImage(m_Image);

    m_elementRect.reset();
    CalcRect();
}

void ElementImage::TransDir()
{
}

void ElementImage::SetShowImage(QImage& tImage) {
    //根据像素毫米量，计算当前显示时的分辨率
    //逻辑单位
    auto rect = CalcRect();
    QPoint minPt = rect.MinPoint();
    QPoint maxPt = rect.MaxPoint();

    //获取设备单位
    QPoint minDevPt = paint_para->m_transform.map(minPt);
    QPoint maxDevPt = paint_para->m_transform.map(maxPt);
    int nDevWidth = maxDevPt.x() - minDevPt.x();
    int nDevHeight = maxDevPt.y() - minDevPt.y();

    int nPixWidth = m_Image.width();
    int nPixHeight = m_Image.height();

    double ratioX = double(nDevWidth) / double(nPixWidth);
    double ratioY = double(nDevHeight) / double(nPixHeight);
    ratioX = qAbs(ratioX);
    ratioY = qAbs(ratioY);
    QSize size = QSize(m_Image.width() * ratioX, m_Image.height() * ratioY);
    if (ratioX < 0.8 && ratioY < 0.8 && ratioX>0.01 && ratioY>0.01) {
        m_ShowImage = m_Image.scaled(size.width(), size.height(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    if (ratioX >= 0.8 && ratioY >= 0.8) {
        m_ShowImage = m_Image;
    }
}
int ElementImage::mousePressEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
    QPoint point = paint_para->m_transform.inverted().map(event->pos());

    return 0;
}

int ElementImage::mouseMoveEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
    QPoint curPos = paint_para->m_transform.inverted().map(event->pos());

    return 0;
}

int ElementImage::mouseReleaseEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) {
    Q_UNUSED(event)
        this->m_bFinished = true;
    return 0;
}

void ElementImage::wheelEvent(QWheelEvent* event, MPoint ptLogic)
{
}

int ElementImage::IsLineCrossCurve(CLineEx line) {
    int bRes = -1;

    return  bRes;
}

int ElementImage::CatchOnElement(CRectEx rt, QTransform screenTrans, MPoint* ptCross)
{
    int iPtIndex = -1;
    return iPtIndex;
}

void ElementImage::Load(QString str)
{
    // 读入图像，判断读入是否成功
    std::string path = str.toLocal8Bit().toStdString();

    m_Image.load(str);

    if (g_nOrigin == 1) {
        m_Image = m_Image.mirrored(true, false);
    }
    else if (g_nOrigin == 2) {
        m_Image = m_Image.mirrored(true, true);
    }
    else if (g_nOrigin == 3) {
        m_Image = m_Image.mirrored(false, true);
    }

    int nPos = str.size() - (str.lastIndexOf("/") + 1);
    QString strName = str.right(nPos);
    QString strPath = QDir::currentPath() + "/";
    m_strFile = strPath + strName;
    QFile::copy(str, m_strFile);
    //这里读取
//    m_SrcImage = imread(path);
//    if (m_SrcImage.empty())
//    {
//        return ;
//    }

//    if(m_SrcImage.channels() == 4)
//        cvtColor(m_SrcImage,m_SrcImage,COLOR_RGBA2RGB);

    //还有这个转换函数
//    CVisionFunc::MattoQImage(m_SrcImage, m_Image);

//    m_Image.load(str);
    double nDPI = 254.0;//每英寸254个点，一英寸25.4mm
    m_nDPI = nDPI;
    double nWidth = m_Image.width();
    double nHeight = m_Image.height();

    CRectEx rect;

    rect.Xmin = 0;
    rect.Ymin = 0;
    rect.Xmax = int(nWidth * DATA_UNIT * (25.4 / nDPI));
    rect.Ymax = int(nHeight * DATA_UNIT * (25.4 / nDPI));

    m_elementRect = rect;

    SetShowImage(m_Image);
}

QSize ElementImage::SetImageSize(const QSize image, int w, int h)
{
    double width, height;

    double setWidth = (double)w;
    double setHeight = (double)h;
    // 缩放图片尺寸以适应屏幕大小
    double imageWidth = (double)image.width();
    double imageHeight = (double)image.height();

    if (setWidth / imageWidth <= setHeight / imageHeight) {
        width = imageWidth * (setWidth / imageWidth);
        height = imageHeight * (setWidth / imageWidth);
    }
    else {
        width = imageWidth * (setHeight / imageHeight);
        height = imageHeight * (setHeight / imageHeight);
    }

    return QSize((int)width, (int)height);
}

MPoint ElementImage::GetFirstPoint() const
{
    CRectEx rect;

    if (m_elementRect.has_value())
    {
        rect = m_elementRect.value();
    }

    return MPoint(rect.Xmin, rect.Ymin);
}

MPoint ElementImage::GetLastPoint() const
{
    CRectEx rect;

    if (m_elementRect.has_value())
    {
        rect = m_elementRect.value();
    }

    return MPoint(rect.Xmin, rect.Ymin);
}

void ElementImage::SetFirstPoint(MPoint pt)
{
}

void ElementImage::SetLastPoint(MPoint pt)
{
}

double ElementImage::GetCurveLen() const
{
    double sumLen = 0;

    return sumLen;
}

int ElementImage::GetCurvePulLen(double dPul) const
{
    return 0;
}

void ElementImage::XMirror(int x) {
    m_Image = m_Image.mirrored(true, false);
    SetShowImage(m_Image);
}

void ElementImage::YMirror(int y) {
    m_Image = m_Image.mirrored(false, true);
    SetShowImage(m_Image);
}

void ElementImage::XMirrorLayer(int x, unsigned char cLayer)
{
    if(m_cLayer!=cLayer){
        return;
    }
    m_Image = m_Image.mirrored(true, false);
    SetShowImage(m_Image);
}

void ElementImage::YMirrorLayer(int y, unsigned char cLayer)
{
    if(m_cLayer!=cLayer){
        return;
    }
    m_Image = m_Image.mirrored(false, true);
    SetShowImage(m_Image);
}

QImage ElementImage::toGray()
{
    int height = m_Image.height();
    int width = m_Image.width();
    QImage ret(width, height, QImage::Format_Indexed8);
    ret.setColorCount(256);
    for (int i = 0; i < 256; i++) {
        ret.setColor(i, qRgb(i, i, i));
    }
    switch (m_Image.format()) {
    case QImage::Format_Indexed8:
        for (int i = 0; i < height; i++) {
            const uchar* pSrc = (uchar*)m_Image.constScanLine(i);
            uchar* pDest = (uchar*)ret.scanLine(i);
            memcpy(pDest, pSrc, width);
        }
        break;
    case QImage::Format_ARGB32_Premultiplied:
        for (int i = 0; i < height; i++) {
            const QRgb* pSrc = (QRgb*)m_Image.constScanLine(i);
            uchar* pDest = (uchar*)ret.scanLine(i);
            for (int j = 0; j < width; j++) {
                pDest[j] = qGray(pSrc[j]);
            }
        }
        break;
    }
    return ret;
}

ElementBase* ElementImage::Clone(void)
{
    ElementImage* pBase = new ElementImage();
    pBase->m_Image = m_Image;
    pBase->m_elementRect = m_elementRect;
    pBase->m_ElementType = m_ElementType;

    pBase->cloneLeadIn(this);
    pBase->cloneLeadOut(this);

    return (ElementBase*)pBase;
}

int ElementImage::GetAllPoint(QList<MPoint>& tPtList)
{
    int nLen = 0;

    return  nLen;
}

int ElementImage::GetCatchPoint(QList<MPoint>& tPtList)
{
    int nLen = 0;
    return  nLen;
}

int ElementImage::GetAllFeedPoint(QList<MPoint>& tPtList, QList<int>& tFlagList)
{
    return 0;
}
int ElementImage::GetAllFeedPoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList)
{
    return 0;
}

int ElementImage::GetAllGluePoint(QList<GluePoint>& tPtList)
{
    int nLen = m_ComparePoint.count();
    for (int i = 0; i < nLen; i++) {
        tPtList.append(m_ComparePoint[i]);
    }
    return nLen;
}

int ElementImage::GetAllGluePoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList)
{
    return 0;
}

int ElementImage::GetAllGluePoint_2(QList<GluePoint>& tPtList)
{
    return 0;
}

void ElementImage::ShowEditPoint(int nWidth)
{
    //m_nCurMouseHoverIndex = nPtIndex;
}

void ElementImage::SelEditPoint()
{
    //m_nCurMousePressIndex = nPtIndex;
}

void ElementImage::MoveEditPoint(int nPtIndex, MPoint ptNew)
{
}

void ElementImage::AddEditPoint(int nPtIndex)
{
}

void ElementImage::DeleteEditPoint(int nPtIndex)
{
}

MPoint ElementImage::GetPoint(int nPtIndex)
{
    MPoint pt;

    return pt;
}

void ElementImage::AddPoint(MPoint pt)
{
}
/**
 * @brief ElementImage::GetEditPoint
 * @param tPtList 被编辑的节点坐标
 * @return  节点数量
 */
int ElementImage::GetEditPoint(QList<MPoint>& tPtList)
{
    int nLen = m_listHoverPtIndex.count();
    for (int i = 0; i < nLen; i++) {
        //tPtList.append(m_BezierPoints[m_listPtIndex[i]]);
    }
    return nLen;
}

int ElementImage::SetEditPointTechInfo(int nValue, int nIndex)
{
    int nLen = m_listPressPtIndex.count();
    for (int i = 0; i < nLen; i++)
    {

    }
    return nLen;
}

int ElementImage::ResetAllPointTechInfo(int nValue, int nIndex)
{
    return 0;
}

//修改起点
bool ElementImage::ModifyStartPoint(CRectEx& rcSel, MPoint logicPt)
{
    bool bRes = false;

    return bRes;
}

int ElementImage::BreakLine(CRectEx& rcSel, MPoint logicPt)
{
    int bRes = false;

    return bRes;
}

//设置坐标系参数
void ElementImage::SetPaintPara(CadPaintPara* pPara)
{
    paint_para = pPara;
    SetShowImage(m_Image);
    ElementBase::SetPaintPara(pPara);
}

//平滑功能
void ElementImage::ElementSmooth() {
}

//判断图形是否为空
bool ElementImage::IsCurveEmpty() {
    bool bRes = true;
    bRes = false;
    return bRes;
}
//判断曲线选向(-1:顺时针1:逆时针0:无法判断方向)
int ElementImage::GetCurveDir() {
    int nRes = 0;

    return nRes;
}

ElementBase* ElementImage::GetAvoidCurve(CLineEx tline, QString& strErr)
{
    return nullptr;
}

bool ElementImage::isRectValid()
{
    if (!m_elementRect.has_value())
    {
        return false;
    }

    auto rect = CalcRect();
    return rect.isValid();
}

int ElementImage::getDirty() const
{
    return m_bDirty;
}

void ElementImage::setDirty(bool dirty)
{
    m_bDirty = dirty;
}

void ElementImage::SetSelected(bool bSel)
{
    m_bSelected = bSel;
}

unsigned int ElementImage::setPointStartIndex(unsigned int nPointStartIndex)
{
    m_nPointStartIndex = nPointStartIndex;

    return m_nPointEndIndex;
}

unsigned int ElementImage::getPointStartIndex()
{
    return m_nPointStartIndex;
}

unsigned int ElementImage::getPointEndIndex()
{
    return m_nPointEndIndex;
}

void ElementImage::length_adjust(QString type, int length)
{
}

int ElementImage::GetTotalDrawNum()
{
    return 0;
}

int ElementImage::CalGluePt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList)
{
    int nRes = 0;

    return nRes;
}
