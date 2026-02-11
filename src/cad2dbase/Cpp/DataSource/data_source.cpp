#include "data_source.h"

#include <QFileDialog>
#include <QCoreApplication>

#include <DataAlgorithm/ContourHierarchy.h>
#include <DataAlgorithm/PolygonSplitAlgo.h>
#include <DataAlgorithm/BusinessUtility.h>
#include <DataAlgorithm/curveOptimization.h>
#include <DataBasic/CadMath.h>
#include "DataAlgorithm/FillAlg.h"
#include "DataAlgorithm/clipper2/clipper.h"
#include "DataBasic/ElementImage.h"
#include "DataBasic/ElementText.h"
#include "DataBasic/ElementEllipse.h"
#include "DataBasic/ElementPoint.h"
#include "DataBasic/ElementSpline.h"
#include "DataBasic/CSortFunc.h"

#include "DataBasic/global.h"
#include <qmath.h>
#include <QThread>
#include <cmath>
#include "enhanced_logging.h"

QList<CDraw*> m_ClipList;//剪切数据
QMutex m_MutexClip;
int m_ViewType = VIEWTYPE_SEL;  //标记鼠标操作模式  0.选择模式  1.绘图模式  2.拖动画布模式  3.节点编辑模式  4.视觉操作模板模式
int m_ViewType_tmp = VIEWTYPE_SEL;  //记录鼠标中键操作时临时被修改的鼠标模式
QString  m_ViewSubType = OP_SEL_NULL;     //记录绘制的类型
CadColor m_CadColor;

// 全局变量：记录 source_lock/unlock 调用次数
QMap<QString, int> g_mutexCallCountMap;

DataSource::DataSource(QString id, QString module_id)
{
    _id = id;
    qDebug() << "DataSource Construct" << _id;
    paint_para = new CadPaintPara(module_id + id);
    m_pLayerInfo = new LayerInfo();

    //初始化绘制相关参数
    m_ViewType = VIEWTYPE_SEL; //将鼠标操作初始化为选择模式
    m_tCurve = nullptr;
    m_ViewSubType = OP_SEL_NULL;
    m_clrCurSel = "#000000";
    m_pCurDraw = nullptr;

    // 注册图元类型
    m_curve_type[OP_POLYLINE] = new ElementPolyline();//多边形 折线
    m_curve_type[OP_SPLINE] = new ElementSpline();//样条曲线
    m_curve_type[OP_RECTANGLE] = new ElementPolyline();//矩形
    m_curve_type[OP_SQUARE] = new ElementPolyline();//正方形
    m_curve_type[OP_POLYGON] = new ElementPolyline();//多边形
    m_curve_type[OP_ELLIPSE] = new ElementEllipse();//椭圆
    m_curve_type[OP_CIRCLE] = new ElementCircle();//正圆
    m_curve_type[OP_3PT_ARC] = new ElementArc();//3点圆弧
    m_curve_type[OP_SCAN_ARC] = new ElementArc();//扫描圆弧
    m_curve_type[OP_POINT] = new ElementPoint();//点
    m_curve_type[OP_LINE] = new ElementPolyline();//直线  只能 横向 或垂直
    m_curve_type[OP_SINGLE_LINE] = new ElementPolyline();//一个Curve存放一条直线
    m_curve_type[OP_IMAGE] = new ElementImage();
    m_curve_type[OP_TEXT] = new ElementText();
}

DataSource::~DataSource()
{
    //内存资源统一在子类里注销

//    RemoveAllElement();
    delete paint_para;
    delete m_pLayerInfo;
    paint_para = nullptr;
    m_pLayerInfo = nullptr;

    qDebug() << "DataSource Release" << _id;
}

/**通过缩放平移，将幅面外框放到正中间
 * @brief CadMgr2D::init_breadth
 */
void DataSource::init_breadth() {
    //vlog("初始化幅面");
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
    // 计算偏移
    double x_offset = (DATA_UNIT / 2) * (_width + 15) / ratio - ptCen.x();
    double y_offset = (DATA_UNIT / 2) * (_height - 15) / ratio - ptCen.y();
    paint_para->m_transform.translate(x_offset, y_offset);

    paint_para->m_mirror = m_nOrigin;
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
    m_nEnableCreatGridPt = 1;
}

/** 显示所有cad数据范围
 * @brief CadMgr2D::init_drawView
 */
void DataSource::init_drawView() {
    if (m_DrawList.size() == 0)
    {
        LOG_WARNING("m_DrawList is empty in init_drawView");
        init_breadth();
        return;
    }
    CalDrawRect();
    QPoint ptCen = m_DrawRect.CenterPoint();
    double nPageX = double(m_DrawRect.Width()) / DATA_UNIT;
    double nPageY = double(m_DrawRect.Height()) / DATA_UNIT;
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

    //ClearAllSelect();
}

/** 将已选择的图形显示到中间
 * @brief CadMgr2D::init_selectView
 */
void DataSource::init_selectView() {
    if (m_SelList.size() == 0) {
        init_drawView();
        return;
    }

    CalSelectRect();

    QPoint ptCen = m_SelRect.CenterPoint();
    double nPageX = double(m_SelRect.Width()) / DATA_UNIT;
    double nPageY = double(m_SelRect.Height()) / DATA_UNIT;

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
 * @brief CadMgr2D::init_rectView
 */
void DataSource::init_rectView(CRectEx trc) {
    trc.NormalizeRect();

    QPoint ptCen = trc.CenterPoint();
    double nPageX = double(trc.Width()) / DATA_UNIT;
    double nPageY = double(trc.Height()) / DATA_UNIT;

    if (nPageX <= 0.001) {
        return;
    }
    if (nPageY <= 0.001) {
        return;
    }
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
}

/** 删除所有图元
 * @brief CadMgr2D::RemoveAllElement
 * @param nMode 0.包括清除 用于创建Element的原数据  1.只清除Cad
 */
void DataSource::RemoveAllElement(int nMode) {
    ClearAllSelect();
    //删除CAD数据
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("RemoveAllElement");//lxz
    foreach(const CDraw * pcurve, m_DrawList) {
        delete pcurve;
        pcurve = nullptr;
    }

    m_DrawList.clear();
    foreach(const CDraw * pcurve, m_SortList) {
        delete pcurve;
        pcurve = nullptr;
    }

    m_SortList.clear();

    if (nMode == 0) {
        // 删除图元类型数据
        QList<ElementBase*> list = m_curve_type.values();
        foreach(ElementBase * basecurve, list) {
            delete basecurve;
            basecurve = nullptr;
        }
        m_curve_type.clear();
    }

    //source_unlock("RemoveAllElement");//lxz
}

void DataSource::RemoveAllCadData()
{
    LOG_INFO(QString("m_DrawList count = %1").arg(m_DrawList.count()).toStdString());

    ClearAllSelect();
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("RemoveAllCadData");//lxz

    //删除CAD数据
    if (m_DrawList.count() > 0) {
        foreach(const CDraw * pcurve, m_DrawList) {
            delete pcurve;
            pcurve = nullptr;
        }
        m_DrawList.clear();
    }
    if (m_SortList.count() > 0) {
        foreach(const CDraw * pcurve, m_SortList) {
            delete pcurve;
            pcurve = nullptr;
        }
        m_SortList.clear();
    }
    //source_unlock("RemoveAllCadData");//lxz
}

void DataSource::RemoveAllRedo()
{
    QDir dir;
    if (!dir.exists(m_strAddDoDir)) {
        dir.mkdir(m_strAddDoDir);
    }
    QString curPath = m_strAddDoDir + "/";
    QString fileName;

    QStringList strlist = get_all_file(curPath, "yzt");
    int nLen = strlist.count();
    m_nCurStepIndex = 0;
    //如果文件数量大于m_nCurStepIndex时，添加了新的动作，需要把后面较大的文件都删除
    for (int i = 0; i < nLen; i++) {
        QString strFleIndex = strlist[i].remove(".yzt");
        int nFileIndex = strFleIndex.toInt();
        if (nFileIndex >= m_nCurStepIndex) {
            QFile::remove(curPath + strlist[i] + ".yzt");
        }
    }
}

/** 清除指定被选图形，不注销内存，只去掉选中链表节点，不会影响CAD主链表数据
 * @brief CadMgr2D::ClearSelectDraw
 * @param pDraw 指向待删除选中状态的节点，用于取消选中某个图元
 */
void DataSource::ClearSelectDraw(CDraw* pDraw)
{
    if (NULL == pDraw) {
        return;
    }

    bool bRes = m_SelList.removeOne(pDraw);//删除链表里与参数相等的节点
    if (bRes)
        pDraw->SetSelected(false);

    CalSelectRect();
}

/** 清除所有被选图形，只删除选中链表节点，不影响CAD主链表数据
 * @brief CadMgr2D::ClearAllSelect
 */
void DataSource::ClearAllSelect(int nClearQml)
{
    //QMutexLocker locker(&_sourct_mutex);
    //source_lock("ClearAllSelect");//lxz

    int nLen = m_SelList.size();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_SelList[i];
        if (pDraw)
        {
            pDraw->SetSelected(false);
        }
    }

    m_SelList.clear();

    if (nClearQml == 1) {
        //emit m_trans->layer_clearall_select();
    }

    CalSelectRect();

    //source_unlock("ClearAllSelect");//lxz
}

void DataSource::SelectInvert()
{
    /*QList<CDraw*> tDrawList;
    foreach(auto pDraw, m_DrawList) {
        if (pDraw->isSelected() == false) {
            tDrawList.append(pDraw);
        }
    }
    ClearAllSelect();
    foreach(auto pDraw, tDrawList) {
        AddSelectDraw(pDraw);
    }*/

    for (int i = 0; i < m_DrawList.count(); i++)//反选lxz,精简代码逻辑，省去内存分配和释放，节约遍历时间
    {
        if (m_DrawList.at(i)->isSelected() == false)
        {
            AddSelectDraw(m_DrawList.at(i));
        }
        else
        {
            m_DrawList.at(i)->SetSelected(false);
        }
    }

    CalSelectRect();
    SetCheckDrawType();

    //foreach(auto pdraw, tDrawList)//lxz
    //{
    //    delete pdraw;
    //    pdraw = nullptr;
    //}
    //tDrawList.clear();
}

/** 选择全图所有图形
 * @brief DataSource::SelectAll
 */
void DataSource::SelectAll()
{
    ClearAllSelect();
    foreach(auto pDraw, m_DrawList) {
        if (pDraw->isSelected() == false) {
            AddSelectDraw(pDraw);
        }
    }
    CalSelectRect();
    SetCheckDrawType();
}

void DataSource::SelectSimilar()
{
    QList<CDraw*> tDrawList;
    uint64_t count = 0;
    uint64_t selId = UINT64_MAX;
    foreach(auto pDraw, m_DrawList) {
        if (selId == UINT64_MAX)
        {
            if (pDraw->isSelected()) {
                selId = count;
            }
        }
        tDrawList.append(pDraw);
        ++count;
    }
    CurveOptm cvoptm;
    cvoptm.ISelectSimilar(selId, tDrawList);

    uint64_t progress = 0;
    QList<uint64_t> ids;
    while (true) {
        progress = cvoptm.ISelectSimilarProgress(ids);
        if (progress <= 100)
        {
            //显示进度条
        }
        else
        {
            break;
        }
        QThread::msleep(20);
    }

    ClearAllSelect();
    count = 0;
    qDebug() << "------ 选择相似结果 ------";
    foreach(auto tDraw, m_DrawList) {
        if (ids.isEmpty()) break;
        if (count == ids[0])
        {
            qDebug() << "id: " << count;
            AddSelectDraw(tDraw);
            ids.pop_front();
        }
        ++count;
    }
    CalSelectRect();
}

void DataSource::SelectUnClose()
{
    ClearAllSelect();
    foreach(auto pDraw, m_DrawList) {
        if (pDraw->IsClosed() == false) {
            AddSelectDraw(pDraw);
        }
    }
    CalSelectRect();
    SetCheckDrawType();
}

/** 清除所有剪切板内的图元
 * @brief CadMgr2D::RemoveClipElement
 */
void DataSource::RemoveClipElement(void)
{
    DeleteClipList();
}

/** 增加被选图形
 * @brief DataSource::AddSelectDraw
 * @param pDraw 待加入选中链表的节点
 */
void DataSource::AddSelectDraw(CDraw* pDraw)
{
    if (NULL == pDraw || pDraw->m_bVisible == 0)
    {
        if (!pDraw) {
            LOG_WARNING("pDraw is null in AddSelectDraw");
        }
        return;
    }

    pDraw->SetSelected(true);

    if (DRAWTYPE_GROUP == pDraw->getDrawType())
    {
        CGroup* pGroup = (CGroup*)pDraw;
        pGroup->SetSelected(true);
    }
    else if (DRAWTYPE_PIECE == pDraw->getDrawType()) {
        CPiece* pPiece = (CPiece*)pDraw;
        pPiece->SetSelected(true);
    }

    m_SelList.append(pDraw);
}

/** 图元处理，进行new对象或者delete对象
 * @brief CadMgr2D::graph_handle
 * @param cmd
 * @param strType
 */
void DataSource::graph_handle(QString cmd, QString strType, int nDrawUseLargeLayer, int nPos) {
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("graph_handle");//lxz
    if (cmd == "new") {
        Curve* pCurve = new Curve();
        pCurve->m_bFinished = false;
        m_pCurDraw = (CDraw*)pCurve;
        int nCurLayer = m_nCurLayer;
        if (nDrawUseLargeLayer == 0) {
            nCurLayer = m_nCurLayer;
        }
        else {
            nCurLayer = 1;
        }
        QColor crColor = m_CadColor.GetCadColor(nCurLayer);
        pCurve->setLayer(nCurLayer);
        m_pCurDraw->SetDrawPen(crColor.name(), nCurLayer);
        //从图层配置文件获取到当前记录的是哪一个工艺类型

        //pCurve->SetTechName(m_strTechName);
        if (nPos == 0) {
            m_DrawList.append(pCurve);
        }
        else if (nPos == 1) {
            AppendClip(pCurve);
        }
        m_pCurDraw->setDrawType(DRAWTYPE_CURVE);

        if (strType == OP_POINT) {
            pCurve->setDrawType(DRAWTYPE_POINT);
        }
        else if (strType == OP_IMAGE)
            m_pCurDraw->setDrawType(DRAWTYPE_DIB);
        else if (strType == OP_TEXT) {
            m_pCurDraw->setDrawType(DRAWTYPE_TEXT);
            if (m_nTextLayerType == 0) {//文字使能打标图层
                crColor = m_CadColor.GetCadColor(m_nTextDefaultLayer);

                pCurve->setLayer(m_nTextDefaultLayer);
                nCurLayer = m_nTextDefaultLayer;

                m_pCurDraw->SetDrawPen(crColor.name(), nCurLayer);
            }
        }
        else if (strType == OP_CIRCLE) {
            m_pCurDraw->setDrawType(DRAWTYPE_CIRCLE);
        }
        else if (strType == OP_ELLIPSE) {
            m_pCurDraw->setDrawType(DRAWTYPE_ELLIPSE);
        }

        m_ViewSubType = strType;
        if (true)
        {
            if (m_curve_type.contains(m_ViewSubType))
            {
                // 在最后一个图元里新建一个基础数据
                CDraw* pDraw = nullptr;
                if (nPos == 0) {
                    pDraw = m_DrawList.last();
                }
                else if (nPos == 1) {
                    pDraw = m_ClipList.last();
                }
                pCurve = (Curve*)pDraw;

                //新建一个Element数据对象
                pCurve->append(m_curve_type[m_ViewSubType]->New());
                // 记录临时的参数变量
                m_tCurve = pCurve->last();
                m_tCurve->setColor(pCurve->getColor());
                m_tCurve->setLayer(pCurve->getLayer());
                m_tCurve->SetDrawPen(pCurve->getColor().name(), pCurve->getLayer());
                pCurve->SetPaintPara(paint_para);
            }
            else {
                //elog(tr("尝试插入一个错误图元基础数据:%1").arg(m_ViewSubType));
                m_tCurve = nullptr;
            }
        }
        updateLayerList();
    }
    //source_unlock("graph_handle");//lxz
}

/** 新建图元时传递参数专用 把参数从pSrc指向的图元复制一份到pDest指向的图元
 * @brief CadMgr2D::NewCurvePara
 * @param pSrc
 * @param pDest
 */
void DataSource::NewCurvePara(CDraw* pSrc, CDraw* pDest)
{
    pDest->m_bFinished = pSrc->m_bFinished;               //鼠标操作结束的标志量
    pDest->SetSelected(pSrc->isSelected());				//是否选中
    pDest->setLayer(pSrc->getLayer());				//图层序号
    pDest->setColor(pSrc->getColor());              //曲线颜色
    pDest->m_strTechName = pSrc->m_strTechName;          //记录当前图元工艺类型
}

/** m_DrawList增加节点
 * @brief CadMgr2D::AddDrawElement
 * @param pDraw
 */
void DataSource::AddDrawElement(CDraw* pDraw)
{
    QImage tImage;
    pDraw->DrawSmallImage(tImage);
    AppendDrawListNode(pDraw);
}

/** 删除选中图，注销内存，并清空选中链表,同时注销CAD主链表标记被选中的节点内存
 * @brief CadMgr2D::DeleteSelDraw
 */
void DataSource::DeleteSelDraw()
{
    LOG_INFO(QString("m_DrawList count = %1, m_SelList count = %2")
        .arg(m_DrawList.count()).arg(m_SelList.count()).toStdString());
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("DeleteSelDraw");//lxz

    for (int i = m_DrawList.size() - 1;i >= 0;i--)//lxz delete
    {
        CDraw* pdraw = m_DrawList.at(i);
        if (pdraw->isSelected())
        {
            m_DrawList.removeAt(i);
            delete pdraw;
            pdraw = nullptr;
        }
    }

    m_SelList.clear();

    /*  lxz 优化不必要的过程
    QList<CDraw*> selectedList;
    QList<CDraw*> unSelectedList;
    foreach(auto pDraw, m_DrawList) {
        if (!pDraw) {
            LOG_WARNING("pDraw is null in m_DrawList");
            continue;
        }
        if (pDraw->isSelected() == true) {
            selectedList.append(pDraw);
        }
        else {
            unSelectedList.append(pDraw);
        }
    }

    m_DrawList.clear();
    m_SelList.clear();

    foreach(auto tDraw, unSelectedList) {
        m_DrawList.append(tDraw);
    }

    foreach(auto tDraw, selectedList) {
        delete tDraw;
        tDraw = nullptr;
    }

    foreach(auto tDraw, unSelectedList) {
        delete tDraw;
        tDraw = nullptr;
    }

    unSelectedList.clear();
    selectedList.clear();
    //source_unlock("DeleteSelDraw");//lxz
    */
    ClearAllSelect();

    //updateObjList();
}

void DataSource::DeleteSelDrawPoint()
{
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("DeleteSelDraw");//lxz
    if (ElementBase::GetEnableEditPoint() == 1) {
        foreach(auto pDraw, m_DrawList) {
            if (pDraw->isSelected() == true) {
                if (pDraw->getDrawType() == DRAWTYPE_CURVE) {
                    Curve* pCurve = (Curve*)pDraw;
                    pCurve->DeleteSelCurvePoint();
                }
            }
        }
    }
    //source_unlock("DeleteSelDraw");//lxz
}

QString DataSource::WriteFileAs()
{
    QString filepath = "";
    if (m_DrawList.isEmpty()) {
        //show_warning_mesgbox(tr("Save File"), tr("Error: Empty file."));
        return filepath;
    }

    foreach(auto pDraw, m_DrawList) {
        AddSelectDraw(pDraw);
    }

    //dlog("另存dxf文件");
    QFile file;
    //QString currentname = get_ini_para("m_strCurCadName").toString();
    filepath = QFileDialog::getSaveFileName(nullptr, tr("Save File"), "", tr("DXF file(*.dxf);;PLT file(*.plt);;YZT file(*.yzt);;NC file(*.nc)"));
    ClearAllSelect();

    return filepath;
}

/** 把数据写到对应文件路径
 * @brief CadMgr2D::WriteDataFile
 * @param strPath 文件目录
 */
qint64 DataSource::WriteDataFile(QString strPath)
{
    if (true == ElementBase::GetAlgorithmRunStd()) return 0;
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("WriteDataFile");//lxz

    // 打开一个文件，不存在则直接创建
    //    QFile file(QDir::currentPath()+"/temp.dat");
    QFile file(strPath);
    file.open(QIODevice::WriteOnly | QIODevice::Truncate);//Truncate表示清空文件再写入
    QDataStream out(&file);

    int nLen = m_DrawList.count();
    out << nLen;
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_DrawList[i];
        if (!pDraw)
        {
            continue;
        }

        out << pDraw->getDrawType();
        pDraw->WriteDataFile(out);
    }

    nLen = m_SortList.count();
    out << nLen;
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_SortList[i];
        if (!pDraw)
        {
            continue;
        }

        out << pDraw->getDrawType();
        pDraw->WriteDataFile(out);
    }

    qint64 nsize = file.size();
    // 关闭文件
    file.close();

    //source_unlock("WriteDataFile");//lxz

    return nsize;
}

int DataSource::ReadDataFile(QString strPath)
{
    //清空CAD数据
    RemoveAllCadData();
    emit set_algorithm_run_std(1);  // 加锁前开启遮罩
    QCoreApplication::processEvents();  // 立即处理事件队列，让遮罩显示
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("ReadDataFile");//lxz

    // 打开一个文件
    //    QFile file(QDir::currentPath()+"/temp.dat");
    QFile file(strPath);
    if (!file.open(QIODevice::ReadOnly))
    {
        //source_unlock("ReadDataFile");//lxz
        emit set_algorithm_run_std(0);  // 解锁后关闭遮罩
        QCoreApplication::processEvents();  // 立即处理事件队列，让遮罩关闭
        LOG_ERROR(QString("ReadDataFile: Failed to open file: %1").arg(strPath).toStdString());
        return 1;
    }
    QDataStream in(&file);


    int nLen = 0;
    in >> nLen;

    // 初始化进度 - 从10%开始
    emit updata_progress_dxf(0.1);
    QCoreApplication::processEvents();  // 立即处理事件队列，让进度显示

    // 读取 m_DrawList，预留35%的进度给第一批数据（10%-45%）
    double dProcess = 0.1;
    double dStep1 = (nLen > 0) ? (0.35 / nLen) : 0.0;
    double dLastEmitProgress = 0.1;  // 上次发送进度的值
    const double dProgressThreshold = 0.1;  // 进度变化阈值（10%）

    for (int i = 0; i < nLen; i++) {
        unsigned char nDrawType = 0;
        in >> nDrawType;
        if (nDrawType == DRAWTYPE_GROUP) {
            CGroup* pGroup = new CGroup();
            if (!pGroup)
            {
                continue;
            }

            pGroup->ReadDataFile(in);
            m_DrawList.append((CDraw*)pGroup);
        }
        else if (nDrawType == DRAWTYPE_PIECE) {
            CPiece* pPiece = new CPiece();
            if (!pPiece)
            {
                continue;
            }

            pPiece->ReadDataFile(in);
            m_DrawList.append((CDraw*)pPiece);
        }
        else if (nDrawType == DRAWTYPE_LAYER) {
            CLayer* pLayer = new CLayer();
            if (!pLayer)
            {
                continue;
            }
            pLayer->ReadDataFile(in);
            m_DrawList.append((CDraw*)pLayer);
        }
        else {
            Curve* pCurve = new Curve();
            if (!pCurve)
            {
                continue;
            }

            pCurve->ReadDataFile(in);
            pCurve->SetSelected(false);
            m_DrawList.append((CDraw*)pCurve);
        }

        // 更新进度 - 只在进度变化超过阈值时更新，避免过于频繁
        dProcess += dStep1;
        if (dProcess - dLastEmitProgress >= dProgressThreshold) {
            emit updata_progress_dxf(dProcess);
            QCoreApplication::processEvents();  // 强制刷新界面
            dLastEmitProgress = dProcess;
        }
    }

    emit updata_progress_dxf(0.5); // 第一批数据读取完成（50%）
    QCoreApplication::processEvents();  // 强制刷新界面

    // 读取 m_SortList，预留40%的进度给第二批数据（50%-90%）
    in >> nLen;
    double dStep2 = (nLen > 0) ? (0.4 / nLen) : 0.0;
    dLastEmitProgress = 0.5;  // 重置为第一阶段结束的进度

    for (int i = 0; i < nLen; i++) {
        unsigned char nDrawType = 0;
        in >> nDrawType;
        if (nDrawType == DRAWTYPE_GROUP) {
            CGroup* pGroup = new CGroup();
            if (!pGroup)
            {
                continue;
            }

            pGroup->ReadDataFile(in);
            m_SortList.append((CDraw*)pGroup);
        }
        else if (nDrawType == DRAWTYPE_PIECE) {
            CPiece* pPiece = new CPiece();
            if (!pPiece)
            {
                continue;
            }

            pPiece->ReadDataFile(in);
            m_SortList.append((CDraw*)pPiece);
        }
        else if (nDrawType == DRAWTYPE_LAYER) {
            CLayer* pLayer = new CLayer();
            if (!pLayer)
            {
                continue;
            }
            pLayer->ReadDataFile(in);
            m_SortList.append((CDraw*)pLayer);
        }
        else {
            Curve* pCurve = new Curve();
            if (!pCurve)
            {
                continue;
            }

            pCurve->ReadDataFile(in);
            pCurve->SetSelected(false);
            m_SortList.append((CDraw*)pCurve);
        }

        // 更新进度 - 只在进度变化超过阈值时更新，避免过于频繁
        dProcess += dStep2;
        if (dProcess - dLastEmitProgress >= dProgressThreshold) {
            emit updata_progress_dxf(dProcess);
            QCoreApplication::processEvents();  // 强制刷新界面
            dLastEmitProgress = dProcess;
        }
    }
    file.close();

    emit updata_progress_dxf(0.9); // 文件读取完成（90%）
    QCoreApplication::processEvents();  // 强制刷新界面

    updateLayerList();

    if (m_SortList.count() != 0) {
        //设置当前鼠标模式为手动排序模式
        int tViewType = VIEWTYPE_ORDER;
        SetViewType(tViewType);
    }
    else {
        int tViewType = VIEWTYPE_SEL;
        SetViewType(tViewType);
    }
    
    // 文字类型现在使用 m_TextPath 保存，不再需要 SimplifyNode 处理

    CalDrawRect();

    emit updata_progress_dxf(1.0); // 所有处理完成
    QCoreApplication::processEvents();  // 强制刷新界面

    //source_unlock("ReadDataFile");//lxz
    emit set_algorithm_run_std(0);  // 解锁后关闭遮罩
    QCoreApplication::processEvents();  // 立即处理事件队列，让遮罩关闭
    return 0;
}

/** 从对应文件路径读取数据
 * @brief CadMgr2D::ReadDataFile
 * @param strPath
 */
void DataSource::ReadDataFile(QString strPath, QList<CDraw*>& tDrawList)
{
    LOG_INFO(QString("strPath = %1").arg(strPath).toStdString());

    // 打开一个文件
    //    QFile file(QDir::currentPath()+"/temp.dat");
    QFile file(strPath);
    if (!file.open(QIODevice::ReadOnly))
    {
        LOG_ERROR(QString("Failed to open file: %1").arg(strPath).toStdString());
        return;
    }
    QDataStream in(&file);
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("ReadDataFile");//lxz
    int nLen = 0;
    in >> nLen;
    if (nLen < 0 || nLen > 1000000) {
        LOG_WARNING("Invalid draw count in ReadDataFile: " << nLen);
        //source_unlock("ReadDataFile");//lxz
        return;
    }

    for (int i = 0; i < nLen; i++) {
        unsigned char nDrawType = 0;
        in >> nDrawType;
        if (nDrawType == DRAWTYPE_GROUP) {
            CGroup* pGroup = new CGroup();
            pGroup->ReadDataFile(in);
            tDrawList.append((CDraw*)pGroup);
        }
        else if (nDrawType == DRAWTYPE_PIECE) {
            CPiece* pPiece = new CPiece();
            pPiece->ReadDataFile(in);
            tDrawList.append((CDraw*)pPiece);
        }
        else {
            Curve* pCurve = new Curve();
            if (!pCurve)
            {
                continue;
            }

            pCurve->ReadDataFile(in);
            pCurve->SetSelected(false);
            tDrawList.append((CDraw*)pCurve);
        }
    }

    in >> nLen;
    for (int i = 0; i < nLen; i++) {
        unsigned char nDrawType = 0;
        in >> nDrawType;
        if (nDrawType == DRAWTYPE_GROUP) {
            CGroup* pGroup = new CGroup();
            if (!pGroup)
            {
                continue;
            }

            pGroup->ReadDataFile(in);
            m_SortList.append((CDraw*)pGroup);
        }
        else if (nDrawType == DRAWTYPE_PIECE) {
            CPiece* pPiece = new CPiece();
            if (!pPiece)
            {
                continue;
            }

            pPiece->ReadDataFile(in);
            m_SortList.append((CDraw*)pPiece);
        }
        else {
            Curve* pCurve = new Curve();
            if (!pCurve)
            {
                continue;
            }

            pCurve->ReadDataFile(in);
            pCurve->SetSelected(false);
            m_SortList.append((CDraw*)pCurve);
        }
    }
    // 文字类型现在使用 m_TextPath 保存，不再需要 SimplifyNode 处理
    //source_unlock("ReadDataFile");//lxz
    file.close();

    updateLayerList();

    if (m_SortList.count() != 0) {
        //设置当前鼠标模式为手动排序模式
        int tViewType = VIEWTYPE_ORDER;
        SetViewType(tViewType);
    }
    else {
        int tViewType = VIEWTYPE_SEL;
        SetViewType(tViewType);
    }
}

/** 把数据写入数据流
 * @brief CadMgr2D::WriteDataFile
 * @param jhtCmd
 */
void DataSource::WriteDataFile(QDataStream& jhtCmd)
{
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("ReadDataFile");//lxz
    int nLen = m_DrawList.size();
    jhtCmd << nLen;
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_DrawList[i];
        if (!pDraw)
        {
            continue;
        }

        jhtCmd << pDraw->getDrawType();
        pDraw->WriteDataFile(jhtCmd);
    }

    nLen = m_SortList.size();
    jhtCmd << nLen;
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_SortList[i];
        if (!pDraw)
        {
            continue;
        }

        jhtCmd << pDraw->getDrawType();
        pDraw->WriteDataFile(jhtCmd);
    }
    //source_unlock("ReadDataFile");//lxz
}

/** 从数据流获取cad数据
 * @brief CadMgr2D::ReadDataFile
 * @param jhtCmd
 */
void DataSource::ReadDataFile(QDataStream& jhtCmd)
{
    //清空CAD数据
    RemoveAllCadData();
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("ReadDataFile");//lxz
    int nLen = 0;
    jhtCmd >> nLen;
    for (int i = 0; i < nLen; i++) {
        int nDrawType = 0;
        jhtCmd >> nDrawType;
        if (nDrawType == DRAWTYPE_GROUP) {
            CGroup* pGroup = new CGroup();
            if (!pGroup)
            {
                continue;
            }

            pGroup->ReadDataFile(jhtCmd);
            m_DrawList.append((CDraw*)pGroup);
        }
        else if (nDrawType == DRAWTYPE_PIECE) {
            CPiece* pPiece = new CPiece();
            if (!pPiece)
            {
                continue;
            }

            pPiece->ReadDataFile(jhtCmd);
            m_DrawList.append((CDraw*)pPiece);
        }
        else {
            Curve* pCurve = new Curve();
            if (!pCurve)
            {
                continue;
            }

            pCurve->ReadDataFile(jhtCmd);
            m_DrawList.append((CDraw*)pCurve);
        }
    }

    jhtCmd >> nLen;
    for (int i = 0; i < nLen; i++) {
        int nDrawType = 0;
        jhtCmd >> nDrawType;
        if (nDrawType == DRAWTYPE_GROUP) {
            CGroup* pGroup = new CGroup();
            if (!pGroup)
            {
                continue;
            }

            pGroup->ReadDataFile(jhtCmd);
            m_SortList.append((CDraw*)pGroup);
        }
        else if (nDrawType == DRAWTYPE_PIECE) {
            CPiece* pPiece = new CPiece();
            if (!pPiece)
            {
                continue;
            }

            pPiece->ReadDataFile(jhtCmd);
            m_SortList.append((CDraw*)pPiece);
        }
        else {
            Curve* pCurve = new Curve();
            if (!pCurve)
            {
                continue;
            }

            pCurve->ReadDataFile(jhtCmd);
            m_SortList.append((CDraw*)pCurve);
        }
    }

    // 文字类型现在使用 m_TextPath 保存，不再需要 SimplifyNode 处理

    // source_unlock("ReadDataFile");lxz
}

/** 为选中图元设置图层
 * @brief DataSource::SetDrawPen
 * @param strPen 颜色字符串 QColor.name()
 * @param nLayer
 */
void DataSource::SetDrawPen(QString strPen, short nLayer) {
    m_clrCurSel = strPen;
    m_nCurLayer = nLayer;
    foreach(auto pDraw, m_SelList) {
        pDraw->SetDrawPen(strPen, nLayer);
    }

    updateLayerList();
    update();
    AddNewDo(m_strCurSelCadId);
}

/** Ctrl+X 响应函数
 * @brief CadMgr2D::OnEditCut
 * @return
 */
bool DataSource::OnEditCut()
{
    if (!OnEditCopy())
    {
        return false;
    }

    //删除被选择图形
    //这里没有直接将被选择图形移到剪切板，主要是省去将图形从图元列表中剔除的步骤
    DeleteSelDraw();
    AddNewDo(m_strCurSelCadId);
    return true;
}
/** Ctrl+C 响应函数
 * @brief CadMgr2D::OnEditCopy
 * @return
 */
bool DataSource::OnEditCopy()
{
    //没有选中的图形不能复制
    if (true == m_SelList.isEmpty())
    {
        return false;
    }

    //删除剪切板内的图元
    RemoveClipElement();
    CalSelectRect();

    CDraw* pDraw = NULL;
    int nLen = m_SelList.size();
    for (int i = 0; i < nLen; i++) {
        pDraw = m_SelList[i];
        CDraw* pNewDraw = CopyDraw(pDraw, -m_SelRect.CenterPoint().x() + 0.5 * m_SelRect.Width(), -m_SelRect.CenterPoint().y() + 0.5 * m_SelRect.Height());
        if (pNewDraw)
        {
            AppendClip(pNewDraw);
            pNewDraw = NULL;
        }
    }

    //复制与剪切的区别在于复制完图形后，是否从原图形列表中删除图形
    SetViewType(VIEWTYPE_SEL, OP_COPY);
    return true;
}

/** Ctrl+V 响应函数
 * @brief CadMgr2D::OnEditPaste
 * @param point
 * @return
 */
bool DataSource::OnEditPaste(QPoint point)
{
    int nLen = GetClipListCount();
    if (nLen == 0)
    {
        return false;
    }

    CDraw* pDraw = NULL;

    //计算剪贴板中图形的整体边框
    CRectEx rect;

    if (nLen > 0) {
        rect = GetClipNode(0)->CalcRect();
    }
    for (int i = 1; i < nLen; i++) {
        CRectEx rc = GetClipNode(i)->CalcRect();
        rect.AddRect(rc);
    }

    //计算剪切板内的图形粘贴时的整体偏移量

    int Xoffset = point.x() - rect.CenterPoint().x() + 0.5 * rect.Width();
    int Yoffset = point.y() - rect.CenterPoint().y() + 0.5 * rect.Height();

    //清除当前选中的图形
    ClearAllSelect();

    //
    for (int i = 0; i < nLen; i++) {
        CDraw* pNewDraw = nullptr;
        pDraw = m_ClipList[i];
        if (true) {
            pNewDraw = CopyDraw(pDraw, Xoffset, Yoffset);
        }
        if (pNewDraw)
        {
            //将图形加入图元链表和被选择图元链表
            AppendDrawListNode(pNewDraw);
            AddSelectDraw(pNewDraw);
            pNewDraw = NULL;
        }
    }
    CalSelectRect();

    updateLayerList();
    if (nLen == 1) {
        if (m_ClipList[0]->getDrawType() == DRAWTYPE_TEXT) {//正在绘制文字
            emit finish_draw_text();
            //            Curve* pCurve = (Curve*)(m_ClipList[0]);
            //            int nEleLen = pCurve->GetEleListCount();
            //            if (nEleLen != 0) {
            //                ElementBase* pBase = pCurve->GetEleListNode(0);
            //                if (pBase->getElementType() == ELEMENT_TEXT) {
            //                    ElementText* pText = (ElementText*)pBase;
            //                    if (pText->m_pVoidDraw != nullptr) {
            //                        CGroup* tGroup = (CGroup*)(pText->m_pVoidDraw);
            //                        SimplifyNode((CDraw*)tGroup);
            //                    }
            //                }
            //            }
        }
        //AddNewDo(m_strCurSelCadId);
    }
    else {
        AddNewDo(m_strCurSelCadId);
    }
    //
    update();
    return true;
}

bool DataSource::OnEditCopy_import(int nType)
{
    //没有选中的图形不能复制
    if (true == m_SelList.isEmpty())
    {
        return false;
    }

    //删除剪切板内的图元
    RemoveClipElement();
    CalSelectRect();
    CDraw* pDraw = NULL;
    int nLen = m_SelList.size();
    for (int i = 0; i < nLen; i++) {
        CDraw* pNewDraw = nullptr;
        pDraw = m_SelList[i];
        if (nType == 0) {
            if (pDraw->getDrawType() != DRAWTYPE_TEXT || true) {
                pNewDraw = CopyDraw(pDraw, -m_SelRect.CenterPoint().x() + 0.5 * m_SelRect.Width(), -m_SelRect.CenterPoint().y() + 0.5 * m_SelRect.Height());
            }
            else {
                //                pNewDraw = CopyDraw(pDraw, -m_SelRect.CenterPoint().x(), -m_SelRect.CenterPoint().y());
            }
        }
        else if (nType == 1) {
            pNewDraw = pDraw;
            if (pDraw->getDrawType() != DRAWTYPE_TEXT || true) {
                pNewDraw->TransMove(-m_SelRect.CenterPoint().x() + 0.5 * m_SelRect.Width(), -m_SelRect.CenterPoint().y() + 0.5 * m_SelRect.Height());
            }
            else {
                //                pNewDraw->TransMove(-m_SelRect.CenterPoint().x(), -m_SelRect.CenterPoint().y());
            }
        }
        if (pNewDraw)
        {
            AppendClip(pNewDraw);
            pNewDraw = NULL;
        }
    }

    //复制与剪切的区别在于复制完图形后，是否从原图形列表中删除图形
    SetViewType(VIEWTYPE_SEL, OP_COPY_IMPORT);//设置为导入图形粘贴模式
    updateLayerList();
    return true;
}

/** 按偏移量克隆出新图元
 * @brief CadMgr2D::CopyDraw
 * @param pDraw
 * @param Xspace 移动目标点X坐标
 * @param Yspace 移动目标点Y坐标
 * @return  拷贝新创建出来的图元
 */
CDraw* DataSource::CopyDraw(CDraw* pDraw, int Xspace, int Yspace)
{
    CDraw* pNewDraw = pDraw->Clone();
    if (pNewDraw)
    {
        pNewDraw->TransMove(Xspace, Yspace);
    }
    return pNewDraw;
}

/** 复制所有数据到新的QList
 * @brief CadMgr2D::CloneDrawList
 * @param srcList 被复制的对象
 * @param destList 复制出来的新链表
 * @param Xspace X方向间距
 * @param Yspace Y方向间距
 * @return 0.功能执行正常
 */
int DataSource::CloneList(QList<CDraw*>& srcList, QVector<CDraw*>& destList, int Xspace, int Yspace) {
    int nRes = 0;
    int nLen = srcList.count();
    destList.resize(nLen);
    for (int i = 0; i < nLen; i++) {
        destList[i] = srcList[i]->Clone(&nRes);
        if (Xspace != 0 || Yspace != 0) {
            destList[i]->TransMove(Xspace, Yspace);
        }
    }

    return nRes;
}

int DataSource::CloneDrawList(QVector<CDraw*>& destList, int Xspace, int Yspace)
{
    int nRes = 0;
    int nLen = m_DrawList.count();
    destList.resize(nLen);
    for (int i = 0; i < nLen; i++) {
        destList[i] = m_DrawList[i]->Clone(&nRes);
        if (Xspace != 0 || Yspace != 0) {
            destList[i]->TransMove(Xspace, Yspace);
        }
    }

    return nRes;
}

int DataSource::CloneSelList(QVector<CDraw*>& destList, int Xspace, int Yspace)
{
    int nRes = 0;
    int nLen = m_SelList.count();
    destList.resize(nLen);
    for (int i = 0; i < nLen; i++) {
        destList[i] = m_SelList[i]->Clone(&nRes);
        if (Xspace != 0 || Yspace != 0) {
            destList[i]->TransMove(Xspace, Yspace);
        }
    }

    return nRes;
}

void DataSource::AddSortList(CDraw* pDraw)
{
    m_SortList.append(pDraw);
    m_DrawList.removeOne(pDraw);
    //AddNewDo(m_strCurSelCadId);
}

void DataSource::ClearSortList()
{
    int nLen = m_SortList.count();
    if (nLen != 0) {
        for (int i = nLen - 1; i >= 0; i--) {
            m_DrawList.insert(0, m_SortList[i]);
        }
    }
    m_SortList.clear();
    if (nLen != 0) {
        AddNewDo(m_strCurSelCadId);
    }
}

/** 把选中图元群组成一个CGroup类型
 * @brief CadMgr2D::OnRbnGroup
 */
CGroup* DataSource::set_sel_group()
{
    //单个图形也放开群组，是为了应对单个图像填充时，让它生成群组数据
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("ReadDataFile");//lxz
    if (m_SelList.count() <= 1) {
        //source_unlock("ReadDataFile");//lxz
        return nullptr;
    }

    CGroup* pGroup = new CGroup;
    pGroup->SetDrawPen(m_SelList[0]->getColor().name(), m_SelList[0]->getLayer());
    NewCurvePara(m_SelList[0], (CDraw*)pGroup);
    m_SelList.clear();

    //筛选出模板

    QList<CDraw*> tSelList;
    QList<CDraw*> tDrawList;
    foreach(auto pDraw, m_DrawList) {
        if (pDraw == nullptr) {
            continue;
        }

        if (pDraw->isSelected()) {
            pGroup->appendGroupItem(pDraw);
            m_DrawList.removeOne(pDraw);
        }
        else {
            tDrawList.append(pDraw);
        }
    }

    m_DrawList.clear();
    ClearAllSelect();
    foreach(auto tDraw, tDrawList) {
        m_DrawList.append(tDraw);
    }
    tDrawList.clear();

    foreach(auto tSel, tSelList) {
        pGroup->appendGroupItem(tSel);
    }
    tSelList.clear();

    pGroup->SetSelected(false);
    pGroup->CalcRect();
    pGroup->setDrawType(DRAWTYPE_GROUP);
    pGroup->SetSelected(true);
    pGroup->setLayer(pGroup->m_GroupList[0]->getLayer());
    pGroup->setColor(pGroup->m_GroupList[0]->getColor());

    m_DrawList.append(pGroup);
    AddSelectDraw(pGroup);
    CalSelectRect();
    //source_unlock("ReadDataFile");//lxz
    locker.unlock();

    AddNewDo(m_strCurSelCadId);
    update();
    return pGroup;
}
/** 打散选中的群组 接口函数
 * @brief DataSource::break_sel_group
 * @param nUseSel 值为1则打散选中的群组，值为0.打散整个CAD所有群组
 */
void DataSource::break_sel_group(int nUseSel)
{
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("break_sel_group");//lxz
    if (m_SelList.count() == 0 && nUseSel == 1) {
        //source_unlock("break_sel_group");//lxz
        return;
    }
    QList<CDraw*> tDrawList;
    QList<CDraw*> tmpList;
    if (nUseSel == 1) {
        foreach(auto pDraw, m_DrawList) {
            if (pDraw == nullptr) {
                continue;
            }
            if (pDraw->isSelected() == true && pDraw->getDrawType() == DRAWTYPE_GROUP) {
                tDrawList.append(pDraw);
            }
            else {
                tmpList.append(pDraw);
            }
        }
    }
    else if (nUseSel == 0) {
        foreach(auto pDraw, m_DrawList) {
            if (pDraw == nullptr) {
                continue;
            }
            if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
                tDrawList.append(pDraw);
            }
            else {
                tmpList.append(pDraw);
            }
        }
    }
    m_DrawList.clear();
    m_SelList.clear();
    foreach(auto tDraw, tmpList) {
        m_DrawList.append(tDraw);
        if ((tDraw->isSelected() == true)) {
            AddSelectDraw(tDraw);
        }
    }

    break_group(tDrawList);//打散选中的群组
    foreach(auto tDraw, tDrawList) {
        m_DrawList.append(tDraw);
        if ((tDraw->isSelected() == true)) {
            tDraw->SetSelected(true);
            AddSelectDraw(tDraw);
        }
    }
    //source_unlock("break_sel_group");//lxz

    tDrawList.clear();
    AddNewDo(m_strCurSelCadId);
}
/** 打散群组子函数
 * @brief DataSource::break_group
 * @param tDrawList
 */
void DataSource::break_group(QList<CDraw*>& tDrawList, int nType)
{
    if (1 == tDrawList.isEmpty())
    {
        return;
    }

    bool bBreak = false;
    QList<CDraw*> m_NewList;
    m_SelList.clear();

    foreach(auto pDraw, tDrawList) {
        //pDraw->SetSelected(false);
        if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
            bBreak = true;
            CGroup* pGroup = (CGroup*)pDraw;
            if (pGroup->m_GroupList.count() == 0) {
                continue;
            }
            foreach(auto pSubDraw, pGroup->m_GroupList) {
                m_NewList.append(pSubDraw);
            }
            pGroup->m_GroupList.clear();

            delete pGroup;
            pGroup = nullptr;
        }
        else {
            m_NewList.append(pDraw);
        }
    }
    tDrawList.clear();

    QList<CDraw*> m_explodedList;
    foreach(auto pDraw, m_NewList)
    {
        if (pDraw->getDrawType() == DRAWTYPE_CURVE && nType == 1)
        {
            Curve* pCurve = ((Curve*)pDraw);
            std::vector<Curve*> curves = BusinessUtility::explodeCurve(pCurve);

            for (auto pSubCurve : curves)
            {
                m_explodedList.append(pSubCurve);
            }
        }
        else
        {
            m_explodedList.append(pDraw);
        }
    }

    foreach(auto pDraw, m_explodedList) {
        //        pDraw->m_nBeContain = 0;
        //        pDraw->m_bTemplate = false;
                //m_DrawList.append(pDraw);
                //AddSelectDraw(pDraw);
        tDrawList.append(pDraw);
    }

    CalSelectRect();
}

/** 选择所有群组
 * @brief DataSource::sel_all_group
 */
void DataSource::sel_all_group()
{
    ClearAllSelect();
    foreach(auto pDraw, m_DrawList) {
        if (pDraw == nullptr) {
            continue;
        }
        if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
            AddSelectDraw(pDraw);
        }
    }
    CalSelectRect();
    update();
}
/** 炸开图形
 * @brief DataSource::explode_sel_draw
 * @param nUseSel 值为1则打散选中的零件，值为0.打散整个CAD所有零件
 */
void DataSource::explode_sel_draw(int nUseSel)
{
    if (m_SelList.count() == 0 && nUseSel == 1) {
        return;
    }

    QList<CDraw*> toKeptList;
    QList<CDraw*> toExplodeGroupOrPieceList;
    QList<CDraw*> toExplodeCurveList;

    foreach(auto pDraw, m_DrawList)
    {
        if (pDraw == nullptr)
        {
            continue;
        }

        if (nUseSel == 1 && pDraw->isSelected() == false)
        {
            toKeptList.push_back(pDraw);
            continue;
        }

        if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
            toExplodeGroupOrPieceList.append(pDraw);
        }
        else if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
            toExplodeGroupOrPieceList.append(pDraw);
        }
        else {
            toExplodeCurveList.append(pDraw);
        }
    }

    m_DrawList.clear();
    foreach(auto tDraw, toExplodeCurveList) {
        if (tDraw->getDrawType() == DRAWTYPE_CURVE) {
            Curve* pCurve = (Curve*)tDraw;
            std::vector<Curve*> curves = BusinessUtility::explodeCurve(pCurve);
            if (curves.size() == 0)
            {
                m_DrawList.append(tDraw);
                continue;
            }
            else
            {
                for (auto pCrv : curves)
                {
                    m_DrawList.append(pCrv);
                }
            }
        }
        else
        {
            m_DrawList.append(tDraw);
        }
    }

    bool bFinish = true;
    while (bFinish) {
        bFinish = false;
        foreach(auto tDraw, toExplodeGroupOrPieceList) {
            if (tDraw->getDrawType() == DRAWTYPE_GROUP) {
                ClearAllSelect();
                break_group(toExplodeGroupOrPieceList, 1);
                bFinish = true;
                break;
            }
        }
    }

    bFinish = true;
    while (bFinish) {
        bFinish = false;
        foreach(auto tDraw, toExplodeGroupOrPieceList) {
            if (tDraw->getDrawType() == DRAWTYPE_PIECE) {
                ClearAllSelect();
                break_piece(toExplodeGroupOrPieceList, 1);
                bFinish = true;
                break;
            }
        }
    }

    foreach(auto tDraw, toExplodeGroupOrPieceList) {
        m_DrawList.append(tDraw);
    }

    foreach(auto tDraw, toKeptList) {
        m_DrawList.append(tDraw);
    }

    toExplodeGroupOrPieceList.clear();

    AddNewDo(m_strCurSelCadId);
    update();
}

/** 多轮廓共切群组
 * @brief DataSource::com_edge_grouop
 */
void DataSource::com_edge_grouop()
{
}

/** 炸开多轮廓共切群组
 * @brief DataSource::explode_com_edge_grouop
 */
void DataSource::explode_com_edge_grouop()
{
}

/** 打散零件
 * @brief DataSource::break_sel_piece
 * @param nUseSel 值为1则打散选中的零件，值为0.打散整个CAD所有零件
 */
void DataSource::break_sel_piece(int nUseSel)
{
    if (m_SelList.count() == 0 && nUseSel == 1) {
        return;
    }
    QList<CDraw*> tDrawList;
    QList<CDraw*> tmpList;
    if (nUseSel == 1) {
        foreach(auto pDraw, m_DrawList) {
            if (pDraw->isSelected() == true && pDraw->getDrawType() == DRAWTYPE_PIECE) {
                tDrawList.append(pDraw);
            }
            else {
                tmpList.append(pDraw);
            }
        }
    }
    else if (nUseSel == 0) {
        foreach(auto pDraw, m_DrawList) {
            if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
                tDrawList.append(pDraw);
            }
            else {
                tmpList.append(pDraw);
            }
        }
    }
    m_SelList.clear();
    m_DrawList.clear();
    foreach(auto tDraw, tmpList) {
        m_DrawList.append(tDraw);
        if ((tDraw->isSelected() == true)) {
            AddSelectDraw(tDraw);
        }
    }

    break_piece(tDrawList);
    foreach(auto tDraw, tDrawList) {
        m_DrawList.append(tDraw);
        if ((tDraw->isSelected() == true)) {
            AddSelectDraw(tDraw);
        }
    }
    tDrawList.clear();
    AddNewDo(m_strCurSelCadId);
    update();
}

/** 打散零件子函数
 * @brief DataSource::break_piece
 * @param tDrawList
 * @param nType 0.打散到curve  1.打散到element
 */
void DataSource::break_piece(QList<CDraw*>& tDrawList, int nType) {
    if (1 == tDrawList.isEmpty())
        return;

    bool bBreak = false;
    QList<CDraw*> m_NewList;
    m_SelList.clear();

    foreach(auto pDraw, tDrawList) {
        //        pDraw->SetSelected(false);
        if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
            bBreak = true;
            CPiece* pPiece = (CPiece*)pDraw;
            if (pPiece->m_CurveList.count() == 0) {
                continue;
            }
            //            pPiece->SetSelected(false);
            foreach(auto pSubDraw, pPiece->m_CurveList) {
                m_NewList.append(pSubDraw);

                //判断零件类型里的Curve是否有包含零件
                if (pSubDraw->getDrawType() == DRAWTYPE_CURVE) {
                    //判断curve里是否包含零件内容
                    Curve* pCurve = (Curve*)pSubDraw;
                    foreach(auto tPiece, pCurve->m_PieceList) {
                        break_piece(tPiece->m_CurveList);
                        //ClearAllSelect();
                        foreach(auto tDraw, tPiece->m_CurveList) {
                            m_NewList.append(tDraw);
                        }

                        tPiece->m_CurveList.clear();
                        delete tPiece;
                        tPiece = nullptr;
                    }

                    pCurve->m_PieceList.clear();
                }
            }

            pPiece->m_CurveList.clear();
            delete pPiece;
            pPiece = nullptr;
        }
        else {
            m_NewList.append(pDraw);
        }
    }

    tDrawList.clear();

    QList<CDraw*> m_explodedList;
    foreach(auto pDraw, m_NewList)
    {
        if (pDraw->getDrawType() == DRAWTYPE_CURVE && nType == 1)
        {
            Curve* pCurve = ((Curve*)pDraw);
            std::vector<Curve*> curves = BusinessUtility::explodeCurve(pCurve);

            for (auto pSubCurve : curves)
            {
                m_explodedList.append(pSubCurve);
            }
        }
        else
        {
            m_explodedList.append(pDraw);
        }
    }

    foreach(auto pDraw, m_explodedList) {
        pDraw->m_nBeContain = 0;
        pDraw->m_bTemplate = false;
        tDrawList.append(pDraw);
    }

    CalSelectRect();
}

/** 设置裁片组合
 * @brief DataSource::set_sel_piece
 * @param nMust 0.自动根据包含关系判断是否组合  1.只要找到选择的曲线包含0号图层，就强制把其他曲线包含到裁片数据
 */
void DataSource::set_sel_piece(int nMust)
{
    QList<CDraw*> tDrawList;
    QList<CDraw*> tSelList;
    ContourHierarchy ch;

    //打散所有图形
    QList<CDraw*> tmpList;
    foreach(auto pDraw, m_DrawList) {
        if (pDraw->isSelected() == true && pDraw->getDrawType() == DRAWTYPE_GROUP) {
            tDrawList.append(pDraw);
        }
        else if (pDraw->isSelected() == true && pDraw->getDrawType() == DRAWTYPE_PIECE) {
            tDrawList.append(pDraw);
        }
        else if (pDraw->isSelected() == true) {
            tSelList.append(pDraw);
        }
        else {
            tmpList.append(pDraw);
        }
    }
    m_DrawList.clear();
    foreach(auto tDraw, tmpList) {
        m_DrawList.append(tDraw);
    }
    tmpList.clear();

    m_SelList.clear();

    bool bFinish = true;
    while (bFinish) {
        bFinish = false;
        foreach(auto tDraw, tDrawList) {
            if (tDraw->getDrawType() == DRAWTYPE_GROUP) {
                QList<CDraw*> tBkGroupList{ tDraw };
                break_group(tBkGroupList);
                bFinish = true;
                tDrawList.removeOne(tDraw);
                foreach(auto tbkDraw, tBkGroupList) {
                    tmpList.append(tbkDraw);
                }
                tBkGroupList.clear();
                break;
            }
        }
    }

    bFinish = true;
    while (bFinish) {
        bFinish = false;
        foreach(auto tDraw, tDrawList) {
            if (tDraw->getDrawType() == DRAWTYPE_PIECE) {
                QList<CDraw*> tBkPieceList;
                ClearAllSelect();
                break_piece(tBkPieceList);
                bFinish = true;
                tDrawList.removeOne(tDraw);
                foreach(auto tbkDraw, tBkPieceList) {
                    tmpList.append(tbkDraw);
                }
                tBkPieceList.clear();
                break;
            }
        }
    }

    foreach(auto tDraw, tmpList) {
        tDrawList.append(tDraw);
    }
    tmpList.clear();

    foreach(auto pDraw, tSelList) {
        tDrawList.append(pDraw);
    }
    tSelList.clear();

    foreach(auto pDraw, tDrawList) {
        pDraw->SetSelected(false);
    }
    std::vector<CPiece*> pieces;
    std::vector<CDraw*> residue;
    ch.toPieces(tDrawList, pieces, residue);
    tDrawList.clear();

    for (auto piece : pieces)
    {
        if (piece == nullptr) {
            continue;
        }
        m_DrawList.append(piece);
        piece->CalcRect();
        AddSelectDraw(piece);
    }

    for (auto pDraw : residue)
    {
        if (pDraw == nullptr) {
            continue;
        }
        m_DrawList.append(pDraw);
        pDraw->CalcRect();
        AddSelectDraw(pDraw);
    }
    AddNewDo(m_strCurSelCadId);
    //    updateLayerList();
    //    update();
}

/** 选择所有裁片
 * @brief DataSource::sel_all_piece
 */
void DataSource::sel_all_piece()
{
    ClearAllSelect();
    foreach(auto pDraw, m_DrawList)
    {
        if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
            AddSelectDraw(pDraw);
        }
        else if (pDraw->getDrawType() == DRAWTYPE_GROUP)
        {//碰到是群组类型，只查最外层是否包含零件
            CGroup* pGroup = (CGroup*)pDraw;
            foreach(auto tDraw, pGroup->m_GroupList) {
                if (tDraw->getDrawType() == DRAWTYPE_PIECE) {
                    AddSelectDraw(pDraw);
                }
            }
        }
    }
    CalSelectRect();
    update();
}

void DataSource::InputClipList() {
    ClearAllSelect();
    //删除CAD数据
    foreach(const CDraw * pcurve, m_DrawList) {
        delete pcurve;
        pcurve = nullptr;
    }

    m_DrawList.clear();
    int nLen = GetClipListCount();
    for (int i = 0; i < nLen; i++) {
        CDraw* tDraw = GetClipNode(i);
        if (tDraw->getDrawType() == DRAWTYPE_GROUP) {
            CGroup* pGroup = (CGroup*)tDraw;
            CGroup* pPieceGroup = AutoPieceAndTransData("", pGroup->m_GroupList);
            if (pPieceGroup != nullptr) {
                pPieceGroup->setLayer(6);
                pPieceGroup->setColor(m_CadColor.GetCadColor(6));
                //m_DrawList.append((CDraw*)pPieceGroup);
                AddSelectDraw((CDraw*)pPieceGroup);
                int ncount = 0;
                foreach(auto tEleDraw, pPieceGroup->m_GroupList) {
                    m_DrawList.append((CDraw*)tEleDraw);
                    //排序
                    if (tEleDraw->getDrawType() == DRAWTYPE_PIECE && true) {
                        CPiece* pPiece = (CPiece*)tEleDraw;
                        if (pPiece->m_CurveList.count() < 500) {
                            if (pPiece->m_CurveList.count() > 1) {
                                //m_sortPattern.SortFunc(8,m_DrawList,&(pPiece->m_PieceList));
                            }
                        }
                    }
                    ncount++;
                }
            }
            else {
                //show_warning_mesgbox("导入异常", "获取不到轮廓数据");
            }
        }
        else if (tDraw->getDrawType() == DRAWTYPE_PIECE) {
            m_DrawList.append(tDraw);
        }
        else {
            m_DrawList.append(tDraw);
        }
    }

    ClearClipList();
    CalSelectRect();
    //    if(m_nOrigin==1){
    //        XMirror();
    //        YMirror();
    //    }
    QPoint ptLeftTop(0, 0);
    QPoint ptRightBottom(m_nPageX, m_nPageY);
    m_PageRect.AddRect(CRectEx(ptLeftTop, ptRightBottom));
    QPoint pageCen = m_PageRect.CenterPoint();
    QPoint selCen = m_SelRect.CenterPoint();
    TransMove(pageCen.x() - selCen.x(), pageCen.y() - selCen.y());
    ClearAllSelect();
}

/** 图形被选中时会临时创建一个选中外框，外框是具备9个操作点，目前只开放5个，此函数实现点击鼠标时判断点在哪个操作点上
         * @brief CadMgr2D::IsPtInDragRect
         * @param point
         * @return
         */
short DataSource::IsPtInDragRect(QPoint point)
{
    if (m_SelList.count() == 0)
    {
        return 0;
    }

    QRect DragRect[9];
    int w = 3;///////光标拾取时的灵敏度

    int width = m_SelRect.Width();
    int height = m_SelRect.Height();

    short nZone = 0;
    for (int i = 0; i < 9; i++)
    {
        QPoint DragPoint = m_SelRect.GetDragPoint(i);//逻辑单位

        QPoint pt = QPoint((DragPoint.x()), (DragPoint.y()));
        //逻辑坐标转换为设备坐标
        pt = paint_para->m_transform.map(pt);//逻辑单位转为设备单位

        DragRect[i] = QRect(pt, pt);//存放设备单位方框
        DragRect[i].adjust(w, w, w, w);

        if (DragRect[i].contains(point.x(), point.y()))
        {
            if ((0.1 > width) && (0.1 > height))
            {
                nZone = 5;
                break;
            }

            nZone = 0;
            if (0 == width)
            {
                switch (i)
                {
                case 0:
                case 2:	nZone = 2; break;
                case 3:
                case 5:	nZone = 5; break;
                case 6:
                case 8:	nZone = 8; break;
                default:break;
                }
            }

            if (0 == height)
            {
                switch (i)
                {
                case 0:
                case 6:	nZone = 4; break;
                case 1:
                case 7:	nZone = 5; break;
                case 2:
                case 8:	nZone = 6; break;
                default:break;
                }
            }

            if (0 == nZone)
            {
                nZone = i + 1;
            }
            break;
        }
    }

    return nZone;
}
//主函数，判断该图元是不是应该被选中，这是从右到左的框选
//参数1.鼠标选框
int DataSource::IsRectSelDraw(CRectEx rt, CDraw* pDraw, int nCalcRectWithoutTech)
{
    CRectEx rect = pDraw->CalcRect(nCalcRectWithoutTech);	//这里计算了边框，后面则不用计算
    if (rt.IsInclude(rect))				//如果包含，则直接是选中的
        return 1;
    CRectEx tmp;
    if (rt.IntersectRect(rect, tmp) == false)//如果矩形外框不相交，直接返回没框中
        return -1;

    int bCross = -1;
    QList<CLineEx> m_LineList;
    QPoint pt1, pt2, pt3, pt4;
    pt1 = QPoint(rt.Xmin, rt.Ymin);
    pt2 = QPoint(rt.Xmin, rt.Ymax);
    pt3 = QPoint(rt.Xmax, rt.Ymax);
    pt4 = QPoint(rt.Xmax, rt.Ymin);
    CLineEx line = CLineEx(pt1, pt2);
    m_LineList.append(line);
    line = CLineEx(pt2, pt3);
    m_LineList.append(line);
    line = CLineEx(pt4, pt1);
    m_LineList.append(line);
    line = CLineEx(pt3, pt4);			//从右往左框，这条边基本是不可能的，所以放最后
    m_LineList.append(line);

    foreach(auto tline, m_LineList)
    {
        if (pDraw->getDrawType() == DRAWTYPE_GROUP)
        {
            CGroup* pGroup = ((CGroup*)pDraw);
            foreach(auto pDraw, pGroup->m_GroupList) {
                bCross = IsRectSelDraw(rt, pDraw, nCalcRectWithoutTech);
                if (bCross != -1) {
                    m_LineList.clear();
                    return 1;
                }
            }
        }

        else if (pDraw->getDrawType() == DRAWTYPE_PIECE)
        {
            CPiece* pPiece = ((CPiece*)pDraw);
            foreach(auto pDraw, pPiece->m_CurveList) {
                bCross = IsRectSelDraw(rt, pDraw, nCalcRectWithoutTech);
                if (bCross != -1) {
                    m_LineList.clear();
                    return bCross;
                }
            }
        }
        else if (pDraw->getDrawType() == DRAWTYPE_CURVE || pDraw->getDrawType() == DRAWTYPE_TEXT ||
            pDraw->getDrawType() == DRAWTYPE_CIRCLE || pDraw->getDrawType() == DRAWTYPE_ELLIPSE ||
            pDraw->getDrawType() == DRAWTYPE_POINT)
        {
            if (pDraw->getDrawType() == DRAWTYPE_CIRCLE) {
                //判断圆心是否再鼠标方框内
                if (rt.PtInRect(pDraw->m_DrawRect.CenterPoint())) {
                    return 1;
                }
            }

            {
                Curve* pCurve = ((Curve*)pDraw);
                if (pCurve)
                {
                    bCross = IsLineCrossCurve(tline, pCurve);
                    if (bCross != -1) {
                        m_LineList.clear();
                        return bCross;
                    }
                }
            }
        }
    }

    m_LineList.clear();
    return bCross;
}

int DataSource::IsLineCrossCurve(CLineEx line, Curve* pCurve) {
    //   int nType = pCurve->m_ElementType;
    int bRes = -1;
    bRes = pCurve->IsLineCrossCurve(line);
    return bRes;
}

//判断捕捉节点
bool DataSource::IsRectSelDrawNode(CRectEx rcSel, CDraw* pDraw, QList<int>& listEleIndex)
{
    bool bRes = false;
    bRes = pDraw->IsRectSelDrawNode(rcSel, pDraw, listEleIndex);
    return bRes;
}

//计算被选中图形的外接矩形框
CRectEx DataSource::CalSelectRect(void)
{
    CRectEx tRect;
    //    int nCalcRectWithoutTech = try_get_ini_para("m_nCalcRectWithoutTech", "0").toInt();

    m_SelRect = tRect;
    if (m_SelList.isEmpty() == true)
    {
        return m_SelRect;
    }

    bool bFlag = false;
    foreach(auto pDraw, m_SelList) {
        if (pDraw) {
            if (pDraw->getDrawType() == DRAWTYPE_CURVE) {
                if (pDraw->m_bVisible == 0) {
                    continue;
                }
            }
            CRectEx DrawRect = pDraw->CalcRect(m_nCalcRectWithoutTech);

            if (!bFlag)
            {
                m_SelRect = DrawRect;
                bFlag = true;
            }
            else
            {
                m_SelRect.AddRect(DrawRect);
            }
        }
    }

    int nfill = 0;
    //    foreach (auto pDraw, m_SelList) {
    //        if(pDraw->GetFillStd()==true){
    //            nfill = 1;
    //            break;
    //        }
    //    }

    double dWidth = double(m_SelRect.Width()) / DATA_UNIT;
    double dHeight = double(m_SelRect.Height()) / DATA_UNIT;
    double dCenX = double(m_SelRect.CenterPoint().x()) / DATA_UNIT;
    double dCenY = double(m_SelRect.CenterPoint().y()) / DATA_UNIT;
    //emit m_trans->set_selectsize_by_cpp(dWidth,dHeight,dCenX,dCenY,nfill);
    return m_SelRect;
}
//计算剪切板图形的外接矩形框
CRectEx DataSource::CalClipRect(void)
{
    CRectEx tRect;
    //    int nCalcRectWithoutTech = try_get_ini_para("m_nCalcRectWithoutTech", "0").toInt();
    m_SelRect = tRect;
    int nLen = GetClipListCount();
    if (nLen == 0)
    {
        return m_SelRect;
    }

    bool bFlag = false;
    CRectEx rect = GetClipNode(0)->CalcRect(m_nCalcRectWithoutTech);
    m_ClipRect = rect;
    for (int i = 1; i < nLen; i++) {
        CDraw* pDraw = GetClipNode(i);
        if (pDraw) {
            if (pDraw->getDrawType() == DRAWTYPE_CURVE) {
                if (pDraw->m_bVisible == 0) {
                    continue;
                }
            }
            CRectEx DrawRect = pDraw->CalcRect(m_nCalcRectWithoutTech);

            if (!bFlag)
            {
                m_ClipRect = DrawRect;
                bFlag = true;
            }
            else
            {
                m_ClipRect.AddRect(DrawRect);
            }
        }
    }
    return m_ClipRect;
}

CRectEx DataSource::CalDrawRect(void)
{
    //    int nCalcRectWithoutTech = try_get_ini_para("m_nCalcRectWithoutTech", "0").toInt();
    if (m_DrawList.isEmpty() == true)
    {
        return m_DrawRect;
    }

    bool bFlag = false;
    foreach(CDraw * pDraw, m_DrawList) {
        if (pDraw) {
            if (pDraw->getDrawType() == DRAWTYPE_CURVE) {
                if (pDraw->m_bVisible == 0) {
                    continue;
                }
            }

            CRectEx DrawRect = pDraw->CalcRect(m_nCalcRectWithoutTech);

            if (!bFlag)
            {
                m_DrawRect = DrawRect;
                bFlag = true;
            }
            else
            {
                m_DrawRect.AddRect(DrawRect);
            }
        }
    }

    return m_DrawRect;
}

CRectEx DataSource::CalDrawListRect(QList<CDraw*>& tDrawList)
{
    CRectEx tDrawRect;
    if (tDrawList.isEmpty() == true)
    {
        return tDrawRect;
    }

    bool bFlag = false;
    foreach(CDraw * pDraw, tDrawList) {
        if (pDraw) {
            if (pDraw->getDrawType() == DRAWTYPE_CURVE) {
                if (pDraw->m_bVisible == 0) {
                    continue;
                }
            }

            CRectEx tRect = pDraw->CalcRect(m_nCalcRectWithoutTech);

            if (!bFlag)
            {
                tDrawRect = tRect;
                bFlag = true;
            }
            else
            {
                tDrawRect.AddRect(tRect);
            }
        }
    }

    return tDrawRect;
}

CGroup* DataSource::AutoPieceAndTransData(QString filename, QList<CDraw*>& tDrawList)
{
    QString strcolor;
    CGroup* pNewPieceGroup = new CGroup;
    pNewPieceGroup->setGroupName(filename);

    //    double dSmallSize = try_get_ini_para("m_dSmallSize", "10").toDouble();
    //    double dMidSize = try_get_ini_para("m_dMidSize", "20").toDouble();
    //    dSmallSize *= DATA_UNIT;
    //    dMidSize *= DATA_UNIT;
    int nLen = tDrawList.count();
    int nCountIndex = 0;
    while (tDrawList.count() > 0 && nCountIndex <= nLen) {
        CPiece* pPiece = FinePiece(tDrawList);//查找当前最大轮廓
        if (pPiece != nullptr) {//裁片不为空，则表示已经找到当前最大轮廓
            pNewPieceGroup->m_GroupList.append(pPiece);
            //计算当前模板包含哪些图形，把包含的图形都取出放到模板数据结构
            FinePieceElement_2(tDrawList, pPiece);
        }
        nCountIndex++;
    }
    //如果没有提取到裁片，则返回空
    if (pNewPieceGroup->m_GroupList.count() == 0) {
        delete pNewPieceGroup;
        pNewPieceGroup = nullptr;
    }
    return pNewPieceGroup;
}
CPiece* DataSource::FinePiece(QList<CDraw*>& tDrawList) {
    int nLen = tDrawList.count();
    if (nLen == 0) {
        return nullptr;
    }
    int nMaxIndex = 0;//假设第0个面积最大
    tDrawList[0]->CalcRect();
    double nWidth = tDrawList[0]->m_DrawRect.Width() / DATA_UNIT;
    double nHeight = tDrawList[0]->m_DrawRect.Width() / DATA_UNIT;
    double nArea = nWidth * nHeight;
    double tArea = nWidth * nHeight;
    for (int i = 1; i < nLen; i++) {
        CDraw* pDraw = tDrawList[i];
        tDrawList[i]->CalcRect();
        double tWidth = pDraw->m_DrawRect.Width() / DATA_UNIT;
        double tHeight = pDraw->m_DrawRect.Width() / DATA_UNIT;
        tArea = tWidth * tHeight;
        if (tArea > nArea) {//后边查找到面积更大，则置换
            nMaxIndex = i;
            nArea = tArea;
        }
    }
    if (tDrawList[nMaxIndex]->IsClosed() == false) {
        //        show_warning_mesgbox("图形异常","外轮廓非闭合状态");
        //        return nullptr;//外轮廓非闭合则提取失败

        //tDrawList[nMaxIndex]->CloseDraw(0.01);
    }
    //最终得到面积最大的图形，生成裁片轮廓
    CPiece* pPiece = new CPiece();
    CDraw* tDraw = tDrawList[nMaxIndex];
    Curve* tCurve = (Curve*)tDraw;
    if (tCurve->GetEleListNode(0)->getElementType() == ELEMENT_POLYLINE) {
        ElementPolyline* tPolyline = (ElementPolyline*)tCurve->GetEleListNode(0);
        int a = 0;
    }

    pPiece->m_CurveList.append(tDraw);//把轮廓加入到裁片
    //    QString strcolor = CadColor::m_CadColor[1].name();
    //    tDraw->SetDrawPen(strcolor,1);
    tDraw->m_bTemplate = true;
    tDraw->m_nBeContain = 0;
    pPiece->m_pTmDraw = tDraw;
    pPiece->m_npNum = 1;
    QString str = pPiece->m_strTemplateName;
    if (str == "")
        pPiece->m_sName = QString("Blk%1").arg(nMaxIndex);
    else
        pPiece->m_sName = str;

    tDrawList.removeAt(nMaxIndex);//已经把模板放入到裁片类，所以从链表移除模板数据
    //    if(tArea<0.001){
    //        delete tDraw;
    //        return nullptr;
    //    }
    return pPiece;
}

void DataSource::FinePieceElement_1(QList<CDraw*>& tDrawList, CPiece* pPiece)
{
    QString strcolor;
    //    double dSmallSize = try_get_ini_para("m_dSmallSize", "10").toDouble();
    //    double dMidSize = try_get_ini_para("m_dMidSize", "20").toDouble();
    //    dSmallSize *= DATA_UNIT;
    //    dMidSize *= DATA_UNIT;

    int nLen = tDrawList.count();
    CRectEx tPiecerc = pPiece->CalcRect();
    for (int i = 0; i < tDrawList.count(); i++) {
        CDraw* pDraw = tDrawList[i];
        CRectEx trc = pDraw->CalcRect();
        if (tPiecerc.IsInclude(trc)) {//当前图形被裁片包含
            //            if(trc.Width()<=nMidSize && trc.Height()<=nMidSize){//中图形
            //                strcolor = CadColor::m_CadColor[11].name();
            //                pDraw->SetDrawPen(strcolor,11);
            //                if(trc.Width()<=nSmallSize && trc.Height()<=nSmallSize){
            //                    strcolor = CadColor::m_CadColor[9].name();
            //                    pDraw->SetDrawPen(strcolor,9);
            //                }
            //            }

            pDraw->m_bTemplate = false;
            pPiece->m_CurveList.append(pDraw);
            tDrawList.removeAt(i);
            i--;
        }
    }
}
void DataSource::FinePieceElement_2(QList<CDraw*>& tDrawList, CPiece* pPiece)
{
    QString strcolor;
    //    double dSmallSize = try_get_ini_para("m_dSmallSize", "10").toDouble();
    //    double dMidSize = try_get_ini_para("m_dMidSize", "20").toDouble();
    //    dSmallSize *= DATA_UNIT;
    //    dMidSize *= DATA_UNIT;

    int nLen = tDrawList.count();
    CRectEx tPiecerc = pPiece->CalcRect();
    for (int i = 0; i < tDrawList.count(); i++) {
        CDraw* pDraw = tDrawList[i];
        CRectEx trc = pDraw->CalcRect();
        if (tPiecerc.IsInclude(trc)) {//当前图形被裁片包含
            MPoint firstPt = pDraw->GetFirstPoint();
            //判断该点是否在模板曲线内
            if (pPiece->IsPtInCurve(firstPt.toPoint())) {
                //                if(trc.Width()<=nMidSize && trc.Height()<=nMidSize){//中图形
                //                    strcolor = CadColor::m_CadColor[8].name();
                //                    pDraw->SetDrawPen(strcolor,8);
                //                    if(trc.Width()<=nSmallSize && trc.Height()<=nSmallSize){
                //                        strcolor = CadColor::m_CadColor[7].name();
                //                        pDraw->SetDrawPen(strcolor,7);
                //                    }
                //                }
                pDraw->m_nBeContain++;
                pDraw->m_bTemplate = false;
                pPiece->m_CurveList.append(pDraw);
                tDrawList.removeAt(i);
                i--;
            }
        }
    }
}

/** 矩形阵列
 * @brief DataSource::make_array_rectangle
 */
void DataSource::make_array_rectangle(QList<CDraw*>& selList)
{
    bool copyOrigin = false;

    QList<CDraw*> results = makeShapeMatrix(selList, m_nOrigin, m_nArrayRowNum, m_nArrayColumnNum,
        m_dArrayColumnOffset, m_dArrayRowOffset,
        m_dArrayColumnSpace, m_dArrayRowSpace,
        m_nArraySpaceType == 1, m_nArrayColumnDir == 1, m_nArrayRowDir == 0, copyOrigin);
    selList = results;
}

/** 布满阵列
 * @brief DataSource::make_array_full
 */
QList<CDraw*> DataSource::make_array_full(QList<CDraw*>& selList)
{
    QList<CDraw*> results;
    if (selList.size() == 0)
    {
        return results;
    }

    MPoint p = selList[0]->GetFirstPoint();
    int positionX = p.x() + 100;
    int positionY = p.y();

    results = placeFullyOrthogonally(selList, m_nOrigin,
        positionX, positionY, m_dPanelWidth, m_dPanelHeight,
        m_dPieceSpace, m_dPanelEdgeSize,
        m_nArrayAutoGroup == 1, m_nArrayDisableRotate == 1, m_nArrayDelSrcCurve == 1);

    return results;
}

CRectEx DataSource::calcShapeListBox(QList<CDraw*>& shapeList)
{
    CRectEx boundingBox;

    int nLen = shapeList.count();
    for (int i = 0; i < nLen; i++) {
        if (i == 0) {
            boundingBox = shapeList[i]->CalcRect();
        }
        else {
            CRectEx rect = shapeList[i]->CalcRect();
            boundingBox.AddRect(rect);
        }
    }

    return boundingBox;
}

CDraw* DataSource::copyDraw(CDraw* pDraw, int xOffset, int yOffset)
{
    auto drawType = pDraw->getDrawType();
    if (drawType == DRAWTYPE_POINT || drawType == DRAWTYPE_CURVE ||
        drawType == DRAWTYPE_ELLIPSE || drawType == DRAWTYPE_CIRCLE || drawType == DRAWTYPE_TEXT)
    {
        Curve* pCurve = (Curve*)pDraw;

        auto newPCurve = pCurve->Clone();
        newPCurve->TransMove(xOffset, yOffset);
        return newPCurve;
    }
    else if (drawType == DRAWTYPE_GROUP) {
        CGroup* pGroup = (CGroup*)pDraw;

        auto newPGroup = pGroup->Clone();
        newPGroup->TransMove(xOffset, yOffset);
        return newPGroup;
    }
    else if (drawType == DRAWTYPE_PIECE) {
        CPiece* pPiece = (CPiece*)pDraw;

        auto newPiece = pPiece->Clone();
        newPiece->TransMove(xOffset, yOffset);
        return newPiece;
    }

    return nullptr;
}

// ----------------------------------------------------------------------
// purpose       : copy and place origin shapes in matrix form
// ......................................................................
// in prameters  :
// shapeList     : shape to generate shapes as matrix
// originPos     :     0_____1
//                     |     |
//                    2|_____|3
// nRow          : how many rows in the matrix
// nCol          : how many columns in the matrix
// xOffset       : horizontal gap between two shapes
// yOffset       : vertical gap between two shapes
// bShapeGap     : shape gap measured by bounding box or starting point
// toTheRight    : row goes from left to the right or vice versa
// toTheTop      : column goes from bottom to the top or vice versa
// ......................................................................
// out prameters : generated shapes placed in matrix form
// ----------------------------------------------------------------------
QList<CDraw*> DataSource::makeShapeMatrix(QList<CDraw*>& shapeList, int originPos, int nRow, int nCol,
    int xOffset, int yOffset,
    int xSpace, int ySpace,
    bool bShapeGap, bool toTheRight, bool toTheTop, bool copyOrigin)
{
    QList<CDraw*> results;

    int ratio = DATA_UNIT;

    // 原点位置 0：左上角； 1：右上角； 2：右下角； 3：左下角
    // originPos == 3 (left bot corner)
    int xSign = toTheRight ? 1 : -1;
    int ySign = toTheTop ? 1 : -1;

    // left top corner
    if (originPos == 0)
    {
        xSign = toTheRight ? 1 : -1;
        ySign = toTheTop ? -1 : 1;
    }
    // right top corner
    else if (originPos == 1)
    {
        xSign = toTheRight ? -1 : 1;
        ySign = toTheTop ? -1 : 1;
    }
    // right bot corner
    else if (originPos == 2)
    {
        xSign = toTheRight ? -1 : 1;
        ySign = toTheTop ? 1 : -1;
    }

    CRectEx boundingBox = calcShapeListBox(shapeList);
    int w = boundingBox.Width();
    int h = boundingBox.Height();

    for (int i = 0; i < nCol; i++)
    {
        for (int j = 0; j < nRow; j++)
        {
            for (auto pShape : shapeList)
            {
                if (!pShape) { continue; }
                if (!copyOrigin && i == 0 && j == 0) { continue; }

                int localXStart = (bShapeGap ? w : 0);
                int localYStart = (bShapeGap ? h : 0);
                int localXGap = ratio * (bShapeGap ? xSpace : xOffset);
                int localYGap = ratio * (bShapeGap ? ySpace : yOffset);

                int curXOffset = i * (localXStart + localXGap) * (xSign);
                int curYOffset = j * (localYStart + localYGap) * (ySign);

                CDraw* pNewShape = copyDraw(pShape, curXOffset, curYOffset);
                if (pNewShape)
                {
                    results.push_back(pNewShape);
                }
            }
        }
    }

    //qDebug() << "matrix size ：" << results.size() << "." << endl;

    return results;
}

// ----------------------------------------------------------------------
// purpose            : copy and place origin shapes in the rectangle area
//                      orthogonally as many as possible
// in prameters       :
// shapeList          : shape to generate shapes as matrix
// postionX           : x coordinate of the top left corner of the container
// postionY           : y coordinate of the top left corner of the container
// containerWidth     : width of the container
// containerHeight    : height of the container
// componentGap       : mim distance of two components
// margin             : mim distance from component to container border
// bCombinationFreely : ???
// bAllowRotation     : allow rotate original shapes or not
// bDeleteOriginShape : delete original shapes or not
// ......................................................................
// out prameters   : generated shapes placed fully and orthogonally in the container
// ----------------------------------------------------------------------
QList<CDraw*> DataSource::placeFullyOrthogonally(QList<CDraw*>& shapeList,
    int originPos, int positionX, int positionY, int containerWidth, int containerHeight,
    int componentGap, int margin, bool bCombinationFreely, bool bAllowRotation, bool bDeleteOriginShape)
{
    QList<CDraw*> results;

    int ratio = DATA_UNIT;
    int localW = ratio * containerWidth;
    int localH = ratio * containerHeight;
    int localMargin = ratio * margin;

    CRectEx container(positionX + localMargin, positionY + localMargin, positionX + localW - localMargin, positionY + localH - localMargin);
    int containerW = container.Width();
    int containerH = container.Height();

    CRectEx box = shapeList[0]->CalcRect();
    for (int i = 1; i < shapeList.size(); i++)
    {
        auto rectLocal = shapeList[i]->CalcRect();
        box.AddRect(rectLocal);
    }

    int w = box.Width();
    int h = box.Height();

    int nRow = abs(containerH / h);
    int nCol = abs(containerW / w);

    if (bAllowRotation)
    {
    }

    bool copyOrigin = true;

    auto tempResults = makeShapeMatrix(shapeList, originPos, nRow, nCol,
        componentGap, componentGap, componentGap, componentGap,
        true, true, true, copyOrigin);

    results += tempResults;

    return results;
}

/** 选中图形向前移一位
 * @brief CadMgr2D::manualSort_forward
 */
void DataSource::manualSort_forward()
{
    if (m_SelList.count() != 1) {
        return;
    }
    int nLen = m_DrawList.count();

    CDraw* pDraw = m_SelList[0];
    for (int i = 0; i < nLen; i++) {
        if (pDraw == m_DrawList[i]) {
            if (i == 0) {
                return;
            }
            CDraw* tDraw = m_DrawList[i - 1];
            m_DrawList[i - 1] = pDraw;
            m_DrawList[i] = tDraw;
            break;
        }
    }
}

/** 选中图形向后移一位
 * @brief CadMgr2D::manualSort_back
 */
void DataSource::manualSort_back()
{
    if (m_SelList.count() != 1) {
        return;
    }
    int nLen = m_DrawList.count();

    CDraw* pDraw = m_SelList[0];
    for (int i = 0; i < nLen; i++) {
        if (pDraw == m_DrawList[i]) {
            if (i == nLen - 1) {
                return;
            }
            CDraw* tDraw = m_DrawList[i + 1];
            m_DrawList[i + 1] = pDraw;
            m_DrawList[i] = tDraw;
            break;
        }
    }
}

/** 按序号手动排序
 * @brief CadMgr2D::manualSort_index
 * @param nIndex
 */
void DataSource::manualSort_index(int nIndex)
{
    if (m_SelList.count() != 1) {
        return;
    }
    int nLen = m_DrawList.count();

    if (nIndex < 1) {
        nIndex = 1;
    }
    else if (nIndex > nLen) {
        nIndex = nLen;
    }
    nIndex--;

    CDraw* pDraw = m_SelList[0];
    for (int i = 0; i < nLen; i++) {
        if (pDraw == m_DrawList[i]) {
            m_DrawList.removeAt(i);
            m_DrawList.insert(nIndex, pDraw);
            break;
        }
    }
    ClearAllSelect();
}

void DataSource::fresh_FastMoveData()
{
    //重新计算空走数据
    BusinessUtility::generateEmptyMoveEdges(m_DrawList);
}


/** 前进后退功能，记录每一步cad操作，为前进后退功能提供数据源
 * @brief DataSource::AddNewDo
 * @param strCurSelCadId
 * @param nSendSignals 0.不需要像调用此函数的CAD发送回调信号  1.需要发送回调信号
 */
void DataSource::AddNewDo(QString strCurSelCadId, int nSendSignals)
{
    //重新计算空走数据
    // QMutexLocker locker(&_sourct_mutex);
    //source_lock("AddNewDo");//lxz
    BusinessUtility::generateEmptyMoveEdges(m_DrawList);
    //source_unlock("AddNewDo");//lxz

    m_strCurSelCadId = strCurSelCadId;
    QDir dir;
    if (!dir.exists(m_strAddDoDir)) {
        dir.mkdir(m_strAddDoDir);
    }
    QString curPath = m_strAddDoDir + "/";
    QString fileName;

    QStringList strlist = get_all_file(curPath, "yzt");
    int nLen = strlist.count();
    //如果文件数量大于m_nCurStepIndex时，添加了新的动作，需要把后面较大的文件都删除
    for (int i = 0; i < nLen; i++) {
        QString strFleIndex = strlist[i].remove(".yzt");
        int nFileIndex = strFleIndex.toInt();
        if (nFileIndex > m_nCurStepIndex) {
            QFile::remove(curPath + strlist[i] + ".yzt");
        }
    }
    strlist.clear();
    strlist = get_all_file(curPath, "yzt");
    nLen = strlist.count();

    int nBackStepIndex = (nLen) % m_nMaxBackStep;
    if (nBackStepIndex == 0 && nLen == m_nMaxBackStep) {//文件数量已满，需要把最低序号文件删除，其他文件全部重命名
        QString strDelete = curPath + "0.yzt";
        //删除文件
        if (!QFile::remove(strDelete)) {
            qDebug() << "Failed to delete file:" << strDelete;
        }
        for (int i = 1; i < m_nMaxBackStep; i++) {
            QFile file(curPath + QString("%1.yzt").arg(i));
            if (file.exists()) {
                file.rename(curPath + QString("%1.yzt").arg(i - 1));
            }
        }
        fileName.setNum(m_nMaxBackStep - 1);
        QString newfile = curPath + (fileName + ".yzt");
        WriteDataFile(newfile);
        m_nCurStepIndex = m_nMaxBackStep - 1;
    }

    else if (nBackStepIndex == 0 && nLen == 0) {//文件为空
        fileName.setNum(0);
        QString newfile = curPath + (fileName + ".yzt");
        WriteDataFile(newfile);
        m_nCurStepIndex = 0;
    }
    else if (nBackStepIndex < (m_nMaxBackStep) && nLen != 0) {//文件数量不饱和
        fileName.setNum(nBackStepIndex);
        QString newfile = curPath + (fileName + ".yzt");
        WriteDataFile(newfile);
        m_nCurStepIndex = nBackStepIndex;
    }

    //计算加工曲线长度与空走曲线长度
    CalDrawListLengthInfo();
    //更新当前曲线状态，用于qml做显示调整，比如某些按钮要灰掉
    TellQmlStateChange();
    //重新提取捕捉的图形端点
    GetDrawCatchPt();
    //更新图层信息
    updateLayerList();
    //记录当前图形发生变化，设置为未保存状态
    if (m_nFinishSaveFile == 1) {
        emit setFinishSaveFile(m_strCurSelCadId, 0);
    }
    m_nFinishSaveFile = 0;
    if (nSendSignals == 1) {
        emit add_new_do();
    }
}

/** Ctrl+Z 后退响应
         * @brief CadMgr2D::MoveBake
         */
void DataSource::MoveBake()
{
    QString curPath = m_strAddDoDir + "/";
    QString fileName;
    int nOldStepIndex = m_nCurStepIndex;
    if (m_nCurStepIndex - 1 < 0) {
        m_nCurStepIndex = 0;
    }
    else {
        m_nCurStepIndex--;
    }
    fileName.setNum(m_nCurStepIndex);
    curPath += (fileName + ".yzt");
    if (nOldStepIndex != m_nCurStepIndex) {
        ReadDataFile(curPath);
    }
}
/** Ctrl+Y 前进响应
         * @brief CadMgr2D::MoveForward
         */
void DataSource::MoveForward()
{
    QDir dir;
    if (!dir.exists(m_strAddDoDir)) {
        dir.mkdir(m_strAddDoDir);
    }
    QString curPath = m_strAddDoDir + "/";
    QString fileName;

    QStringList strlist = get_all_file(curPath, "yzt");
    int nLen = strlist.count();
    int nOldStepIndex = m_nCurStepIndex;
    if (m_nCurStepIndex + 1 >= nLen) {
        m_nCurStepIndex = nLen - 1;
    }
    else {
        m_nCurStepIndex++;
    }
    fileName.setNum(m_nCurStepIndex);
    curPath += (fileName + ".yzt");
    if (nOldStepIndex != m_nCurStepIndex) {
        ReadDataFile(curPath);
    }
}

/** 通过判断前进后退缓存文件数量判断当前前进和后退实时状态
 * @brief DataSource::GetForwardStd
 * @return 0.当前是最新一步，没法操作前进  1.当前不是最新一步
 */
int DataSource::GetForwardStd()
{
    int nRes = 0;
    QDir dir;
    if (!dir.exists(m_strAddDoDir)) {
        dir.mkdir(m_strAddDoDir);
    }
    QString curPath = m_strAddDoDir + "/";
    QString fileName;

    QStringList strlist = get_all_file(curPath, "yzt");
    int nLen = strlist.count();
    if (m_nCurStepIndex + 1 >= nLen) {
        nRes = 0;
    }
    else {
        nRes = 1;
    }
    return nRes;
}

//变换(平移、旋转、缩放、镜向)//反向
/** 移动选中的图形
         * @brief CadMgr2D::TransMove
         * @param offsetx 移动目标点X坐标 um单位
         * @param offsety 移动目标点Y坐标 um单位
         */
void DataSource::TransMove(int offsetx, int offsety) {
    if (offsetx == 0 && offsety == 0)
    {
        return;
    }
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("TransMove");//lxz
    foreach(auto pDraw, m_SelList) {
        if (pDraw == nullptr) {
            continue;
        }

        pDraw->TransMove(offsetx, offsety);
    }
    CalSelectRect();
    //source_unlock("TransMove");//lxz
    //AddNewDo(m_strCurSelCadId);
}

void DataSource::TransMoveDraw(int offsetx, int offsety)
{
    if (offsetx == 0 && offsety == 0)
    {
        return;
    }
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("TransMoveDraw");//lxz
    foreach(auto pDraw, m_DrawList) {
        if (pDraw == nullptr) {
            continue;
        }
        pDraw->TransMove(offsetx, offsety);
    }
    CalSelectRect();
    //source_unlock("TransMoveDraw");//lxz
    //AddNewDo();
}

/** 拖拽缩放图形
         * @brief CadMgr2D::TransDrag
         * @param ptFirst 缩放起点坐标 um单位
         * @param ptMouseMove 缩放终点坐标 um单位
         */
void DataSource::TransDrag(QPoint ptFirst, QPoint ptMouseMove) {
    if (ptFirst == ptMouseMove)
    {
        return;
    }

    int   x = 0;
    int   y = 0;
    short dirx = 1;
    short diry = 1;
    double tol = 1e-6;

    switch (m_nOrigin)
    {
    case 0:
    {
        //左上角

        x = m_SelRect.Xmin;
        y = m_SelRect.Ymin;
        dirx = 1;
        diry = 1;
        break;
    }
    case 1:
    {
        //原点再右上角
        x = m_SelRect.Xmin;
        y = m_SelRect.Ymin;
        dirx = 1;
        diry = 1;
        break;
    }
    case 2:
    {
        //右下角
        x = m_SelRect.Xmax;
        y = m_SelRect.Ymax;
        dirx = -1;
        diry = -1;
        break;
    }
    case 3:
    {
        //左下角
        x = m_SelRect.Xmin;
        y = m_SelRect.Ymax;
        dirx = 1;
        diry = -1;
        break;
    }
    default:break;
    }

    x = m_SelRect.Xmin;
    y = m_SelRect.Ymin;
    dirx = 1;
    diry = 1;

    double xratio1 = 1;
    double yratio1 = 1;
    double xratio2 = 1;
    double yratio2 = 1;

    double width = m_SelRect.Width();
    if (abs(width) > tol)
    {
        xratio1 = (ptFirst.x() - x) / width;
        xratio2 = (ptMouseMove.x() - x) / width;
    }
    else
    {
        xratio2 = 1;
    }

    double height = m_SelRect.Height();
    if (abs(height) > tol)
    {
        yratio1 = (ptFirst.y() - y) / height;
        yratio2 = (ptMouseMove.y() - y) / height;
    }
    else
    {
        yratio2 = 1;
    }
    xratio1 = xratio1 * dirx;
    xratio2 = xratio2 * dirx;
    yratio1 = yratio1 * diry;
    yratio2 = yratio2 * diry;

    double ratio = qMin(qFabs(xratio1), qFabs(yratio1));

    ratio = qMin(qFabs(xratio2), qFabs(yratio2));
    if (width != 0.0 && height != 0.0) {
        xratio2 = ratio * SIGN(xratio2);
        yratio2 = ratio * SIGN(yratio2);
    }
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("TransDrag");//lxz
    foreach(auto pDraw, m_SelList) {
        if (pDraw == nullptr) {
            continue;
        }
        pDraw->TransDrag(xratio2, yratio2, x, y);
    }
    //重新计算空走数据
    BusinessUtility::generateEmptyMoveEdges(m_DrawList);
    //source_unlock("TransDrag");//lxz
    CalSelectRect();
    //AddNewDo(m_strCurSelCadId);
}

/** 旋转选中图形
         * @brief CadMgr2D::TransRotate
         * @param ptFirst 旋转起点
         * @param ptMouseMove 旋转终点，通过图形中心，起点和终点 得到以中心为顶点的旋转角度
         */
void DataSource::TransRotate(QPoint ptFirst, QPoint ptMouseMove, QPoint ptPre) {
    if (ptFirst == ptMouseMove)
    {
        return;
    }
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("TransRotate");//lxz
    int cx;
    int cy;
    double angle = 0.0;
    double zero = 1e-6;

    QPoint center = m_SelRect.CenterPoint();
    cx = center.x();
    cy = center.y();
    bool ccw = false;
    if (ptFirst != ptMouseMove)
    {
        angle = CadMath::CalAngle(center, ptFirst, ptMouseMove);
        ccw = GeoUtility::isCCW(GeoUtility::toMPoint(center), GeoUtility::toMPoint(ptFirst), GeoUtility::toMPoint(ptMouseMove), GeoUtility::toMPoint(ptPre));
    }

    if (abs(angle) > zero)
    {
        foreach(auto pDraw, m_SelList) {
            if (pDraw == nullptr) {
                continue;
            }
            pDraw->TransRotate(cx, cy, angle, false);
        }
        CalSelectRect();
    }

    //重新计算空走数据
    BusinessUtility::generateEmptyMoveEdges(m_DrawList);
    //source_unlock("TransRotate");//lxz
    update();

    //    AddNewDo(m_strCurSelCadId);
}

/** 改变图形旋向，使图形起点变终点，终点变起点，改变方向
         * @brief CadMgr2D::TransDir
         */
void DataSource::TransDir()
{
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("TransDir");//lxz
    foreach(auto pDraw, m_SelList) {
        if (pDraw == nullptr) {
            continue;
        }
        if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
            CGroup* pGroup = ((CGroup*)pDraw);
            foreach(auto tDraw, pGroup->m_GroupList) {
                tDraw->TransDir();
            }
        }
        else if (pDraw->getDrawType() == DRAWTYPE_CURVE)
            pDraw->TransDir();
    }
    //source_unlock("TransDir");//lxz
    //AddNewDo(m_strCurSelCadId);
}

//
/** 移动CAD幅面上图元
         * @brief CadMgr2D::TransDrawMove
         * @param offsetx
         * @param offsety
         */
void DataSource::TransDrawMove(int offsetx, int offsety) {
    if (offsetx == 0 && offsety == 0)
    {
        return;
    }
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("TransDrawMove");//lxz
    foreach(auto pDraw, m_DrawList) {
        if (pDraw == nullptr) {
            continue;
        }
        pDraw->TransMove(offsetx, offsety);
    }
    CalSelectRect();
    if (m_DrawList.count() != 0) {
        //AddNewDo(m_strCurSelCadId);
    }
    //source_unlock("TransDrawMove");//lxz
}

/** X方向镜像选中图元，镜像参考线为图形中心点X坐标对应的一条竖线
         * @brief CadMgr2D::XMirror
         */
void DataSource::XMirror(void) {
    int nLen = m_SelList.size();
    if (nLen == 0)
        return;
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("XMirror");//lxz
    CalSelectRect();

    int x = m_SelRect.CenterPoint().x();

    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_SelList[i];
        if (pDraw == nullptr) {
            continue;
        }
        pDraw->XMirror(x);
    }
    CalSelectRect();
    //    update();
        //重新计算空走数据
    BusinessUtility::generateEmptyMoveEdges(m_DrawList);
    //source_unlock("XMirror");//lxz
    //    AddNewDo(m_strCurSelCadId);
}

/** Y方向镜像选中图元，镜像参考线为图形中心点Y坐标对应的一条竖线
         * @brief CadMgr2D::YMirror
         */
void DataSource::YMirror(void) {
    int nLen = m_SelList.size();
    if (nLen == 0)
        return;
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("YMirror");//lxz
    CalSelectRect();

    int y = m_SelRect.CenterPoint().y();

    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_SelList[i];
        if (pDraw == nullptr) {
            continue;
        }
        pDraw->YMirror(y);
    }
    CalSelectRect();
    //重新计算空走数据
    BusinessUtility::generateEmptyMoveEdges(m_DrawList);
    //source_unlock("YMirror");//lxz
    update();
    //AddNewDo(m_strCurSelCadId);
}

//图形对齐///////////////////////////////////////////////
/** 移动图形到X Y最小坐标对应的角落
         * @brief CadMgr2D::OnMovePageYminXmin
         */
void DataSource::OnMovePageYminXmin()
{
    int offsetx, offsety;
    offsetx = offsety = 0;

    double dPageSizeX = 0;
    double dPageSizeY = 0;
    if (m_nCoorType == 1)//原点在幅面中心
    {
        dPageSizeX = -1.0 * m_nPageX / 2;
        dPageSizeY = -1.0 * m_nPageY / 2;

        //获得选中图形的中心点位置
        CRectEx selRect = CalSelectRect();//m_CadMgr.m_SelRect;
        QPoint pt = selRect.CenterPoint();

        //将选中图形放到幅面的一个角时，到幅面边框的距离
        double lenx = selRect.Width() * 0.5;
        double leny = selRect.Height() * 0.5;

        QPoint cenPt = QPoint(int(lenx + dPageSizeX), int(leny + dPageSizeY));

        offsetx = cenPt.x() - pt.x();
        offsety = cenPt.y() - pt.y();
        TransMove(offsetx, offsety);
    }
    else
    {
        dPageSizeX = 0;
        dPageSizeY = 0;

        //获得选中图形的中心点位置
        CRectEx selRect = CalSelectRect();//m_CadMgr.m_SelRect;
        QPoint pt = selRect.CenterPoint();

        //将选中图形放到幅面的一个角时，到幅面边框的距离
        double lenx = selRect.Width() * 0.5;
        double leny = selRect.Height() * 0.5;

        QPoint cenPt = QPoint(int(lenx + dPageSizeX), int(leny + dPageSizeY));

        offsetx = cenPt.x() - pt.x();
        offsety = cenPt.y() - pt.y();
        TransMove(offsetx, offsety);
    }
    //update();
}
/** 移动图形到Y最小坐标 X最大坐标对应的角落
         * @brief CadMgr2D::OnMovePageYminXmax
         */
void DataSource::OnMovePageYminXmax()
{
    int offsetx, offsety;
    offsetx = offsety = 0;
    double dPageSizeX = 0;
    double dPageSizeY = 0;
    if (m_nCoorType == 1)//原点在幅面中心
    {
        dPageSizeX = m_nPageX;
        dPageSizeY = m_nPageY;

        //获得选中图形的中心点位置
        CRectEx selRect = CalSelectRect();//m_CadMgr.m_SelRect;
        QPoint pt = selRect.CenterPoint();

        //将选中图形放到幅面的一个角时，到幅面边框的距离
        double lenx = selRect.Width() * 0.5;
        double leny = selRect.Height() * 0.5;

        QPoint cenPt = QPoint(int(dPageSizeX / 2 - lenx), int(leny + (-dPageSizeY / 2)));

        offsetx = cenPt.x() - pt.x();
        offsety = cenPt.y() - pt.y();
        TransMove(offsetx, offsety);
    }
    else
    {
        dPageSizeX = m_nPageX;
        dPageSizeY = 0.0001;

        //获得选中图形的中心点位置
        CRectEx selRect = CalSelectRect();//m_CadMgr.m_SelRect;
        QPoint pt = selRect.CenterPoint();

        //将选中图形放到幅面的一个角时，到幅面边框的距离
        double lenx = selRect.Width() * 0.5;
        double leny = selRect.Height() * 0.5;

        QPoint cenPt = QPoint(int(dPageSizeX - lenx - 0.0001), int(leny + 0.0001));

        offsetx = cenPt.x() - pt.x();
        offsety = cenPt.y() - pt.y();
        TransMove(offsetx, offsety);
    }

    //update();
}

/** 移动图形到 Y最大坐标 X最小坐标对应的角落
         * @brief CadMgr2D::OnMovePageYmaxXmin
         */
void DataSource::OnMovePageYmaxXmin()
{
    int offsetx, offsety;
    offsetx = offsety = 0;

    double dPageSize = 0;
    if (m_nCoorType == 1)//原点在幅面中心
    {
        dPageSize = m_nPageX;

        //获得选中图形的中心点位置
        CRectEx selRect = CalSelectRect();//m_CadMgr.m_SelRect;
        QPoint pt = selRect.CenterPoint();

        //将选中图形放到幅面的一个角时，到幅面边框的距离
        double lenx = selRect.Width() * 0.5;
        double leny = selRect.Height() * 0.5;

        QPoint cenPt = QPoint(int(lenx - m_nPageX / 2), int(m_nPageY / 2 - leny));

        offsetx = cenPt.x() - pt.x();
        offsety = cenPt.y() - pt.y();
        TransMove(offsetx, offsety);
    }
    else
    {
        dPageSize = m_nPageY;
        //获得选中图形的中心点位置
        CRectEx selRect = CalSelectRect();//m_CadMgr.m_SelRect;
        QPoint pt = selRect.CenterPoint();

        //将选中图形放到幅面的一个角时，到幅面边框的距离
        double lenx = selRect.Width() * 0.5;
        double leny = selRect.Height() * 0.5;

        QPoint cenPt = QPoint(int(lenx + 0.0001), int(m_nPageY - leny - 0.0001));

        offsetx = cenPt.x() - pt.x();
        offsety = cenPt.y() - pt.y();
        TransMove(offsetx, offsety);
    }
    //    update();
}

/** 移动图形到 Y最大坐标 X最大坐标对应的角落
         * @brief CadMgr2D::OnMovePageYmaxXmax
         */
void DataSource::OnMovePageYmaxXmax()
{
    int offsetx, offsety;
    offsetx = offsety = 0;
    double dPageSizeX = 0;
    double dPageSizeY = 0;
    if (m_nCoorType == 1)//原点在幅面中心
    {
        dPageSizeX = m_nPageX;
        dPageSizeY = m_nPageY;

        //获得选中图形的中心点位置
        CRectEx selRect = CalSelectRect();//m_CadMgr.m_SelRect;
        QPoint pt = selRect.CenterPoint();

        //将选中图形放到幅面的一个角时，到幅面边框的距离
        double lenx = selRect.Width() * 0.5;
        double leny = selRect.Height() * 0.5;

        QPoint cenPt = QPoint(int(dPageSizeX / 2 - lenx), int(dPageSizeY / 2 - leny));

        offsetx = cenPt.x() - pt.x();
        offsety = cenPt.y() - pt.y();
        TransMove(offsetx, offsety);
    }
    else
    {
        dPageSizeX = m_nPageX;
        dPageSizeY = m_nPageY;

        //获得选中图形的中心点位置
        CRectEx selRect = CalSelectRect();//m_CadMgr.m_SelRect;
        QPoint pt = selRect.CenterPoint();

        //将选中图形放到幅面的一个角时，到幅面边框的距离
        double lenx = selRect.Width() * 0.5;
        double leny = selRect.Height() * 0.5;

        QPoint cenPt = QPoint(int(dPageSizeX - lenx - 0.0001), int(dPageSizeY - leny - 0.0001));

        offsetx = cenPt.x() - pt.x();
        offsety = cenPt.y() - pt.y();
        TransMove(offsetx, offsety);
    }
    //    update();
}
/** 移动图形到 幅面中心，图形中心与幅面中心重合
         * @brief CadMgr2D::OnRbnMovetocenter
         */
void DataSource::OnRbnMovetocenter()
{
    CRectEx pageRect;

    if (m_nCoorType == 1)//原点在幅面中心
    {
        pageRect.Xmin = -m_nPageX / 2;
        pageRect.Ymin = -m_nPageY / 2;

        pageRect.Xmax = m_nPageX / 2;
        pageRect.Ymax = m_nPageY / 2;
    }
    else
    {
        pageRect.Xmin = 0;
        pageRect.Ymin = 0;

        pageRect.Xmax = m_nPageX;
        pageRect.Ymax = m_nPageY;
    }

    QPoint cenPt = pageRect.CenterPoint();
    m_SelRect = CalSelectRect();
    QPoint pt = m_SelRect.CenterPoint();
    int offsetx = cenPt.x() - pt.x();
    int offsety = cenPt.y() - pt.y();

    TransMove(offsetx, offsety);

    //    update();
}

void DataSource::OnRbnMovetomovepos(QPoint ptMovePos)
{
    if (m_DrawList.count() == 0) {
        return;
    }
    MPoint firstPt = m_DrawList[0]->GetFirstPoint();

    //    QVariant tVar;
    //    tVar = try_get_ini_para("m_dMovePosX", "0");
    //    ptMovePos.setX(tVar.toDouble());
    //    tVar = try_get_ini_para("m_dMovePosY", "0");
    //    ptMovePos.setY(tVar.toDouble());

    QPoint pt = QPoint(ptMovePos.x() * DATA_UNIT, ptMovePos.y() * DATA_UNIT);
    int offsetx = pt.x() - firstPt.x();
    int offsety = pt.y() - firstPt.y();

    TransDrawMove(offsetx, offsety);

    //    update();
}

//对齐 功能///////////////////////////////////
/** 所有选中图形X方向 小坐标对齐，例如原点在左上角，则此函数表示左对齐
         * @brief CadMgr2D::ArrangeXmin
         */
void DataSource::ArrangeXmin(void)
{
    CDraw* pDraw;
    int x;

    int nLen = m_SelList.size();
    if (nLen <= 0)
        return;
    else if (nLen == 1)//如果只选一个图形则向原点方向靠齐
    {
        if (m_nEnableAlignSingleCurve == 0) {
            return;
        }
        x = 0;
    }
    else {
        //计算左边范围
        //pDraw = m_SelList[0];
        //x = pDraw->m_DrawRect.Xmin;
        x = m_SelRect.Xmin;
    }
    //平移
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("ArrangeXmin");//lxz
    for (int i = 0; i < nLen; i++) {
        pDraw = m_SelList[i];
        pDraw->TransMove(x - pDraw->m_DrawRect.Xmin, 0);
    }
    //source_unlock("ArrangeXmin");//lxz
    CalSelectRect();
}
/** 所有选中图形X方向 较大坐标方向对齐，例如原点在左上角，此函数表示右对齐
         * @brief CadMgr2D::ArrangeXmax
         */
void DataSource::ArrangeXmax(void)
{
    CDraw* pDraw;
    int x;

    int nLen = m_SelList.size();
    if (nLen <= 0)
        return;
    else if (nLen == 1)//如果只选一个图形则向原点方向靠齐
    {
        if (m_nEnableAlignSingleCurve == 0) {
            return;
        }
        x = m_nPageX;
    }
    else {
        //计算左边范围
//        pDraw = m_SelList[0];
//        x = pDraw->m_DrawRect.Xmax;
        x = m_SelRect.Xmax;
    }
    //平移
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("ArrangeXmax");//lxz
    for (int i = 0; i < nLen; i++) {
        pDraw = m_SelList[i];
        pDraw->TransMove(x - pDraw->m_DrawRect.Xmax, 0);
    }
    //source_unlock("ArrangeXmax");//lxz
    CalSelectRect();
}
/** 所有选中图形 Y方向 较大坐标方向对齐，例如原点在左上角，此函数表示顶部对齐
         * @brief CadMgr2D::ArrangeYmax
         */
void DataSource::ArrangeYmax(void)
{
    CDraw* pDraw;
    int y;

    int nLen = m_SelList.size();
    if (nLen <= 0)
        return;
    else if (nLen == 1)//如果只选一个图形则向原点方向靠齐
    {
        if (m_nEnableAlignSingleCurve == 0) {
            return;
        }
        y = m_nPageY;
    }
    else {
        //计算上边范围
//        pDraw = m_SelList[0];
//        y = pDraw->m_DrawRect.Ymax;
        y = m_SelRect.Ymax;
    }
    //平移
    for (int i = 0; i < nLen; i++) {
        pDraw = m_SelList[i];
        pDraw->TransMove(0, y - pDraw->m_DrawRect.Ymax);
    }
    CalSelectRect();
}
/** 所有选中图形 Y方向 较小坐标方向对齐，例如原点在左上角，此函数表示底部对齐
         * @brief CadMgr2D::ArrangeYmin
         */
void DataSource::ArrangeYmin(void)
{
    CDraw* pDraw;
    int y;

    int nLen = m_SelList.size();
    if (nLen <= 0)
        return;
    else if (nLen == 1)//如果只选一个图形则向原点方向靠齐
    {
        if (m_nEnableAlignSingleCurve == 0) {
            return;
        }
        y = 0;
    }
    else {
        //计算下边范围
//        pDraw = m_SelList[0];
//        y = pDraw->m_DrawRect.Ymin;
        y = m_SelRect.Ymin;
    }
    //平移
    for (int i = 0; i < nLen; i++) {
        pDraw = m_SelList[i];
        pDraw->TransMove(0, y - pDraw->m_DrawRect.Ymin);
    }
    CalSelectRect();
}
/** X方向中点对齐
         * @brief CadMgr2D::ArrangeXCenter
         */
void DataSource::ArrangeXCenter(void)
{
    CDraw* pDraw;
    int x;

    int nLen = m_SelList.size();
    if (nLen <= 0)
        return;
    else if (nLen == 1)//如果只选一个图形则向原点方向靠齐
    {
        if (m_nEnableAlignSingleCurve == 0) {
            return;
        }
        x = m_nPageX / 2;
    }
    else {
        //计算中心
//        pDraw = m_SelList[0];
//        x = pDraw->m_DrawRect.CenterPoint().x();
        x = m_SelRect.CenterPoint().x();
    }
    //平移
    for (int i = 0; i < nLen; i++) {
        pDraw = m_SelList[i];
        pDraw->TransMove(x - pDraw->m_DrawRect.CenterPoint().x(), 0);
    }
    CalSelectRect();
}
/** Y方向中点对齐
         * @brief CadMgr2D::ArrangeYCenter
         */
void DataSource::ArrangeYCenter(void)
{
    CDraw* pDraw;
    int y;

    int nLen = m_SelList.size();
    if (nLen <= 0)
        return;
    else if (nLen == 1)//如果只选一个图形则向原点方向靠齐
    {
        if (m_nEnableAlignSingleCurve == 0) {
            return;
        }
        y = m_nPageY / 2;
    }
    else {
        //计算中心
//        pDraw = m_SelList[0];
//        y = pDraw->m_DrawRect.CenterPoint().y();
        y = m_SelRect.CenterPoint().y();
    }
    //平移
    for (int i = 0; i < nLen; i++) {
        pDraw = m_SelList[i];
        pDraw->TransMove(0, y - pDraw->m_DrawRect.CenterPoint().y());
    }
    CalSelectRect();
}

/** X方向图形之间等间距排列
         * @brief CadMgr2D::ArrangeSameDisX
         */
void DataSource::ArrangeSameDisX(void)
{
    int nSize = m_SelList.size();
    if (nSize <= 2)
    {
        return;
    }

    //将图元按中心位置水平从左至右重新排序
    CDraw* pDraw = nullptr;
    QVector<CDraw*> m_Array1;
    m_Array1.resize(nSize);
    for (int i = 0; i < nSize; i++)
    {
        pDraw = m_SelList[i];
        m_Array1[i] = (pDraw);
    }

    CDraw* pCurDraw;

    for (int i = 0; i < nSize; i++) {
        pDraw = m_Array1[i];
        for (int j = i + 1; j < nSize; j++) {
            pCurDraw = m_Array1[j];
            if (pCurDraw->m_DrawRect.CenterPoint().x() < pDraw->m_DrawRect.CenterPoint().x()) {
                CDraw* temp = m_Array1[i];
                m_Array1[i] = m_Array1[j];
                m_Array1[j] = temp;
            }
        }
    }

    //计算图元之间等间距的间隔
    int total_dis = 0;
    int dis;
    pDraw = m_Array1[0];
    for (int i = 1; i < nSize; i++) {
        pCurDraw = m_Array1[i];

        total_dis += int(pCurDraw->m_DrawRect.CenterPoint().x() -
            pDraw->m_DrawRect.CenterPoint().x() -
            pDraw->m_DrawRect.Width() * 0.5 -
            pCurDraw->m_DrawRect.Width() * 0.5);

        pDraw = pCurDraw;
    }
    dis = total_dis / (nSize - 1);

    //对图元进行移动
    pDraw = m_Array1[0];
    for (int i = 1; i < nSize - 1; i++) {
        pCurDraw = m_Array1[i];
        int Xoffset = int(pDraw->m_DrawRect.Xmax + dis +
            pCurDraw->m_DrawRect.Width() * 0.5 - pCurDraw->m_DrawRect.CenterPoint().x());

        if (0 != Xoffset)
        {
            pCurDraw->TransMove(Xoffset, 0);
        }
        pDraw = pCurDraw;
    }

    m_Array1.clear();

    CalSelectRect();
}

/** Y方向图形之间等间距排列
         * @brief CadMgr2D::ArrangeSameDisY
         */
void DataSource::ArrangeSameDisY(void)
{
    int nSize = m_SelList.size();
    if (nSize <= 2)
    {
        return;
    }

    //将图元按中心位置水平从左至右重新排序
    //将图元按中心位置水平从左至右重新排序
    CDraw* pDraw = nullptr;
    QVector<CDraw*> m_Array1;
    m_Array1.resize(nSize);
    for (int i = 0; i < nSize; i++)
    {
        pDraw = m_SelList[i];
        m_Array1[i] = (pDraw);
    }

    CDraw* pCurDraw;
    for (int i = 0; i < nSize; i++) {
        pDraw = m_Array1[i];
        for (int j = i + 1; j < nSize; j++) {
            pCurDraw = m_Array1[j];
            if (pCurDraw->m_DrawRect.CenterPoint().y() < pDraw->m_DrawRect.CenterPoint().y()) {
                CDraw* temp = m_Array1[i];
                m_Array1[i] = m_Array1[j];
                m_Array1[j] = temp;
            }
        }
    }

    //计算图元之间等间距的间隔
    int total_dis = 0;
    int dis;
    pDraw = m_Array1[0];
    for (int i = 1; i < nSize; i++) {
        pCurDraw = m_Array1[i];

        total_dis += int(pCurDraw->m_DrawRect.CenterPoint().y() -
            pDraw->m_DrawRect.CenterPoint().y() -
            pDraw->m_DrawRect.Height() / 2.0 -
            pCurDraw->m_DrawRect.Height() / 2.0);

        pDraw = pCurDraw;
    }
    dis = total_dis / (nSize - 1);

    //对图元进行移动
    pDraw = m_Array1[0];
    for (int i = 1; i < nSize - 1; i++) {
        pCurDraw = m_Array1[i];
        int yoffset = int(pDraw->m_DrawRect.Ymax + dis +
            pCurDraw->m_DrawRect.Height() / 2.0 - pCurDraw->m_DrawRect.CenterPoint().y());
        if (0 != yoffset)
        {
            pCurDraw->TransMove(0, yoffset);
        }
        pDraw = pCurDraw;
    }

    m_Array1.clear();
    CalSelectRect();
}

/** 选中图形等宽变换
         * @brief CadMgr2D::ArrangeSameWidth
         */
void DataSource::ArrangeSameWidth(void)
{
    int nLen = m_SelList.size();
    if (nLen < 2)
    {
        return;
    }

    //计算中心
    CDraw* pDraw = m_SelList[0];
    int width = pDraw->m_DrawRect.Width();

    //缩放
    for (int i = 0; i < nLen; i++) {
        pDraw = m_SelList[i];
        int w = pDraw->m_DrawRect.Width();
        if (0 != w)
        {
            double ratio = double(width) / double(w);
            if (1.0 != ratio)
            {
                pDraw->TransDrag(ratio, 1, pDraw->m_DrawRect.CenterPoint().x(), pDraw->m_DrawRect.CenterPoint().y());
            }
        }
    }
}

/** 选中图形等高变换
         * @brief CadMgr2D::ArrangeSameHeight
         */
void DataSource::ArrangeSameHeight(void)
{
    int nLen = m_SelList.size();
    if (nLen < 2)
    {
        return;
    }

    //计算中心
    CDraw* pDraw = m_SelList[0];
    int height = pDraw->m_DrawRect.Height();

    //缩放
    for (int i = 0; i < nLen; i++) {
        pDraw = m_SelList[i];
        int h = pDraw->m_DrawRect.Height();
        if (0 != h)
        {
            double ratio = double(height) / double(h);
            if (1.0 != ratio)
            {
                pDraw->TransDrag(1, ratio, pDraw->m_DrawRect.CenterPoint().x(), pDraw->m_DrawRect.CenterPoint().y());
            }
        }
    }
}

/** 选中图形外框相等变换
         * @brief CadMgr2D::ArrangeSameSize
         */
void DataSource::ArrangeSameSize(void)
{
    int nLen = m_SelList.size();
    if (nLen < 2)
    {
        return;
    }

    //计算中心
    CDraw* pDraw = m_SelList[0];
    int width = pDraw->m_DrawRect.Width();
    int height = pDraw->m_DrawRect.Height();

    //缩放
    for (int i = 0; i < nLen; i++) {
        pDraw = m_SelList[i];
        int w = pDraw->m_DrawRect.Width();
        int h = pDraw->m_DrawRect.Height();
        if (0 != w)
        {
            double ratiow = double(width) / double(w);
            double ratioh = double(height) / double(h);
            if (1.0 != ratiow || ratioh != 1.0)
            {
                pDraw->TransDrag(ratiow, ratioh, pDraw->m_DrawRect.CenterPoint().x(), pDraw->m_DrawRect.CenterPoint().y());
            }
        }
    }
}

//键鼠操作配套响应函数///////////////////////////////////////
/** 设置鼠标模式
         * @brief CadMgr2D::SetViewType
         * @param tViewtype 主模式 VIEWTYPE_SEL VIEWTYPE_DRAW VIEWTYPE_VIEW VIEWTYPE_VISION VIEWTYPE_PTEDIT
         * @param strSubType 子模式 每个主模式下会有多种子模式
         */
void DataSource::SetViewType(int tViewtype, QString strSubType)
{
    m_ViewType = tViewtype;
    m_ViewSubType = strSubType;
    ElementBase::SetEnableEditPoint(0);
    //选择模式
    if (m_ViewType == VIEWTYPE_SEL) {
        set_cursor("default");
        if (m_nCurveMeasure)
        {
            //            delete m_pCurveMeasure;
            //            m_pCurveMeasure = nullptr;
            m_dMeasureLen = 0;
            update();
        }
        m_bIsGridNode = false;
        m_bIsDrawNode = false;
        m_bIsDrawAxisX = false;
        m_bIsDrawAxisY = false;
    }
    else if (m_ViewType == VIEWTYPE_DRAW) {
        if (strSubType == OP_RECTANGLE) {
        }
        else if (m_ViewSubType == OP_SQUARE) {
        }
        else if (m_ViewSubType == OP_LINE) {
        }
        else if (m_ViewSubType == OP_POLYLINE) {
        }
        else if (m_ViewSubType == OP_3PT_ARC) {
        }
    }
    else if (m_ViewType == VIEWTYPE_VIEW) {
        if (m_nCursorType == 0) {
            set_cursor(":/Image/cursor/cursor1.png");
        }
        else {
            set_cursor(":/Image/cursor_deep/cursor1.png");
        }
    }
    else if (m_ViewType == VIEWTYPE_VISION) {
    }
    else if (m_ViewType == VIEWTYPE_PTEDIT) {
        if (m_nCursorType == 0) {
            set_cursor(":/Image/cursor/cursor_edit.png");
        }
        else {
            set_cursor(":/Image/cursor_deep/cursor_edit.png");
        }
        ElementBase::SetEnableEditPoint(1);
    }
    else if (m_ViewType == VIEWTYPE_ORDER) {
        if (m_nCursorType == 0) {
            set_cursor(":/Image/cursor/cursor_edit.png");
        }
        else {
            set_cursor(":/Image/cursor_deep/cursor_edit.png");
        }
    }

    ClearSortList();
    update_mouse_std(m_ViewType);
}

/** 鼠标点击绘图按钮时，调用此函数用于切换当前绘制图形的种类，配合绘图模式下的鼠标操作
         * @brief CadMgr2D::change_style
         * @param style
         */
void DataSource::change_style(QString style) {
    SetViewType(VIEWTYPE_DRAW, style);//将鼠标操作设置为绘图模式
    //    elog("draw"+style);
    m_tCurve = nullptr;
    m_KeySts.nLButtonTimes = 0;
}

/** 处理按下选中图形时图形四周显示的黑色操作图标
         * @brief CadMgr2D::HandleSelptPic
         * @param tselRect
         * @return
         */
int DataSource::HandleSelptPic(CRectEx& tselRect)
{
    int nRes = -1;
    if (m_nEnableSelCurveIcon == 0) {
        return nRes;
    }
    QPoint ptLeftTop(m_SelRect.Xmin, m_SelRect.Ymin);
    QPoint ptRightBottom(m_SelRect.Xmax, m_SelRect.Ymax);
    QPoint ptDevLeftTop = paint_para->m_transform.map(ptLeftTop);
    QPoint ptDevRightBottom = paint_para->m_transform.map(ptRightBottom);
    CRectEx rcSel(ptDevLeftTop, ptDevRightBottom);
    if (rcSel.Width() < MIN_OPERATE_ICON && rcSel.Height() < MIN_OPERATE_ICON) {
        return nRes;
    }
    if (m_ViewType == VIEWTYPE_SEL && m_SelRect.Height() > 2 && m_SelRect.Width() > 2) {
        CRectEx tmp;
        for (int i = 0; i < 9; i++) {
            if (i % 2 == 0) {
                if (tselRect.IntersectRect(m_SelPtPicture[i], tmp) == true)
                {
                    nRes = i;
                    break;
                }
            }
        }

        if (nRes == 0) {//群组
            if (m_SelList.size() == 1) {
                //判断是否是群组，当前选中是群组则点击响应解散群组
                if (m_SelList[0]->getDrawType() == DRAWTYPE_GROUP) {
                    break_sel_group();
                }
                else if (m_SelList[0]->getDrawType() == DRAWTYPE_PIECE) {
                    break_sel_piece();
                }
            }
            else if (m_SelList.size() > 1) {//选中图形多个时，响应群组功能
                if (m_nMachType == 3) {
                    //set_sel_piece();
                }
                else {
                    set_sel_group(); //组合到群组
                }
            }
            AddNewDo(m_strCurSelCadId);
            update();
        }
        else if (nRes == 4) {//移动
            SetViewType(VIEWTYPE_SEL, "SelMove");
        }
        else if (nRes == 2) {//缩放
            SetViewType(VIEWTYPE_SEL, "SelDrag");
        }
        else if (nRes == 6) {//删除
            SetViewType(VIEWTYPE_SEL, "SelDelete");
            DeleteSelDraw();
            AddNewDo(m_strCurSelCadId);
        }
        else if (nRes == 8) {//旋转
            SetViewType(VIEWTYPE_SEL, "SelRotate");
        }
    }

    return nRes;
}

//位图处理界面上点确定时，修改当前选中的图形
void DataSource::GetNewDibFromQml(QImage& tImage) {
    if (m_SelList.size() == 1) {
        Curve* pCurve = (Curve*)m_SelList[0];
        ElementImage* pEleImage = (ElementImage*)(pCurve->GetEleListNode(0));
        pEleImage->m_Image = tImage;
        //pEleImage->SetPaintPara(paint_para);
        update();
    }
}

QImage* DataSource::GetImageFromDraw(CDraw* pDraw)
{
    Curve* pCurve = (Curve*)pDraw;
    ElementImage* pEleImage = (ElementImage*)(pCurve->GetEleListNode(0));
    return &(pEleImage->m_Image);
}

void DataSource::CreatFastMovePath(MPoint ptStart)
{
    QList<CDraw*> tAvoidanceList;
    QString strErr = "";
    int nLen = m_DrawList.count();
    CDraw::SetAvoidLayer(m_nAvoidLayer);
    CDraw::SetEnableAvoidLine(m_nEnableAvoidLine);
    SearchAvoidCurve(tAvoidanceList, m_DrawList);
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_DrawList[i];
        if (pDraw == nullptr) {
            continue;
        }
        pDraw->CreateFastMoveCurve(ptStart, tAvoidanceList, strErr, 0);
        if (pDraw->getLayer() == m_nAvoidLayer && m_nEnableAvoidLine == 1) {
            continue;
        }
        ptStart = pDraw->GetLastPoint();
    }
}

void DataSource::SearchAvoidCurve(QList<CDraw*>& tAvoidanceList, QList<CDraw*> tDrawList)
{
    if (m_nEnableAvoidLine == 0) {
        return;
    }

    int nLen = tDrawList.count();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = tDrawList[i];
        if (pDraw == nullptr) {
            continue;
        }
        if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
            CGroup* pGroup = (CGroup*)pDraw;
            SearchAvoidCurve(tAvoidanceList, pGroup->m_GroupList);
        }
        else if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
            CPiece* pPiece = (CPiece*)pDraw;
            SearchAvoidCurve(tAvoidanceList, pPiece->m_CurveList);
        }
        else {
            if (pDraw->getLayer() == m_nAvoidLayer) {
                tAvoidanceList.append(pDraw);
            }
        }
    }
}

void DataSource::ChangeSelAngle(double dAngle) {
    if (abs(dAngle) < 1e-6)
    {
        return;
    }

    double dRadian = CadMath::AngleToRadian(dAngle);

    int nLen = m_SelList.size();
    bool ccw = true;
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_SelList[i];
        if (pDraw == nullptr) {
            continue;
        }
        pDraw->TransRotate(m_SelRect.CenterPoint().x(), m_SelRect.CenterPoint().y(), dRadian, false);
    }
    CalSelectRect();
    update();
    //重新计算空走数据
    BusinessUtility::generateEmptyMoveEdges(m_DrawList);
    //    AddNewDo(m_strCurSelCadId);
}

/** 对应方向键左
         * @brief DataSource::OnKeyLeft
         */
void DataSource::OnKeyLeft(double dDist) {
    int nMoveLen = dDist * DATA_UNIT;
    int nLen = m_SelList.size();
    if (m_ViewType == VIEWTYPE_SEL && nLen > 0 && nMoveLen != 0) {
        if (m_nOrigin == 0 || m_nOrigin == 3) {//
            nMoveLen *= -1;//表示左移坐标会减小，所以乘于-1
        }
        QMutexLocker locker(&_sourct_mutex);
        //source_lock("OnKeyLeft");//lxz
        for (int i = 0; i < nLen; i++) {
            m_SelList[i]->TransMove(nMoveLen, 0);
        }
        //source_unlock("OnKeyLeft");//lxz
        CalSelectRect();
    }
}
/** 对应方向键右
         * @brief CadMgr2D::OnKeyRight
         */
void DataSource::OnKeyRight(double dDist) {
    int nMoveLen = dDist * DATA_UNIT;
    int nLen = m_SelList.size();
    if (m_ViewType == VIEWTYPE_SEL && m_SelList.size() > 0 && nMoveLen != 0) {
        if (m_nOrigin == 1 || m_nOrigin == 2) {//
            nMoveLen *= -1;//表示右移坐标会减小，所以乘于-1
        }
        //source_lock("OnKeyRight");//lxz
        for (int i = 0; i < nLen; i++) {
            m_SelList[i]->TransMove(nMoveLen, 0);
        }
        //source_unlock("OnKeyRight");//lxz
        CalSelectRect();
    }
}
/** 对应方向键上
         * @brief CadMgr2D::OnKeyUp
         */
void DataSource::OnKeyUp(double dDist) {
    int nMoveLen = dDist * DATA_UNIT;
    int nLen = m_SelList.size();
    if (m_ViewType == VIEWTYPE_SEL && m_SelList.size() > 0 && nMoveLen != 0) {
        if (m_nOrigin == 0 || m_nOrigin == 1) {//
            nMoveLen *= -1;//表示上移坐标会减小，所以乘于-1
        }
        QMutexLocker locker(&_sourct_mutex);
        //source_lock("OnKeyUp");//lxz
        for (int i = 0; i < nLen; i++) {
            m_SelList[i]->TransMove(0, nMoveLen);
        }
        //source_unlock("OnKeyUp");//lxz
        CalSelectRect();
    }
}
/** 对应方向键下
         * @brief DataSource::OnKeyDown
         */
void DataSource::OnKeyDown(double dDist) {
    int nMoveLen = dDist * DATA_UNIT;
    int nLen = m_SelList.size();
    if (m_ViewType == VIEWTYPE_SEL && m_SelList.size() > 0 && nMoveLen != 0) {
        if (m_nOrigin == 2 || m_nOrigin == 3) {//
            nMoveLen *= -1;//表示左移坐标会减小，所以乘于-1
        }
        QMutexLocker locker(&_sourct_mutex);
        //source_lock("OnKeyDown");//lxz
        for (int i = 0; i < nLen; i++) {
            m_SelList[i]->TransMove(0, nMoveLen);
        }
        //source_unlock("OnKeyDown");//lxz
        CalSelectRect();
    }
}

//############################### 图层相关 ###########################
void DataSource::updateLayerList() {
    // 将所有图元绘制出来
    int nNew = -1;
    QVariantList tindex;
    QString nColorList;
    int nColorArr[255] = { 0 };

    emit layer_clearall();
    //遍历所有图层的数据，有数据对应元素赋值为1。
    foreach(auto pDraw, m_DrawList) {
        if (pDraw == nullptr) {
            continue;
        }
        pDraw->GetLayerArr(nColorArr);//判断对应图层号是否有数据
    }
    foreach(auto pDraw, m_SortList) {
        if (pDraw == nullptr) {
            continue;
        }
        pDraw->GetLayerArr(nColorArr);
    }
    m_pLayerInfo->refreshList(nColorArr, LAYERNUM);
    int nLen = m_pLayerInfo->m_LayerList.count();
    for (int i = 0; i < nLen; i++) {
        LayerNode* tNode = m_pLayerInfo->m_LayerList[i];
        m_pLayerInfo->m_LayerList[i]->m_bSelect = false;
        QStringList strTechNameList;
        if (m_nMachType != 3) {
            strTechNameList.append(TECHNAME_0);//cut
            strTechNameList.append(TECHNAME_1);//engrave
        }
        else {
            strTechNameList.append(TECHNAME_2);//point
            strTechNameList.append(TECHNAME_3);//line
            strTechNameList.append(TECHNAME_4);//line_1
        }

        //将图层信息更新到界面上显示
        emit layer_add(tNode->m_nLayer, tNode->m_clrLayer, strTechNameList.at(tNode->m_nTechNameType), tNode->m_nTechNameType, i, false, tNode->m_nVisible, nNew);
    }
}

//接收QML对象列表选中消息
void DataSource::GetQmlSelLayer(QVariantList tindex)
{
    ClearAllSelect(0);

    int nLen = m_pLayerInfo->m_LayerList.count();
    for (int i = 0; i < nLen; i++) {
        m_pLayerInfo->m_LayerList[i]->m_bSelect = false;
    }

    if (nLen == 0) {
        return;
    }
    int nLayer = 0;
    int nTech = 0;
    foreach(QVariant n, tindex) {
        nLayer = m_pLayerInfo->m_LayerList[n.toInt()]->m_nLayer;
        nTech = m_pLayerInfo->m_LayerList[n.toInt()]->m_nTechNameType;
        m_pLayerInfo->m_LayerList[n.toInt()]->m_bSelect = true;
        foreach(auto pDraw, m_DrawList) {
            if (pDraw->getDrawType() != DRAWTYPE_GROUP && pDraw->getDrawType() != DRAWTYPE_PIECE) {
                if (pDraw->getLayer() == nLayer) {
                    AddSelectDraw(pDraw);
                }
            }
        }
    }
    //选中多个图时显示最后一个图层参数
//    update_layer_slider(nLayer, nTech);

    CalSelectRect();
    SetViewType(VIEWTYPE_SEL, OP_SEL_NULL);
    SetCheckDrawType();
    update();
}

void DataSource::MoveLayerPosition(int nPType, QVariantList tindex)
{
    //上移
    if (nPType == 0) {
        foreach(QVariant n, tindex) {
            int nCurNum = n.toInt();
            if (nCurNum == 0) {
                continue;
            }
            //检查被选中的图层上一图层有没有再选中行列，没有就可以被往下移
            int nPreNum = nCurNum - 1;
            if (m_pLayerInfo->m_LayerList[nPreNum]->m_bSelect == false) {
                m_pLayerInfo->m_LayerList.move(nCurNum, nPreNum);
            }
        }
    }
    else {
        int nlistLen = m_pLayerInfo->m_LayerList.count();
        int nSelLen = tindex.count();
        for (int i = nSelLen - 1; i >= 0; i--) {
            int nCurNum = tindex[i].toInt();
            if (nCurNum == nlistLen - 1) {
                continue;
            }
            int nNextNum = nCurNum + 1;
            if (m_pLayerInfo->m_LayerList[nNextNum]->m_bSelect == false) {
                m_pLayerInfo->m_LayerList.move(nCurNum, nNextNum);
            }
        }
    }
    emit layer_clearall();//清空列表所有对象
    int nLen = m_pLayerInfo->m_LayerList.count();
    for (int i = 0; i < nLen; i++) {
        LayerNode* tNode = m_pLayerInfo->m_LayerList[i];
        bool bSelect = m_pLayerInfo->m_LayerList[i]->m_bSelect;
        QStringList strTechNameList;
        if (m_nMachType != 3) {
            strTechNameList.append(TECHNAME_0);
            strTechNameList.append(TECHNAME_1);
        }
        else {
            strTechNameList.append(TECHNAME_2);
            strTechNameList.append(TECHNAME_3);
            strTechNameList.append(TECHNAME_4);
        }
        emit layer_add(tNode->m_nLayer, tNode->m_clrLayer, strTechNameList.at(tNode->m_nTechNameType), tNode->m_nTechNameType, i, bSelect, tNode->m_nVisible);
    }
    update();
}

//合并相连线
/**
 * @brief DataSource::CombineDraw 遍历所有图形，如果是曲线类型且不闭合，直接跳过
 * 如果是数组或者裁片，直接递归，合并只针对两图形都是DRAWTYPE_CURVE切都是非闭合
 * 临时一个链表存放当前需要被合并起来的图元，合并后重新加入到当前链表
 * 集中放到一个链表去合并是为了解决一个图元可能前后都会与其他图元需要合并
 * @param tDrawList
 */
void DataSource::CombineDraw(QList<CDraw*>& tDrawList, double dErr) {
    int nLen = tDrawList.size();
    if (nLen == 0) {
        return;
    }

    double dProcess = 0;
    double dStep = 1.0 / nLen;

    //遍历把需要合并相连的图元全部拿出放到单独链表
    for (int i = 0; i < nLen; i++) {//外层循环
        CDraw* pOne = tDrawList[i];
        if (pOne->getDrawType() == DRAWTYPE_GROUP) {
            CGroup* pGroup = (CGroup*)pOne;
            _combineGroup(pGroup->m_GroupList, dErr);
        }
        else if (pOne->getDrawType() == DRAWTYPE_PIECE) {
            CPiece* pPiece = (CPiece*)pOne;
            _combineGroup(pPiece->m_CurveList, dErr);
        }
        else if (pOne->getDrawType() == DRAWTYPE_CURVE && pOne->IsClosed() == false && pOne->m_bNeedToBeDeleted == false) {
            for (int j = i + 1; j < nLen/*&& j<i+2*/; j++) {//内层循环,为了节省算法运行时间，只检索相邻两条线段是否能够合并
                CDraw* pTwo = tDrawList[j];
                if (pTwo->getDrawType() == DRAWTYPE_CURVE && pTwo->IsClosed() == false && pTwo->m_bNeedToBeDeleted == false) {
                    //判断是否可合并，合并之后的新曲线放到外层循环，再进行内层循环遍历
                    int nRes = 0;
                    nRes = CadMath::IsCombine((void*)(pOne), (void*)pTwo, dErr);
                    if (nRes != 0) {
                        nLen--;
                        Curve* pOneCurve = (Curve*)pOne;
                        Curve* pTwoCurve = (Curve*)pTwo;
                        pOneCurve->CombineNextCurve(pTwoCurve, nRes);//图元合并
                        //tDrawList[j]->m_bNeedBeDelete=true;

                        delete tDrawList[j];
                        tDrawList[j] = nullptr;

                        tDrawList.removeAt(j);
                        //                        j--;
                        i = 0;
                        break;
                    }
                }
            }
        }

        dProcess += dStep;
        emit updata_progress_dxf(dProcess);
    }
    emit updata_progress_dxf(1.0);
}
/**
         * @brief DataSource::CombineGroup 因为要统计合并相连线进度，所以单独设置一个相同功能合并函数，但不带进度显示
         * @param tDrawList
         */
void DataSource::_combineGroup(QList<CDraw*>& tDrawList, double dErr) {
    int nLen = tDrawList.size();
    if (nLen == 0) {
        return;
    }

    //遍历把需要合并相连的图元全部拿出放到单独链表
    for (int i = 0; i < nLen; i++) {//外层循环
        CDraw* pOne = tDrawList[i];
        if (pOne->getDrawType() == DRAWTYPE_GROUP) {
            CGroup* pGroup = (CGroup*)pOne;
            _combineGroup(pGroup->m_GroupList, dErr);
        }
        else if (pOne->getDrawType() == DRAWTYPE_PIECE) {
            CPiece* pPiece = (CPiece*)pOne;
            _combineGroup(pPiece->m_CurveList, dErr);
        }
        else if (pOne->getDrawType() == DRAWTYPE_CURVE && pOne->IsClosed() == false && pOne->m_bNeedToBeDeleted == false) {
            for (int j = i + 1; j < nLen; j++) {//内层循环
                CDraw* pTwo = tDrawList[i + 1];
                if (pTwo->getDrawType() == DRAWTYPE_CURVE && pTwo->IsClosed() == false && pTwo->m_bNeedToBeDeleted == false) {
                    //判断是否可合并，合并之后的新曲线放到外层循环，再进行内层循环遍历
                    int nRes = 0;
                    nRes = CadMath::IsCombine((void*)(pOne), (void*)pTwo, dErr);
                    if (nRes != 0) {
                        nLen--;
                        Curve* pOneCurve = (Curve*)pOne;
                        Curve* pTwoCurve = (Curve*)pTwo;
                        pOneCurve->CombineNextCurve(pTwoCurve, nRes);//图元合并
                        tDrawList[j]->m_bNeedToBeDeleted = true;
                        tDrawList.removeAt(j);
                        j--;
                    }
                }
            }
        }
    }
}

//ELEMENT_UNDEFINE;	//未定义类型
//ELEMENT_POLYLINE;		//曲线
//ELEMENT_GROUP;		//群组
//ELEMENT_BLOCK;  	//块
//ELEMENT_SCAN;		//扫描线
//ELEMENT_POINT;		//点
//ELEMENT_DIB;		//位图
//ELEMENT_Ellipse;	//椭圆
//ELEMENT_CIRCLE;		//整圆
//ELEMENT_ARC;		//圆弧
//ELEMENT_SPLINE;		//样条
//ELEMENT_TEXT;       //文字

double GetArcAngle(QPoint ptCur, QPoint ptCenter)
{
    double dRotateAngle = 0;
    if (ptCur.x() == ptCenter.x())
    {
        if (ptCur.y() == ptCenter.y())//重合（基本不存在）
            dRotateAngle = 0;
        else//垂直X轴
        {
            if (ptCur.y() > ptCenter.y())
                dRotateAngle = 270;
            else
                dRotateAngle = 90;
        }
    }
    else
    {
        if (ptCur.y() == ptCenter.y())//平行X轴
        {
            if (ptCur.x() > ptCenter.x())
                dRotateAngle = 0;
            else
                dRotateAngle = 180;
        }
        else//正常值(0-90)
        {
            dRotateAngle = atan(abs((ptCur.y() - ptCenter.y()) / (ptCur.x() - ptCenter.x()))) * 180 / 3.1415926;//弧度转角度
            if (ptCur.y() > ptCenter.y())//上半圆
            {
                if (ptCur.x() > ptCenter.x())//右上
                    dRotateAngle = 360 - dRotateAngle;
                else//左上
                    dRotateAngle = 180 + dRotateAngle;
            }
            else
            {
                if (ptCur.x() < ptCenter.x())//左下
                    dRotateAngle = 180 - dRotateAngle;
            }
        }
    }
    return dRotateAngle;
}

double Get2LineAngle(QPoint ptLineStart1, QPoint ptLineEnd1, QPoint ptLineStart2, QPoint ptLineEnd2)
{
    QPoint ptCenter = ptLineEnd1;
    double dAngle = 0;
    double dAngleStart = GetArcAngle(ptLineStart1, ptCenter);
    double dAngleEnd = GetArcAngle(ptLineEnd2, ptCenter);
    dAngle = abs(dAngleEnd - dAngleStart);
    if (dAngle > 180)
        dAngle = abs(360 - dAngle);
    return dAngle;
}

void GetPointFromLen(double dLen, double dLineK, QPoint ptInLine, QPoint& ptIntersect1, QPoint& ptIntersect2)
{
    double dPtX = ptInLine.x() / DATA_UNIT;
    double dPtY = ptInLine.y() / DATA_UNIT;
    double dLineB = dPtY - dLineK * dPtX;
    //y = kx + b, (x - x1)^2 + (y - y1)^2 = r^2获取2个点坐标
    //(1+k^2)*x^2 - 2*(x1 - k*b + k*y1)*x + x1^2 + b^2 + y1^2 - 2*b*y1 - r^2 = 0;
    double dA = 1 + pow(dLineK, 2);
    double dB = -2 * (dPtX - dLineK * dLineB + dLineK * dPtY);
    double dC = pow(dPtX, 2) + pow(dLineB, 2) + pow(dPtY, 2) - 2 * dLineB * dPtY - pow(dLen, 2);
    double dX1 = (-dB + sqrt(pow(dB, 2) - 4 * dA * dC)) / (2 * dA);
    double dY1 = dLineK * dX1 + dLineB;
    double dX2 = (-dB - sqrt(pow(dB, 2) - 4 * dA * dC)) / (2 * dA);
    double dY2 = dLineK * dX2 + dLineB;
    ptIntersect1.setX(dX1 * DATA_UNIT);
    ptIntersect1.setY(dY1 * DATA_UNIT);
    ptIntersect2.setX(dX2 * DATA_UNIT);
    ptIntersect2.setY(dY2 * DATA_UNIT);
}

void ChamferComput(double dChamferR, QPoint pt1, QPoint pt2, QPoint pt3, QPoint& ptArc1, QPoint& ptArc2, QPoint& ptCenter, double& dRadius)
{
    double dLen1 = sqrt(pow(pt2.x() - pt1.x(), 2) + pow(pt2.y() - pt1.y(), 2));
    double dLen2 = sqrt(pow(pt3.x() - pt2.x(), 2) + pow(pt3.y() - pt2.y(), 2));
    if (dLen1 < dChamferR * DATA_UNIT || dLen2 < dChamferR * DATA_UNIT)
        return;

    double dLineK1 = 0;
    double dLineK2 = 0;
    QPoint ptIntersect1, ptIntersect2;
    //第一个点
    if (pt1.x() == pt2.x())
    {
        ptIntersect1 = pt2;
        ptIntersect1.setY(pt2.y() + dChamferR * DATA_UNIT);

        ptIntersect2 = pt2;
        ptIntersect2.setY(pt2.y() - dChamferR * DATA_UNIT);
    }
    else if (pt1.y() == pt2.y())
    {
        ptIntersect1 = pt2;
        ptIntersect1.setX(pt2.x() + dChamferR * DATA_UNIT);

        ptIntersect2 = pt2;
        ptIntersect2.setX(pt2.x() - dChamferR * DATA_UNIT);
    }
    else
    {
        dLineK1 = 1.0 * (pt2.y() - pt1.y()) / (pt2.x() - pt1.x());
        GetPointFromLen(dChamferR, dLineK1, pt2, ptIntersect1, ptIntersect2);
    }
    //以第一条线终点为圆心，获取半径为倒角半径的圆，与线交点
    if (pt2.x() > pt1.x())//X递增
    {
        if (ptIntersect1.x() > ptIntersect2.x())
            ptArc1 = ptIntersect2;
        else
            ptArc1 = ptIntersect1;
    }
    else if (pt2.x() < pt1.x())//X递减
    {
        if (ptIntersect1.x() > ptIntersect2.x())
            ptArc1 = ptIntersect1;
        else
            ptArc1 = ptIntersect2;
    }
    else//X相等（垂直）
    {
        if (pt2.y() > pt1.y())//Y递增（取小的值）
        {
            if (ptIntersect1.y() > ptIntersect2.y())
                ptArc1 = ptIntersect2;
            else
                ptArc1 = ptIntersect1;
        }
        else//Y递减（取大的值）
        {
            if (ptIntersect1.y() > ptIntersect2.y())
                ptArc1 = ptIntersect1;
            else
                ptArc1 = ptIntersect2;
        }
    }

    //第二个点
    if (pt3.x() == pt2.x())
    {
        ptIntersect1 = pt2;
        ptIntersect1.setY(pt2.y() + dChamferR * DATA_UNIT);

        ptIntersect2 = pt2;
        ptIntersect2.setY(pt2.y() - dChamferR * DATA_UNIT);
    }
    else if (pt3.y() == pt2.y())
    {
        ptIntersect1 = pt2;
        ptIntersect1.setX(pt2.x() + dChamferR * DATA_UNIT);

        ptIntersect2 = pt2;
        ptIntersect2.setX(pt2.x() - dChamferR * DATA_UNIT);
    }
    else
    {
        dLineK2 = 1.0 * (pt3.y() - pt2.y()) / (pt3.x() - pt2.x());
        GetPointFromLen(dChamferR, dLineK2, pt2, ptIntersect1, ptIntersect2);
    }
    //以第一条线终点为圆心，获取半径为倒角半径的圆，与线交点
    if (pt3.x() > pt2.x())//X递增
    {
        if (ptIntersect1.x() > ptIntersect2.x())
            ptArc2 = ptIntersect1;
        else
            ptArc2 = ptIntersect2;
    }
    else if (pt3.x() < pt2.x())//X递减
    {
        if (ptIntersect1.x() > ptIntersect2.x())
            ptArc2 = ptIntersect2;
        else
            ptArc2 = ptIntersect1;
    }
    else//X相等（垂直）
    {
        if (pt3.y() > pt2.y())//Y递增（取大的值）
        {
            if (ptIntersect1.y() > ptIntersect2.y())
                ptArc2 = ptIntersect1;
            else
                ptArc2 = ptIntersect2;
        }
        else//Y递减（取小的值）
        {
            if (ptIntersect1.y() > ptIntersect2.y())
                ptArc2 = ptIntersect2;
            else
                ptArc2 = ptIntersect1;
        }
    }

    //获取切点坐标及斜率，通过长度获取2个点，其中一个为正确圆心，判断圆心
    double dAngle = Get2LineAngle(pt1, pt2, pt2, pt3);
    if (dAngle == 0 || dAngle == 180)
        return;
    dRadius = dChamferR * tan(2 * 3.1415926 * dAngle / 360 / 2);//tanθ/2
    QPoint ptCenter1, ptCenter2;
    if (pt1.x() == pt2.x())//求的当前线的垂线
    {
        ptCenter1.setX(ptArc1.x() + dRadius * DATA_UNIT);
        ptCenter1.setY(ptArc1.y());
        ptCenter2.setX(ptArc1.x() - dRadius * DATA_UNIT);
        ptCenter2.setY(ptArc1.y());
    }
    else if (pt1.y() == pt2.y())
    {
        ptCenter1.setX(ptArc1.x());
        ptCenter1.setY(ptArc1.y() + dRadius * DATA_UNIT);
        ptCenter2.setX(ptArc1.x());
        ptCenter2.setY(ptArc1.y() - dRadius * DATA_UNIT);
    }
    else
        GetPointFromLen(dRadius, -1 / dLineK1, ptArc1, ptCenter1, ptCenter2);

    //判断正确圆心，正确圆心到第二切点距离短
    if (pow(ptCenter1.x() - ptArc2.x(), 2) + pow(ptCenter1.y() - ptArc2.y(), 2) > pow(ptCenter2.x() - ptArc2.x(), 2) + pow(ptCenter2.y() - ptArc2.y(), 2))
        ptCenter = ptCenter2;
    else
        ptCenter = ptCenter1;
}

int DataSource::CatchPoint(CRectEx rt, CDraw* pDraw, MPoint* ptCatch, int* iNodeIndex, bool catchEleWithTech)
{
    CRectEx rect = pDraw->CalcRect();	//这里计算了边框，后面则不用计算
    CRectEx tmp;
    if (rt.IntersectRect(rect, tmp) == false)//如果矩形外框不相交，直接返回没框中
    {
        return -1;
    }

    auto type = pDraw->getDrawType();
    if (type == DRAWTYPE_GROUP)
    {
        int elementOffset = 0; // 累计偏移量

        CGroup* pGroup = (CGroup*)pDraw;
        foreach(auto tDraw, pGroup->m_GroupList)
        {
            int localEleId = CatchPoint(rt, tDraw, ptCatch, iNodeIndex);
            if (localEleId >= 0 && iNodeIndex && *iNodeIndex >= 0)
            {
                // 找到了！返回累计索引：当前偏移量 + 局部索引
                return elementOffset + localEleId;
            }

            // 没找到，累加当前 Curve 的元素数量继续查找
            if (tDraw->getDrawType() == DRAWTYPE_CURVE || tDraw->getDrawType() == DRAWTYPE_CIRCLE)
            {
                Curve* pCurve = (Curve*)tDraw;
                elementOffset += pCurve->GetEleListCount();
            }
        }

        // 所有 Curve 都没找到
        return -1;
    }

    if (type == DRAWTYPE_PIECE)
    {
        int eleId = -1;
        CPiece* pPiece = (CPiece*)pDraw;

        foreach(auto tDraw, pPiece->m_CurveList) {
            int localEleId = CatchPoint(rt, tDraw, ptCatch, iNodeIndex);
            if (localEleId >= 0)
            {
                eleId = localEleId;
            }
        }

        if (eleId >= 0 && *iNodeIndex >= 0)
        {
            return eleId;
        }
    }
    else if (DRAWTYPE_CIRCLE == type || DRAWTYPE_CURVE == type)
    {
        Curve* pCurve = ((Curve*)pDraw);
        int iElementIndex = 0;
        int iIndex = -1;
        int nLen = pCurve->GetEleListCount();

        for (int i = 0; i < nLen; i++) {
            ElementBase* curElement = pCurve->GetEleListNode(i);
            if (!catchEleWithTech && BusinessUtility::hasTech(curElement))
            {
                continue;
            }

            iIndex = curElement->CatchOnElement(rt, paint_para->m_transform, ptCatch);

            if (iIndex >= 0)
            {
                if (iNodeIndex != nullptr)
                {
                    *iNodeIndex = iIndex;
                }
                return iElementIndex;
            }
            iElementIndex++;
        }
    }
    else if (DRAWTYPE_ELLIPSE == type)
    {
        Curve* pCurve = ((Curve*)pDraw);

        if (pCurve)
        {
            int nEle = pCurve->GetEleListCount();

            if (nEle == 1)
            {
                int iElementIndex = -1;

                auto pEle = pCurve->GetEleListNode(0);
                if (pEle->getElementType() == ELEMENT_ELLIPSE)
                {
                    ElementEllipse* pEllipse = dynamic_cast<ElementEllipse*>(pEle);
                    if (!catchEleWithTech && BusinessUtility::hasTech(pEllipse))
                    {
                        return iElementIndex;
                    }

                    if (pEllipse)
                    {
                        *iNodeIndex = pEllipse->CatchOnElement(rt, paint_para->m_transform, ptCatch);
                        if (*iNodeIndex > 0)
                        {
                            iElementIndex = 0;
                        }

                        return iElementIndex;
                    }
                }
                else if (pEle->getElementType() == ELEMENT_POLYLINE)
                {
                    if (ElementPolyline* pPolyline = (ElementPolyline*)(pEle))
                    {
                        *iNodeIndex = pPolyline->CatchOnElement(rt, paint_para->m_transform, ptCatch);
                        if (*iNodeIndex > 0)
                        {
                            iElementIndex = 0;
                        }

                        return iElementIndex;
                    }
                }
            }
            else if (nEle > 1)
            {
                auto pEle = pCurve->GetEleListNode(0);
                auto type = pEle->getElementType();
                if (type == ELEMENT_ARC || type == ELEMENT_POLYLINE)
                {
                    auto eles = pCurve->GetEleList();

                    int s = eles.size();

                    for (int i = 0; i < s; i++)
                    {
                        auto ele = eles[i];
                        int tmpId = ele->CatchOnElement(rt, paint_para->m_transform, ptCatch);
                        if (tmpId >= 0)
                        {
                            *iNodeIndex = tmpId;
                            return i;
                        }
                    }
                }
            }
        }
    }
    else if (DRAWTYPE_TEXT == type)
    {
        // 文字类型现在使用 m_TextPath 保存，不再支持此处理
        return -1;
    }

    return -1;
}

ElementArc* DataSource::CreateChamferArc(double dChamferR, QPoint pt1, QPoint pt2, QPoint pt3)
{
    QPoint ptCenter;
    QPoint ptArc1, ptArc2;
    double dRadius;

    ChamferComput(dChamferR, pt1, pt2, pt3, ptArc1, ptArc2, ptCenter, dRadius);
    //生成圆角
    ElementArc* pNewElementArc = (ElementArc*)m_curve_type[OP_3PT_ARC]->New();
    pNewElementArc->m_cDrawStep = -1;//直接显示圆弧
    pNewElementArc->setCCW(true);
    pNewElementArc->m_drawtype = OP_3PT_ARC;
    pNewElementArc->setCenter(GeoUtility::toMPoint(ptCenter));
    pNewElementArc->setStart(GeoUtility::toMPoint(ptArc1));
    pNewElementArc->setEnd(GeoUtility::toMPoint(ptArc2));
    pNewElementArc->setRadius(dRadius * DATA_UNIT);
    double dAStart = GetArcAngle(ptArc1, ptCenter);
    double dAEnd = GetArcAngle(ptArc2, ptCenter);
    pNewElementArc->m_dAngleStart = dAStart;
    pNewElementArc->m_dAngleEnd = dAEnd - dAStart;
    if (pNewElementArc->m_dAngleEnd > 180)
        pNewElementArc->m_dAngleEnd = -(360 - pNewElementArc->m_dAngleEnd);
    else if (pNewElementArc->m_dAngleEnd < -180)
        pNewElementArc->m_dAngleEnd = 360 + pNewElementArc->m_dAngleEnd;

    int r;
    MPoint mid;
    GeoUtility::calcArcMidPtAndR(pNewElementArc->getStart(), pNewElementArc->getEnd(), pNewElementArc->getCenter(), false, mid, r);
    pNewElementArc->setMiddle(mid);
    pNewElementArc->setRadius(r);

    return pNewElementArc;
}

void DataSource::CamTech_Chamfer(double dChamferR, bool bStartChamfer)
{
    //    for (auto* curDraw : m_SelList)
    //    {
    //        Curve* pCurGraphical = (Curve*)curDraw;
    //        //        if(!pCurGraphical->m_bSelect)
    //        //            continue;

    //        QPoint pt1, pt2, pt3;
    //        QList<ElementBase*> listNewElement;
    //        for (int i = 0; i < pCurGraphical->m_ElementList.size(); i++)
    //        {
    //            ElementBase* curElement1 = pCurGraphical->m_ElementList.at(i);
    //            if(curElement1->m_ElementType != ELEMENT_POLYLINE)
    //                continue;
    //            ElementPolyline* pLinePoly1 = (ElementPolyline*)curElement1;

    //            if (pLinePoly1->m_BasePointList.size() <= 2)//第一个线段为单直线(202410091653暂不处理)
    //            {
    //                if (pCurGraphical->m_ElementList.size() <= 1)//单个直线的图形不处理
    //                    break;
    //                ElementBase* curElement2 = pCurGraphical->m_ElementList.at(i + 1);
    //                if(curElement2->m_ElementType != ELEMENT_POLYLINE)
    //                {
    //                    i += 1;
    //                    continue;
    //                }
    //                ElementPolyline* pLinePoly2 = (ElementPolyline*)curElement2;
    //                pt1 = pLinePoly1->m_BasePointList[0];
    //                pt2 = pLinePoly1->m_BasePointList[1];
    //                pt3 = pLinePoly2->m_BasePointList[0];
    //                ElementArc* newArc = CreateChamferArc(dChamferR, pt1, pt2, pt3);

    //                pLinePoly1->m_BasePointList[1] = newArc->getStart();
    //                pLinePoly2->m_BasePointList[0] = newArc->getEnd();

    //                pCurGraphical->m_ElementList.insert(i, newArc);
    //                i += 1;//插入一组数据后，跳到下一组线段
    //            }
    //            else
    //            {
    //                QVector<QPoint> listNewPt;
    //                int iIndex = 0;
    //                while (pLinePoly1->m_BasePointList.size() > 2)
    //                {
    //                    pt1 = pLinePoly1->m_BasePointList[iIndex];
    //                    pt2 = pLinePoly1->m_BasePointList[iIndex + 1];
    //                    pt3 = pLinePoly1->m_BasePointList[iIndex + 2];
    //                    int dLen1 = CadMath::ndist(pt1, pt2);
    //                    int dLen2 = CadMath::ndist(pt2, pt3);
    //                    if (dLen1 < dChamferR * DATA_UNIT || dLen2 < dChamferR * DATA_UNIT)
    //                    {
    //                        listNewPt.push_back(pt1);
    //                        pLinePoly1->m_BasePointList.removeFirst();
    //                        iIndex++;
    //                        continue;
    //                    }
    //                    ElementArc* newArc = CreateChamferArc(dChamferR, pt1, pt2, pt3);

    //                    if (iIndex == 0)
    //                    {
    //                        pLinePoly1->m_BasePointList.removeFirst();
    //                        listNewPt.push_back(pt1);
    //                    }
    //                    listNewPt.push_back(newArc->getStart());

    //                    //裁断当前多段线，创建新的线段类型
    //                    ElementPolyline* newPolyLine = new ElementPolyline();
    //                    newPolyLine->m_BasePointList = listNewPt;
    //                    listNewPt.clear();
    //                    listNewElement.push_back(newPolyLine);
    //                    //插入圆弧
    //                    listNewElement.push_back(newArc);
    //                    //更新数据继续计算
    //                    pLinePoly1->m_BasePointList.removeFirst();
    //                    pLinePoly1->m_BasePointList.push_front(newArc->getEnd());

    //                    iIndex = 0;
    //                }
    //                listNewPt.push_back(pLinePoly1->m_BasePointList[0]);
    //                listNewPt.push_back(pLinePoly1->m_BasePointList[1]);
    //                ElementPolyline* newPolyLine = pLinePoly1;
    //                newPolyLine->m_BasePointList = listNewPt;
    //                listNewElement.push_back(newPolyLine);

    //                if (pCurGraphical->m_bIsClosed && bStartChamfer)
    //                {
    //                    int iCount = ((ElementPolyline*)listNewElement.back())->m_BasePointList.size();
    //                    pt1 = ((ElementPolyline*)listNewElement.back())->m_BasePointList[iCount - 2];//取最后一个点的上一个点(最后一个点是与起点重合的点)
    //                    pt2 = ((ElementPolyline*)listNewElement.front())->m_BasePointList[0];
    //                    pt3 = ((ElementPolyline*)listNewElement.front())->m_BasePointList[1];
    //                    int dLen1 = CadMath::ndist(pt1, pt2);
    //                    int dLen2 = CadMath::ndist(pt2, pt3);
    //                    if (dLen1 >= dChamferR * DATA_UNIT && dLen2 >= dChamferR * DATA_UNIT)
    //                    {
    //                        ElementArc* newStartArc = CreateChamferArc(dChamferR, pt1, pt2, pt3);

    //                        ((ElementPolyline*)listNewElement.back())->m_BasePointList.removeLast();
    //                        ((ElementPolyline*)listNewElement.back())->m_BasePointList.push_back(newStartArc->getStart());

    //                        listNewElement.push_back(newStartArc);

    //                        ((ElementPolyline*)listNewElement.front())->m_BasePointList[0] = newStartArc->getEnd();
    //                    }
    //                }
    //            }
    //        }
    //        pCurGraphical->m_ElementList = listNewElement;
    //    }
    update();
}

void DataSource::CreateLeadLine(Curve* pCurCurve)
{
    if (pCurCurve == nullptr)
        return;
    unsigned short iLeadLineParam = pCurCurve->getFiberLaserTech().m_sBitLeadLineFunc;

    bool bUseClosed = (1 << 3) & iLeadLineParam;
    if (bUseClosed && !pCurCurve->m_bClosed)
        return;

    bool bGraphicalIn = true;
    if (((pCurCurve->iParentLevel + 1) % 2) == 0)
        bGraphicalIn = false;
    bool bUseGraphicalIn = (1 << 0) & iLeadLineParam;
    bool bUseGraphicalOut = (1 << 2) & iLeadLineParam;
    if (bUseGraphicalIn && !bUseGraphicalOut && !bGraphicalIn)
        return;
    else if (!bUseGraphicalIn && bUseGraphicalOut && bGraphicalIn)
        return;

    bool bCheckCross = (1 << 1) & iLeadLineParam;
    if (bCheckCross)
    {
    }

    int iLocationType = -1;
    if ((1 << 5) & iLeadLineParam)
        iLocationType = 2;
    if ((1 << 4) & iLeadLineParam)
        iLocationType = 3;
    if (iLocationType == -1 && (1 << 6) & iLeadLineParam)
        iLocationType = 1;
    else if (iLocationType == -1 && !((1 << 6) & iLeadLineParam))
        iLocationType = 0;

    int iSectionType = -1;
    MPoint ptBeginLineStart;
    MPoint ptBeginLineEnd;
    MPoint ptBeginLineCenter;
    double dBeginLineAngleSpan;
    MPoint ptEndLineStart;
    MPoint ptEndLineEnd;
    MPoint ptEndLineCenter;
    double dEndLineAngleSpan;
    int nLen = pCurCurve->GetEleListCount();
    for (int i = 0; i < nLen; i++) {
        auto curElement = pCurCurve->GetEleListNode(i);
        if (curElement->getTechType() != TECH_NONE)
            continue;
        if (curElement->getElementType() == ELEMENT_POLYLINE)
        {
            ElementPolyline* pPolyLine = static_cast<ElementPolyline*>(curElement);
            iSectionType = 0;//直线
            ptBeginLineStart = pPolyLine->GetPtListNode(0);
            ptBeginLineEnd = pPolyLine->GetPtListNode(1);
        }
        else
        {
            ElementArc* pArc = static_cast<ElementArc*>(curElement);
            iSectionType = 1;//圆弧
            ptBeginLineStart = pArc->getStart();
            ptBeginLineEnd = pArc->getEnd();
            ptBeginLineCenter = pArc->getCenter();
            dBeginLineAngleSpan = pArc->m_dAngleEnd - pArc->m_dAngleStart;
        }
        break;
    }
    for (int i = pCurCurve->GetEleListCount() - 1; i < pCurCurve->GetEleListCount(); i--)
    {
        ElementBase* curElement = pCurCurve->GetEleListNode(i);

        auto type = curElement->getTechType();
        if (type == TECH_LEADIN || type == TECH_LEADOUT || type == TECH_MICRO)
            continue;

        if (curElement->getElementType() == ELEMENT_POLYLINE)
        {
            ElementPolyline* pPolyLine = static_cast<ElementPolyline*>(curElement);
            iSectionType = 0;//直线
            ptEndLineStart = pPolyLine->GetPtListNode(0);
            ptEndLineEnd = pPolyLine->GetPtListNode(1);
        }
        else
        {
            ElementArc* pArc = static_cast<ElementArc*>(curElement);
            iSectionType = 1;//圆弧
            ptEndLineStart = pArc->getStart();
            ptEndLineEnd = pArc->getEnd();
            ptEndLineCenter = pArc->getCenter();
            dEndLineAngleSpan = pArc->m_dAngleEnd - pArc->m_dAngleStart;
        }
        break;
    }

    if (iLocationType == 0)//顶点
    {
        qDebug() << "Location:0";
    }
    else if (iLocationType == 1)//长边
    {
        double dMaxLen = 0;
        int iMaxElementIndex = 0;
        int iMaxNodeIndex = 0;
        int iCurElementIndex = 0;
        QPoint ptIntersect;
        int nLen = pCurCurve->GetEleListCount();
        for (int i = 0; i < nLen; i++) {
            auto curElement = pCurCurve->GetEleListNode(i);
            if (curElement->getElementType() == ELEMENT_ARC)
            {
                ElementArc* pArc = (ElementArc*)curElement;
                double dCurLen = 2 * 3.1415926 * pArc->getRadius() * abs(pArc->m_dAngleEnd - pArc->m_dAngleStart) / 360;
                if (dCurLen > dMaxLen)
                {
                    dMaxLen = dCurLen;
                    iMaxElementIndex = iCurElementIndex;
                    iMaxNodeIndex = 0;
                }
            }
            else if (curElement->getElementType() == ELEMENT_POLYLINE)
            {
                ElementPolyline* pLine = (ElementPolyline*)curElement;
                int nLen = pLine->GetPtListCount();
                for (int i = 0; i < nLen - 1; i++)
                {
                    MPoint pt1 = pLine->GetPtListNode(i);
                    MPoint pt2 = pLine->GetPtListNode(i + 1);
                    double dCurLen = sqrt(pow(pt1.x() - pt2.x(), 2) + pow(pt1.y() - pt2.y(), 2));
                    if (dCurLen > dMaxLen)
                    {
                        dMaxLen = dCurLen;
                        iMaxElementIndex = iCurElementIndex;
                        iMaxNodeIndex = i;
                    }
                }
            }
            iCurElementIndex++;
        }
        if (pCurCurve->GetEleListNode(iMaxElementIndex)->getElementType() == ELEMENT_ARC)
        {
            ElementArc* pArc = (ElementArc*)pCurCurve->GetEleListNode(iMaxElementIndex);
            //            ptIntersect =
        }
        else if (pCurCurve->GetEleListNode(iMaxElementIndex)->getElementType() == ELEMENT_POLYLINE)
        {
            ElementPolyline* pLine = (ElementPolyline*)pCurCurve->GetEleListNode(iMaxElementIndex);
            ptIntersect.setX(pLine->GetPtListNode(iMaxNodeIndex).x() + (pLine->GetPtListNode(iMaxNodeIndex + 1).x() - pLine->GetPtListNode(iMaxNodeIndex).x()) / 2);
            ptIntersect.setY(pLine->GetPtListNode(iMaxNodeIndex).y() + (pLine->GetPtListNode(iMaxNodeIndex + 1).y() - pLine->GetPtListNode(iMaxNodeIndex).y()) / 2);
        }
        QPoint ptLT(ptIntersect.x() - 4 / paint_para->m_scale, ptIntersect.y() - 4 / paint_para->m_scale);
        QPoint ptRB(ptIntersect.x() + 4 / paint_para->m_scale, ptIntersect.y() + 4 / paint_para->m_scale);
        CRectEx rectArea(ptLT, ptRB);
        pCurCurve->ModifyStartPoint(rectArea, ptIntersect);
    }
    else if (iLocationType == 2)//百分比
    {
        int iElementIndex = 0;
        int iNodeIndex = 0;
        QPointF ptIntersect;
        double dCurveLen = pCurCurve->GetLength();
        double dPercentLen = pCurCurve->getFiberLaserTech().m_fLeadPosRate * dCurveLen;
        double dLen = 0;

        int nLen = pCurCurve->GetEleListCount();
        for (int i = 0; i < nLen; i++)
        {
            if (pCurCurve->GetEleListNode(i)->getElementType() == ELEMENT_ARC)
            {
                if (dLen + pCurCurve->GetEleListNode(i)->GetLength() >= dPercentLen)
                {
                    iElementIndex = i;
                    iNodeIndex = 0;
                    break;
                }
                dLen += pCurCurve->GetEleListNode(i)->GetLength();
            }
            else if (pCurCurve->GetEleListNode(i)->getElementType() == ELEMENT_POLYLINE)
            {
                bool bEnd = false;
                ElementPolyline* pLine = (ElementPolyline*)pCurCurve->GetEleListNode(i);
                int nLen = pLine->GetPtListCount();
                for (int j = 0; j < nLen - 1; j++)
                {
                    MPoint pt1 = pLine->GetPtListNode(j);
                    MPoint pt2 = pLine->GetPtListNode(j + 1);
                    double dCurLen = sqrt(pow(pt1.x() - pt2.x(), 2) + pow(pt1.y() - pt2.y(), 2));
                    if (dLen + dCurLen >= dPercentLen)
                    {
                        iElementIndex = i;
                        iNodeIndex = j;
                        bEnd = true;
                        break;
                    }
                    dLen += dCurLen;
                }
                if (bEnd)
                    break;
            }
        }
        if (pCurCurve->GetEleListNode(iElementIndex)->getElementType() == ELEMENT_ARC)
        {
            ElementArc* pArc = (ElementArc*)pCurCurve->GetEleListNode(iElementIndex);
            //            ptIntersect =
        }
        else if (pCurCurve->GetEleListNode(iElementIndex)->getElementType() == ELEMENT_POLYLINE)
        {
            ElementPolyline* pLine = (ElementPolyline*)pCurCurve->GetEleListNode(iElementIndex);
            ptIntersect = CadMath::cal_dest_pt(pLine->GetPtListNode(iNodeIndex).toPoint(), pLine->GetPtListNode(iNodeIndex + 1).toPoint(), dPercentLen - dLen);
        }
        QPoint ptLT(ptIntersect.x() - 4 / paint_para->m_scale, ptIntersect.y() - 4 / paint_para->m_scale);
        QPoint ptRB(ptIntersect.x() + 4 / paint_para->m_scale, ptIntersect.y() + 4 / paint_para->m_scale);
        CRectEx rectArea(ptLT, ptRB);
        pCurCurve->ModifyStartPoint(rectArea, QPoint(ptIntersect.x(), ptIntersect.y()));
    }
    else if (iLocationType == 3)
    {
    }

    int iLeadInType = -1;
    if ((1 << 13) & iLeadLineParam && (1 << 12) & iLeadLineParam)
        iLeadInType = 3;
    else if ((1 << 13) & iLeadLineParam && !((1 << 12) & iLeadLineParam))
        iLeadInType = 2;
    else if (!((1 << 13) & iLeadLineParam) && (1 << 12) & iLeadLineParam)
        iLeadInType = 1;
    else
        iLeadInType = 0;

    //计算起点位置,判断是否使用当前选择类型
    if (iLeadInType == 0)
        qDebug() << "LeadIn:0";
    else if (iLeadInType == 1)
        qDebug() << "LeadIn:1";
    else if (iLeadInType == 2)
        qDebug() << "LeadIn:2";
    else if (iLeadInType == 3)
        qDebug() << "LeadIn:3";

    bool bAddHole = (1 << 11) & iLeadLineParam;
    if (bAddHole)
        qDebug() << "addHole";

    int iLeadOutType = -1;
    if ((1 << 10) & iLeadLineParam && (1 << 9) & iLeadLineParam)
        iLeadOutType = 3;
    else if ((1 << 10) & iLeadLineParam && !((1 << 9) & iLeadLineParam))
        iLeadOutType = 2;
    else if (!((1 << 10) & iLeadLineParam) && (1 << 9) & iLeadLineParam)
        iLeadOutType = 1;
    else
        iLeadOutType = 0;

    if (iLeadOutType == 0)
        qDebug() << "LeadOut:0";
    else if (iLeadOutType == 1)
        qDebug() << "LeadOut:1";
    else if (iLeadOutType == 2)
        qDebug() << "LeadOut:2";
    else if (iLeadOutType == 3)
        qDebug() << "LeadOut:3";
}

void DataSource::CamTech_LeadLine()
{
    //bit15.是否启用引线功能0-不启用 1-启用
    //bit14与bit13组合取值范围0~3分别表示，引入线类型：0.无 1.直线 2.圆弧 3.直线+圆弧
    //bit12. 是否启用在引入线起点添加小圆孔 0.不启用 1.启用
    //bit11与bit10组合取值范围0~3分别表示：引出线类型：0.无 1.直线 2.圆弧 3.直线+圆弧
    //bit9. 因出线是否关光 0.不关光 1.关光
    //引线设置内容
    //bit8. 是否启用自动选择合适的引入位置0.不启用 1.启用
    //bit7. 0表示优先从顶点引入 1.优先从长边引入
    //bit6. 按照图形总长设定统一的位置(0~1) 0.不启用 1.启用
    //bit5. 不改变引线位置，只改变类型
    //引线选项
    //bit4. 1.仅作用于封闭图形 0.不启用该功能 1
    //bit3. 1.仅作用于外模图形 0.不启用该功能 1
    //bit2. 1.引线干涉检查 0.不启用该功能
    //bit1. 1.仅作用于内模图形 0.不启用该功能 1
//    m_fImportLeadAngle = 90;//引入线角度，单位° 取值0~180°
//    m_fImportLeadLen = 8;//引入线长度，单位mm
//    m_fImportLeadRadius = 1;//引入线圆弧半径，单位mm
//    m_fImportHoleRadius = 0.5;
//    m_fExportLeadAngle = 90;//引入线角度，单位°
//    m_fExportLeadLen = 8;//引入线长度，单位mm
//    m_fExportLeadRadius = 1;//引入线圆弧半径，单位mm
//    m_fLeadPosRate;//按照图形总长设定统一位置，取值范围0~1

    ContourHierarchy objCompute;
    objCompute.sort(m_DrawList);//m_SrcDrawList

    for (auto& curDraw : m_DrawList)
    {
        Curve* pCurGraphical = static_cast<Curve*>(curDraw);
        if (!pCurGraphical->isSelected())
            continue;
        CreateLeadLine(pCurGraphical);
    }
}

/** 小于设定半径的圆转换成点
 * @brief DataSource::CircleToPoint
 * @param dRadius 小于等于该半径就转换小圆为点
 * @return
 */
int DataSource::CircleToPoint(QList<CDraw*>& tDrawList, double dRadius)
{
    int nTotal = 0;
    foreach(auto pDraw, tDrawList) {
        if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
            CGroup* pGroup = (CGroup*)pDraw;
            nTotal += CircleToPoint(pGroup->m_GroupList, dRadius);
        }
        else if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
            CPiece* pPiece = (CPiece*)pDraw;
            nTotal += CircleToPoint(pPiece->m_CurveList, dRadius);
        }
        else if (pDraw->getDrawType() == DRAWTYPE_CIRCLE) {
            MPoint ptCenter = GeoUtility::toMPoint(pDraw->m_DrawRect.CenterPoint());
            Curve* pCurve = (Curve*)pDraw;
            if (pDraw->m_DrawRect.Width() > dRadius * DATA_UNIT) {
                continue;
            }

            ElementPoint* pElePoint = new ElementPoint();
            pElePoint->SetDrawPen(pDraw->getColor().name(), pDraw->getLayer());
            pElePoint->SetPaintPara(paint_para);
            pElePoint->m_point = ptCenter;
            ElementBase* pCircle = pCurve->GetEleListFirst();
            pCurve->ClearEleList();
            delete pCircle;
            pCircle = nullptr;

            pCurve->insertEleListNode(0, (ElementBase*)pElePoint);
            nTotal++;
        }
    }
    return nTotal;
}

int DataSource::CheckEditSelPoint()
{
    int nTotal = 0;
    foreach(auto pDraw, m_DrawList) {
        if (pDraw->isSelected()) {
            nTotal = _check_edit_sel_point(pDraw);
        }
    }
    return nTotal;
}

int DataSource::_check_edit_sel_point(CDraw* pDraw)
{
    int nTotal = 0;
    if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
        CGroup* pGroup = (CGroup*)pDraw;
        int nLen = pGroup->getGroupList().count();
        for (int i = 0; i < nLen; i++) {
            CDraw* tDraw = pGroup->getGroupListNode(i);
            nTotal += _check_edit_sel_point(tDraw);
        }
    }
    else if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
        CPiece* pPiece = (CPiece*)pDraw;
        int nLen = pPiece->m_CurveList.count();
        for (int i = 0; i < nLen; i++) {
            CDraw* tDraw = pPiece->m_CurveList[i];
            nTotal += _check_edit_sel_point(tDraw);
        }
    }
    else if (pDraw->getDrawType() == DRAWTYPE_LAYER) {
        CLayer* pLayer = (CLayer*)pDraw;
        int nLen = pLayer->m_LayerList.count();
        for (int i = 0; i < nLen; i++) {
            CDraw* tDraw = pLayer->m_LayerList[i];
            nTotal += _check_edit_sel_point(tDraw);
        }
    }
    else if (pDraw->getDrawType() == DRAWTYPE_CURVE) {
        Curve* pCurve = (Curve*)pDraw;
        int nEleLen = pCurve->GetEleListCount();
        for (int j = 0; j < nEleLen; j++) {
            ElementBase* pBase = pCurve->GetEleListNode(j);
            int nPressLen = pBase->m_listPressPtIndex.count();
            nTotal += nPressLen;
        }
    }
    return nTotal;
}

int DataSource::GetEditPointTechInfo(QList<MPoint>& tPointList)
{
    int nTotal = 0;
    foreach(auto pDraw, m_DrawList) {
        if (pDraw->isSelected()) {
            nTotal += _get_edit_point_tech_info(pDraw, tPointList);
        }
    }
    return nTotal;
}

int DataSource::_get_edit_point_tech_info(CDraw* pDraw, QList<MPoint>& tPointList)
{
    int nTotal = 0;
    if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
        CGroup* pGroup = (CGroup*)pDraw;
        int nLen = pGroup->getGroupList().count();
        for (int i = 0; i < nLen; i++) {
            CDraw* tDraw = pGroup->getGroupListNode(i);
            nTotal += _get_edit_point_tech_info(tDraw, tPointList);
        }
    }
    else if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
        CPiece* pPiece = (CPiece*)pDraw;
        int nLen = pPiece->m_CurveList.count();
        for (int i = 0; i < nLen; i++) {
            CDraw* tDraw = pPiece->m_CurveList[i];
            nTotal += _get_edit_point_tech_info(tDraw, tPointList);
        }
    }
    else if (pDraw->getDrawType() == DRAWTYPE_LAYER) {
        CLayer* pLayer = (CLayer*)pDraw;
        int nLen = pLayer->m_LayerList.count();
        for (int i = 0; i < nLen; i++) {
            CDraw* tDraw = pLayer->m_LayerList[i];
            nTotal += _get_edit_point_tech_info(tDraw, tPointList);
        }
    }
    else if (pDraw->getDrawType() == DRAWTYPE_CURVE) {
        Curve* pCurve = (Curve*)pDraw;
        int nEleLen = pCurve->GetEleListCount();
        for (int j = 0; j < nEleLen; j++) {
            ElementBase* pBase = pCurve->GetEleListNode(j);
            QList<MPoint> tlist;
            int nPressLen = pBase->GetEditPoint(tlist);
            nTotal += nPressLen;
            for (int n = 0; n < nPressLen; n++) {
                tPointList.append(tlist[n]);
            }
        }
    }
    return nTotal;
}

int DataSource::SetEditPointTechInfo(int nLaserLdcType, int nIndex)
{
    int nTotal = 0;
    foreach(auto pDraw, m_DrawList) {
        if (pDraw->isSelected()) {
            nTotal += _set_edit_point_tech_info(pDraw, nLaserLdcType, nIndex);
        }
    }
    return nTotal;
}

int DataSource::_set_edit_point_tech_info(CDraw* pDraw, int nLaserLdcType, int nIndex)
{
    int nTotal = 0;
    if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
        CGroup* pGroup = (CGroup*)pDraw;
        int nLen = pGroup->getGroupList().count();
        for (int i = 0; i < nLen; i++) {
            CDraw* tDraw = pGroup->getGroupListNode(i);
            nTotal += _set_edit_point_tech_info(tDraw, nLaserLdcType, nIndex);
        }
    }
    else if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
        CPiece* pPiece = (CPiece*)pDraw;
        int nLen = pPiece->m_CurveList.count();
        for (int i = 0; i < nLen; i++) {
            CDraw* tDraw = pPiece->m_CurveList[i];
            nTotal += _set_edit_point_tech_info(tDraw, nLaserLdcType, nIndex);
        }
    }
    else if (pDraw->getDrawType() == DRAWTYPE_LAYER) {
        CLayer* pLayer = (CLayer*)pDraw;
        int nLen = pLayer->m_LayerList.count();
        for (int i = 0; i < nLen; i++) {
            CDraw* tDraw = pLayer->m_LayerList[i];
            nTotal += _set_edit_point_tech_info(tDraw, nLaserLdcType, nIndex);
        }
    }
    else if (pDraw->getDrawType() == DRAWTYPE_CURVE) {
        Curve* pCurve = (Curve*)pDraw;
        int nEleLen = pCurve->GetEleListCount();
        for (int j = 0; j < nEleLen; j++) {
            ElementBase* pBase = pCurve->GetEleListNode(j);
            nTotal += pBase->SetEditPointTechInfo(nLaserLdcType, nIndex);
        }
    }
    return nTotal;
}

int DataSource::ResetAllPointTechInfo(int nLaserLdcType, int nIndex)
{
    int nTotal = 0;
    foreach(auto pDraw, m_DrawList) {
        if (pDraw->isSelected()) {
            nTotal += _reset_all_edit_point_tech_info(pDraw, nLaserLdcType, nIndex);
        }
    }
    return nTotal;
}

int DataSource::_reset_all_edit_point_tech_info(CDraw* pDraw, int nLaserLdcType, int nIndex)
{
    int nTotal = 0;
    if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
        CGroup* pGroup = (CGroup*)pDraw;
        int nLen = pGroup->getGroupList().count();
        for (int i = 0; i < nLen; i++) {
            CDraw* tDraw = pGroup->getGroupListNode(i);
            nTotal += _set_edit_point_tech_info(tDraw, nLaserLdcType, nIndex);
        }
    }
    else if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
        CPiece* pPiece = (CPiece*)pDraw;
        int nLen = pPiece->m_CurveList.count();
        for (int i = 0; i < nLen; i++) {
            CDraw* tDraw = pPiece->m_CurveList[i];
            nTotal += _set_edit_point_tech_info(tDraw, nLaserLdcType, nIndex);
        }
    }
    else if (pDraw->getDrawType() == DRAWTYPE_LAYER) {
        CLayer* pLayer = (CLayer*)pDraw;
        int nLen = pLayer->m_LayerList.count();
        for (int i = 0; i < nLen; i++) {
            CDraw* tDraw = pLayer->m_LayerList[i];
            nTotal += _set_edit_point_tech_info(tDraw, nLaserLdcType, nIndex);
        }
    }
    else if (pDraw->getDrawType() == DRAWTYPE_CURVE) {
        Curve* pCurve = (Curve*)pDraw;
        int nEleLen = pCurve->GetEleListCount();
        for (int j = 0; j < nEleLen; j++) {
            ElementBase* pBase = pCurve->GetEleListNode(j);
            nTotal += pBase->ResetAllPointTechInfo(nLaserLdcType, nIndex);
        }
    }
    return nTotal;
}

void DataSource::CalDrawListLengthInfo()
{
    //计算当前曲线加工长度与空走长度
    double dCurveLen = 0;
    double dFastMoveLen = 0;
    unsigned int nCurveLen = 0;
    unsigned int nFastMoveLen = 0;
    foreach(auto pDraw, m_DrawList) {
        if (pDraw == nullptr) {
            continue;
        }
        nCurveLen += pDraw->GetLength();
        nFastMoveLen += pDraw->GetLengthFastMove();
    }
    dCurveLen = nCurveLen / DATA_UNIT;
    dFastMoveLen = nFastMoveLen / DATA_UNIT;
    emit update_work_path_len(dCurveLen);
    emit update_fastmove_path_len(dFastMoveLen);
}

QStringList DataSource::get_all_file(QString path, QString filter)
{
    QDir searchDir = QDir(path);
    QStringList files = searchDir.entryList(QDir::Files | QDir::Readable, QDir::Name);

    QStringList list;
    foreach(QString str, files) {
        if (filter == "*" || str.endsWith(filter)) {
            list.append(str);
        }
    }

    return list;
}

//文字数据转曲线数组
void DataSource::SelTextToGroup() {
    // 文字类型现在使用 m_TextPath 保存，不再转换为 CGroup
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("SelTextToGroup");//lxz
    //source_unlock("SelTextToGroup");//lxz
}

/** 所有文字转换成曲线
 * @brief CadMgr2D::ChangeAllText
 */
void DataSource::ChangeAllText()
{
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("ChangeAllText");//lxz
    int nLen = m_DrawList.count();
    for (int i = 0; i < nLen; i++) {
        TextToGroup(m_DrawList, i);
    }
    //source_unlock("ChangeAllText");//lxz
}
/** 递归转换文字
 * @brief CadMgr2D::TextToGroup
 * @param pDraw
 * @param tDrawList
 * @param nIndex
 */
void DataSource::TextToGroup(QList<CDraw*>& tDrawList, int nIndex) {
}

//接收QML消息，改变文本绘制的数据
void DataSource::ChangeTextInfo(QStringList textList)
{
    for (const auto& pDraw : GetSelList()) {
        QMutexLocker locker(&_sourct_mutex);
        //source_lock("ChangeTextInfo");//lxz
        if (pDraw->getDrawType() == DRAWTYPE_TEXT) {
            Curve* pCurve = (Curve*)pDraw;
            ElementText* pText = (ElementText*)(pCurve->GetEleListNode(0));
            //pText->m_strText = textList.at(0);
            pText->m_nTextHeigth = textList[1].toInt();
            pText->m_nTextColumn = textList[2].toInt();
            pText->m_strFont = textList[3];
            pText->m_nFontIndex = textList[4].toInt();
            pText->m_nFontPackIndex = textList[6].toInt();
            pText->m_strText = textList[7];
            double radian = CadMath::AngleToRadian(textList[5].toDouble());
            pText->m_dAngle = radian;
            pText->m_bPathDirty = true;
            pText->BuildTextPath();
            pText->TextToDraw();

            // 文字类型现在使用 m_TextPath 保存，不再需要 SimplifyNode 处理

            pText->m_elementRect.reset();
        }
        //source_unlock("ChangeTextInfo");//lxz
    }
    CalSelectRect();
    //update();
}

void DataSource::ChangeTextTmpInfo(QStringList textList)
{
    //int nLen = GetClipListCount();

    for (const auto& tDraw : GetClipList()) {
        QMutexLocker locker(&m_MutexClip);//lxz
        //m_MutexClip.lock();
        if (!tDraw)
        {
            continue;
        }

        if (tDraw->getDrawType() == DRAWTYPE_TEXT) {
            Curve* pCurve = (Curve*)tDraw;
            if (!pCurve)
            {
                continue;
            }

            ElementText* pText = (ElementText*)(pCurve->GetEleListNode(0));
            if (!pText)
            {
                continue;
            }
            if (textList.size() < 7)
            {
                continue;
            }

            //pText->m_strText = textList.at(0);
            pText->m_nTextHeigth = textList[1].toInt();
            pText->m_nTextColumn = textList[2].toInt();
            pText->m_strFont = textList[3];
            pText->m_nFontIndex = textList[4].toInt();
            pText->m_nFontPackIndex = textList[6].toInt();
            pText->m_strText = textList[7];
            double radian = CadMath::AngleToRadian(textList[5].toDouble());
            pText->m_dAngle = radian;
            pText->m_bPathDirty = true;
            pText->BuildTextPath();
            pText->TextToDraw();
            pText->SetDrawPen(pText->getColor().name(), pText->getLayer());
            pText->m_elementRect.reset();
        }
        //m_MutexClip.unlock();
    }
    CalClipRect();

    SetViewType(VIEWTYPE_SEL, OP_COPY_IMPORT);//设置为导入图形粘贴模式
    //update();
}

void DataSource::UpdateTextInfo()
{
    int nLen = m_SelList.size();
    if (nLen == 0) {
        LOG_WARNING("m_SelList is empty in UpdateTextInfo");
        return;
    }

    for (int i = 0; i < nLen; i++) {
        if (!m_SelList[i]) {
            LOG_WARNING("m_SelList[" << i << "] is null");
            continue;
        }
        if (m_SelList[i]->getDrawType() == DRAWTYPE_TEXT) {
            Curve* pCurve = (Curve*)m_SelList[i];
            if (!pCurve || pCurve->GetEleListCount() == 0) {
                LOG_WARNING("pCurve is null or empty");
                continue;
            }
            ElementText* pText = (ElementText*)(pCurve->GetEleListNode(0));
            if (!pText) {
                LOG_WARNING("pText is null");
                continue;
            }
            QStringList textList;
            QString str;
            double dAngle = 0.0;

            textList.append(pText->m_strText);//0
            str.setNum(pText->m_nTextHeigth);
            textList.append(str);//1
            str.setNum(pText->m_nTextColumn);
            textList.append(str);//2
            textList.append(pText->m_strFont);//3
            str.setNum(pText->m_nFontIndex);
            textList.append(str);//4
            dAngle = pText->m_dAngle;// / PI;//CadMath::RadianToAngle(pText->m_dAngle);
            dAngle *= (180.0 / 3.1415926);
            str.setNum(dAngle);
            textList.append(str);//5
            str.setNum(pText->m_nFontPackIndex);
            textList.append(str);//6

            emit set_text_by_cpp(textList);
            return;
        }
    }
}

void DataSource::UpdateTextTmpInfo()
{
    int nLen = GetClipListCount();
    for (int i = 0; i < nLen; i++) {
        CDraw* tDraw = GetClipNode(i);
        if (tDraw->getDrawType() == DRAWTYPE_TEXT) {
            Curve* pCurve = (Curve*)tDraw;
            ElementText* pText = (ElementText*)(pCurve->GetEleListNode(0));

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
            return;
        }
    }
}

/** 创建加工数据，在Curve类拷贝m_ElementList数据到m_EquidisList
 * @brief DataSource::CreatProcessData
 */
void DataSource::CreatProcessData(unsigned char cType)
{
    LOG_INFO(QString("cType = %1, m_DrawList count = %2").arg(cType).arg(m_DrawList.count()).toStdString());

    if (m_DrawList.isEmpty()) {
        LOG_WARNING("m_DrawList is empty in CreatProcessData");
        return;
    }
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("CreatProcessData");//lxz
    foreach(auto pDraw, m_DrawList) {
        if (!pDraw) {
            LOG_WARNING("pDraw is null in m_DrawList");
            continue;
        }
        pDraw->CreatProcessData(cType);
    }
    //source_unlock("CreatProcessData");//lxz
}

void DataSource::ClearProcessData()
{
    foreach(auto pDraw, m_DrawList) {
        pDraw->ClearProcessData();
    }
}

void DataSource::CreatSimulatePoint(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint)
{
    LOG_INFO(QString("m_DrawList count = %1").arg(m_DrawList.count()).toStdString());

    if (m_DrawList.isEmpty()) {
        LOG_WARNING("m_DrawList is empty in CreatSimulatePoint");
        return;
    }
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("CreatSimulatePoint");//lxz

    m_pGluePointList.clear();
    GluePoint::ClearAppendPointIndex();
    foreach(auto pDraw, m_DrawList) {
        if (!pDraw) {
            LOG_WARNING("pDraw is null in m_DrawList (ClearGluePt)");
            continue;
        }
        pDraw->ClearGluePt();
    }

    foreach(auto pDraw, m_DrawList) {
        if (!pDraw) {
            LOG_WARNING("pDraw is null in m_DrawList (CalGluePt)");
            continue;
        }
        pDraw->CalGluePt(dMaxDist, dMinDist, dPointLen, npTotalPoint, m_pGluePointList);
    }
    //source_unlock("CreatSimulatePoint");//lxz
}

void DataSource::CreatSimulatePoint_sel(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint)
{
    LOG_INFO(QString("m_SelList count = %1").arg(m_SelList.count()).toStdString());

    if (m_SelList.isEmpty()) {
        LOG_WARNING("m_SelList is empty in CreatSimulatePoint_sel");
        return;
    }
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("CreatSimulatePoint_sel");//lxz
    m_pGluePointList.clear();
    GluePoint::ClearAppendPointIndex();
    foreach(auto pDraw, m_DrawList) {
        if (!pDraw) {
            LOG_WARNING("pDraw is null in m_DrawList");
            continue;
        }
        pDraw->ClearGluePt();
    }
    foreach(auto pDraw, m_SelList) {
        if (!pDraw) {
            LOG_WARNING("pDraw is null in m_SelList");
            continue;
        }
        pDraw->CalGluePt(dMaxDist, dMinDist, dPointLen, npTotalPoint, m_pGluePointList);
    }
    //source_unlock("CreatSimulatePoint_sel");//lsz
}

void DataSource::CreatComparePoint(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint)
{
    m_pGluePointList.clear();
    GluePoint::ClearAppendPointIndex();
    foreach(auto pDraw, m_DrawList) {
        pDraw->CalEquidisPt(dMaxDist, dMinDist, dPointLen, npTotalPoint, m_pGluePointList, 0);
    }
}

void DataSource::ClearGluePoint()
{
    GluePoint::ClearAppendPointIndex();
    foreach(auto pDraw, m_DrawList) {
        pDraw->ClearEquidisPt();
    }
}

//告诉QML状态发生变化
void DataSource::TellQmlStateChange()
{
    SetCheckDrawType();
}

//告诉QML当前选中的图形类型
void DataSource::SetCheckDrawType()
{
    if (m_SelList.isEmpty() == true) {
        if (m_ViewType != VIEWTYPE_SEL && m_ViewType != VIEWTYPE_VISION) {
            SetPropertyType("null");
            //SetViewType(VIEWTYPE_SEL,m_ViewSubType);
        }
        else if (m_ViewType == VIEWTYPE_VISION) {
            SetPropertyType("vision");
        }
        else if (m_ViewType == VIEWTYPE_SEL) {
            SetPropertyType("null");
        }
        else {
            SetPropertyType("null");
        }
        return;
    }

    //查找选中图形的类别  以第一个图为准
    if (m_SelList.count() > 0) {
        int nLen = m_SelList.count();
        for (int i = 0; i < nLen; i++) {
            CDraw* pDraw = m_SelList[i];

            //矢量图

            if (pDraw->getDrawType() <= DRAWTYPE_PIECE) {
                //显示路径属性
                SetPropertyType("vector");
                break;
            }
            //位图
            else if (pDraw->getDrawType() == DRAWTYPE_DIB) {
                //显示位图属性
                SetPropertyType("bitmap");
                if (m_SelList.size() > 1) {
                    SetPropertyType("vector");
                }
                else if (m_SelList.size() == 1) {
                    //传递位图数据
                    QImage* pImage = GetImageFromDraw(pDraw);//选中的图 我要的Mat 不是这个 我处理一下 稍等
                    //框选的时候我把这个图传出来，稍等

                    set_image(*pImage);
                }
            }
            //字体
            else if (pDraw->getDrawType() == DRAWTYPE_TEXT) {
                //显示字体属性
                SetPropertyType("text");
            }
        }
    }
}

void DataSource::GetDrawCatchPt()
{
    if (m_nEnableCatchDrawPt == 1) {
        QMutexLocker locker(&_sourct_mutex);
        //source_lock("GetDrawCatchPt");//lxz
        m_nPtDrawLock = 1;

        try {
            m_ptDrawList.clear();
            foreach(auto pDraw, m_DrawList) {
                if (!pDraw)
                {
                    continue;
                }

                pDraw->GetCatchPoint(m_ptDrawList);
            }
        }
        catch (...) {
            // 发生异常时继续执行，不阻塞程序
        }

        m_nPtDrawLock = 0;
        //source_unlock("GetDrawCatchPt");//lxz
    }
}

void DataSource::SetPropertyType(QString strPropertyType)
{
    if (strPropertyType == m_strPropertyType) {
        return;
    }
    m_strPropertyType = strPropertyType;

    emit property_type(m_strPropertyType);
}

void DataSource::SetOrigin(int nOrigin)
{
    m_nOrigin = nOrigin;
    paint_para->m_mirror = nOrigin;
}

void DataSource::SimplifyNode(CDraw* pDraw)
{
    if (!pDraw) {
        LOG_WARNING("pDraw is null in SimplifyNode");
        return;
    }

    if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
        CGroup* pGroup = (CGroup*)pDraw;
        foreach(auto tDraw, pGroup->m_GroupList) {
            if (!tDraw) {
                LOG_WARNING("tDraw is null in m_GroupList");
                continue;
            }
            SimplifyNode(tDraw);
        }
    }
    else if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
        CPiece* pPiece = (CPiece*)pDraw;
        foreach(auto tDraw, pPiece->m_CurveList) {
            if (!tDraw) {
                LOG_WARNING("tDraw is null in m_CurveList");
                continue;
            }
            SimplifyNode(tDraw);
        }
    }
    else if (pDraw->getDrawType() == DRAWTYPE_LAYER) {
        CLayer* pLayer = (CLayer*)pDraw;
        foreach(auto tDraw, pLayer->m_LayerList) {
            if (!tDraw) {
                LOG_WARNING("tDraw is null in m_LayerList");
                continue;
            }
            SimplifyNode(tDraw);
        }
    }
    else if (pDraw->getDrawType() == DRAWTYPE_CURVE || pDraw->getDrawType() == DRAWTYPE_ELLIPSE) {
        Curve* pCurve = (Curve*)pDraw;
        //此处写节点简化算法，在当前线程运行，使用BaseStruct的数据结构实现
        CurveOptm cvoptm;
        cvoptm.ISimplifyCurve(pCurve);
    }
}

//*************************填充功能*********************************

void DataSource::ExcFill(CPiece* pPiece, double dPresion, double dBlanksize) {
    FillAlg         m_fillAlg;
    int nLayer = pPiece->getLayer();

    Paths64 in_paths, out_paths;
    //嵌套填充时，饶边存在内缩饶边和外扩饶边，包含次数奇数的图形执行外扩饶边，包含次数偶数执行内缩饶边
    Paths64 in_sidepath, out_sidepath;//内缩饶边

    CDraw* pTmDraw = pPiece->m_pTmDraw;//模板图元
    //判断模板旋向，设置为顺时针传入填充功能模块
    Curve* pCurve = (Curve*)pTmDraw;
    pCurve->m_cEnableFram = pPiece->m_bEnableFram;//传递使能轮廓到模板图元，加工工艺module会用到
    int nRes = pCurve->GetCurveDir();
    if (nRes == 1) {//逆时针则转换为顺时针
        pCurve->TransDir();
    }
    //生成外轮廓数据
    QList<MPoint> tPtList;
    pCurve->GetAllPoint(tPtList);
    int nPtLen = tPtList.count();

    Path64 tpath;
    for (int i = 0; i < nPtLen; i++) {
        MPoint pt = tPtList[i];
        tpath.push_back(Point64(pt.x(), pt.y()));
    }

    in_paths.push_back(tpath);
    in_sidepath.push_back(tpath);
    tpath.clear();

    int nLen = pPiece->m_CurveList.count();
    for (int i = 0; i < nLen; i++) {
        CDraw* tDraw = pPiece->m_CurveList[i];
        if (tDraw != pTmDraw) {
            Curve* tCurve = (Curve*)tDraw;
            int nContain = tCurve->m_nBeContain % 2;
            //检查被包含次数，如果是偶数次则强制设置为顺时针
            if (nContain == 0) {
                int tRes = tCurve->GetCurveDir();
                if (tRes == 1) {//返回1表示逆时针 图形为逆时针则需转为顺时针
                    tCurve->TransDir();
                }
                //tCurve->SetFill(1);//设置该图形为模板图形，带填充数据
            }
            else if (nContain == 1) {
                int tRes = tCurve->GetCurveDir();
                if (tRes == -1) {//返回-1表示顺时针 图形为顺时针则需转为逆时针
                    tCurve->TransDir();
                }
                //tCurve->SetFill(0);//设置该图形为普通图形
            }
            //奇数次强制设置为顺时针
            //生成内轮廓数据
            QList<MPoint> tptList;
            tCurve->GetAllPoint(tptList);
            int nptLen = tptList.count();

            Path64 path;
            for (int j = 0; j < nptLen; j++) {
                MPoint pt = tptList[j];
                path.push_back(Point64(pt.x(), pt.y()));
            }

            in_paths.push_back(path);
            if (nContain == 0) {
                in_sidepath.push_back(path);//有填充数据的轮廓都要加入到饶边数据链表
            }
            else {
                out_sidepath.push_back(path);
            }

            path.clear();
        }
    }

    if (dPresion == 0) {
        dPresion = 0.5;
    }
    int nBlanksize = 0;
    nBlanksize = int(dBlanksize * DATA_UNIT);

    //执行填充功能
    m_fillAlg.gx_fill_alg(in_paths, out_paths, nBlanksize, int(dPresion * DATA_UNIT));

    //把返回的填充线 输入到外轮廓填充数据结构
    int nOut = (int)out_paths.size();
    for (int i = 0; i < nOut; i++) {
        Curve* tPathCurve = new Curve();
        NewCurvePara((CDraw*)pPiece, (CDraw*)tPathCurve);
        Path64 drawPath = out_paths[i];
        ElementPolyline* pPolyline = new ElementPolyline();
        for (uint i = 0; i < drawPath.size(); i++) {
            Point64 lp = drawPath[i];
            pPolyline->AddPoint(MPoint(lp.x, lp.y));
        }
        tPathCurve->append((ElementBase*)pPolyline);
        m_FillListArr[nLayer].append((CDraw*)tPathCurve);
    }

    //执行饶边一次
    if (pPiece->m_bRunSide == 1) {
        //内缩饶边
        for (uint j = 0; j < in_sidepath.size(); j++) {
            Paths64 in_tmsidepath;
            Paths64 out_tmside;

            in_tmsidepath.push_back(in_sidepath[j]);
            m_fillAlg.get_single_inner(in_tmsidepath, out_tmside, int(pPiece->m_dBlankSize * DATA_UNIT));
            int tOut = (int)out_tmside.size();
            for (int i = 0; i < tOut; i++) {
                Curve* tPathCurve = new Curve();
                NewCurvePara((CDraw*)pPiece, (CDraw*)tPathCurve);
                Path64 drawPath = out_tmside[i];
                ElementPolyline* pPolyline = new ElementPolyline();
                for (uint i = 0; i < drawPath.size(); i++) {
                    Point64 lp = drawPath[i];
                    pPolyline->AddPoint(MPoint(lp.x, lp.y));
                }
                tPathCurve->append((ElementBase*)pPolyline);
                m_FillListArr[nLayer].append((CDraw*)tPathCurve);
            }
        }

        //外扩饶边
        for (uint j = 0; j < out_sidepath.size(); j++) {
            Paths64 in_tmsidepath;
            Paths64 out_tmside;

            in_tmsidepath.push_back(out_sidepath[j]);
            m_fillAlg.get_single_inner(in_tmsidepath, out_tmside, int(-pPiece->m_dBlankSize * DATA_UNIT));
            int tOut = (int)out_tmside.size();
            for (int i = 0; i < tOut; i++) {
                Curve* tPathCurve = new Curve();
                NewCurvePara((CDraw*)pPiece, (CDraw*)tPathCurve);
                Path64 drawPath = out_tmside[i];
                ElementPolyline* pPolyline = new ElementPolyline();
                for (uint i = 0; i < drawPath.size(); i++) {
                    Point64 lp = drawPath[i];
                    pPolyline->AddPoint(MPoint(lp.x, lp.y));
                }
                tPathCurve->append((ElementBase*)pPolyline);
                m_FillListArr[nLayer].append((CDraw*)tPathCurve);
            }
        }
    }

    //pPiece->m_pTmDraw->SetFill(true);

    CalSelectRect();

    in_paths.clear();
    out_paths.clear();
    out_sidepath.clear();
    in_sidepath.clear();
}

void DataSource::ExcFill(CGroup* pGroup, double dPresion, double dBlanksize)
{
    FillAlg         m_fillAlg;
    int nLen = pGroup->m_GroupList.count();
    double dDrawHeight = pGroup->CalcRect().Height() / DATA_UNIT;
    int nLineNum = dDrawHeight / dPresion;//算出整数的段数
    dPresion = dDrawHeight / nLineNum;// 均匀化间隙

    Paths64 in_paths, out_paths;
    Paths64 in_sidepath, out_sidepath;//内缩饶边

    int nLayer = pGroup->getLayer();

    for (int j = 0; j < nLen; j++) {
        CDraw* pDraw = pGroup->m_GroupList[j];
        if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
            CPiece* pPiece = (CPiece*)pDraw;
            //嵌套填充时，饶边存在内缩饶边和外扩饶边，包含次数奇数的图形执行外扩饶边，包含次数偶数执行内缩饶边
            CDraw* pTmDraw = pPiece->m_pTmDraw;//模板图元
            //判断模板旋向，设置为顺时针传入填充功能模块
            Curve* pCurve = (Curve*)pTmDraw;
            pCurve->m_cEnableFram = pPiece->m_bEnableFram;//传递使能轮廓到模板图元，加工工艺module会用到
            int nRes = pCurve->GetCurveDir();
            if (nRes == 1) {//逆时针则转换为顺时针
                pCurve->TransDir();
            }

            //生成外轮廓数据
            QList<MPoint> tPtList;
            pCurve->GetAllPoint(tPtList);
            int nPtLen = tPtList.count();
            Path64 tpath;
            for (int i = 0; i < nPtLen; i++) {
                MPoint pt = tPtList[i];
                tpath.push_back(Point64(pt.x(), pt.y()));
            }
            in_paths.push_back(tpath);
            in_sidepath.push_back(tpath);
            tpath.clear();

            int nLen = pPiece->m_CurveList.count();
            for (int i = 0; i < nLen; i++) {
                CDraw* tDraw = pPiece->m_CurveList[i];
                if (tDraw != pTmDraw) {
                    Curve* tCurve = (Curve*)tDraw;
                    int nContain = tCurve->m_nBeContain % 2;
                    //检查被包含次数，如果是偶数次则强制设置为顺时针
                    if (nContain == 0) {
                        int tRes = tCurve->GetCurveDir();
                        if (tRes == 1) {//返回1表示逆时针 图形为逆时针则需转为顺时针
                            tCurve->TransDir();
                        }
                        //tCurve->SetFill(1);//设置该图形为模板图形，带填充数据
                    }
                    else if (nContain == 1) {
                        int tRes = tCurve->GetCurveDir();
                        if (tRes == -1) {//返回-1表示顺时针 图形为顺时针则需转为逆时针
                            tCurve->TransDir();
                        }
                        //tCurve->SetFill(0);//设置该图形为普通图形
                    }

                    //奇数次强制设置为顺时针
                    //生成内轮廓数据
                    QList<MPoint> tptList;
                    tCurve->GetAllPoint(tptList);
                    int nptLen = tptList.count();

                    Path64 path;
                    for (int j = 0; j < nptLen; j++) {
                        MPoint pt = tptList[j];
                        path.push_back(Point64(pt.x(), pt.y()));
                    }

                    in_paths.push_back(path);
                    if (nContain == 0) {
                        in_sidepath.push_back(path);//有填充数据的轮廓都要加入到饶边数据链表
                    }
                    else {
                        out_sidepath.push_back(path);
                    }

                    path.clear();
                }
            }
        }
    }

    if (dPresion == 0) {
        dPresion = 0.5;
    }
    int nBlanksize = 0;
    nBlanksize = int(dBlanksize * DATA_UNIT);

    //执行填充功能
    int nPresion = int(dPresion * DATA_UNIT);
    if (nPresion <= 0) {
        nPresion = 50;
    }
    m_fillAlg.dkgx_fill_alg(in_paths, out_paths, nBlanksize, int(dPresion * DATA_UNIT));
    //m_fillAlg.hx_fill_alg(in_paths,out_paths,nBlanksize,int(dPresion*DATA_UNIT));  //回形填充
   //0727清空m_FillListArr的数据再appen数据，防止内存泄漏
    int ncount = m_FillListArr[nLayer].count();  //nLayer = pGroup->m_nLayer;
    for (int j = 0; j < ncount; j++) {
        delete m_FillListArr[nLayer][j];
        m_FillListArr[nLayer][j] = nullptr;
    }

    m_FillListArr[nLayer].clear();

    //把返回的填充线 输入到外轮廓填充数据结构
    int nOut = (int)out_paths.size();
    for (int i = 0; i < nOut; i++) {
        Curve* tPathCurve = new Curve();
        NewCurvePara((CDraw*)pGroup, (CDraw*)tPathCurve);
        Path64 drawPath = out_paths[i];
        ElementPolyline* pPolyline = new ElementPolyline();
        for (uint j = 0; j < drawPath.size(); j++) {
            Point64 lp = drawPath[j];
            pPolyline->AddPoint(MPoint(lp.x, lp.y));
        }
        tPathCurve->append((ElementBase*)pPolyline);
        m_FillListArr[nLayer].append((CDraw*)tPathCurve);
    }

    in_paths.clear();
    out_paths.clear();
    out_sidepath.clear();
    in_sidepath.clear();
}

CGroup* DataSource::AutoPieceForFillFunc(QString filename, QList<CDraw*>& tDrawList)
{
    QString strcolor;
    CGroup* m_pNewPieceGroup = new CGroup;
    m_pNewPieceGroup->setDrawType(DRAWTYPE_GROUP); //定义为群组类型
    m_pNewPieceGroup->setGroupName(filename);

    while (tDrawList.count() > 0) {
        CPiece* pPiece = FinePiece_fill(tDrawList);//查找当前最大轮廓
        if (pPiece != nullptr) {//裁片不为空，则表示已经找到当前最大轮廓
            m_pNewPieceGroup->m_GroupList.append(pPiece);
            NewCurvePara((CDraw*)pPiece, (CDraw*)m_pNewPieceGroup);
            //计算当前模板包含哪些图形，把包含的图形都取出放到模板数   据结构
            //int nLen = tDrawList.count();
            CRectEx tPiecerc = pPiece->CalcRect();
            for (int i = 0; i < tDrawList.count(); i++) {
                CDraw* pDraw = tDrawList[i];
                Curve* tCurve = (Curve*)pDraw;
                CRectEx trc = pDraw->CalcRect();
                if (tPiecerc.IsInclude(trc)) {//当前图形外框被裁片外框包含
                    //进一步判断曲线是否在裁片曲线范围内
                    int nRes = pPiece->IsCurveInCurve(pDraw);
                    if (nRes == 1) {
                        tCurve->m_nBeContain++;//增加一次被包含的次数
                        strcolor = CDraw::GetCadColor(pPiece->getLayer()).name();
                        pDraw->SetDrawPen(strcolor, pPiece->getLayer());
                        pDraw->m_bTemplate = false;
                        pPiece->m_CurveList.append(pDraw);
                        tDrawList.removeAt(i);
                        i--;

                        //判断当前图形tCurve是否被链表后面两个图形所包含
                        for (int j = 0; j < tDrawList.count(); j++) {
                            int tRes = 0;
                            CRectEx trc1 = tDrawList[j]->CalcRect();
                            if (trc1.IsInclude(trc)) {//当前图形外框被裁片外框包含
                                tRes = tDrawList[j]->IsCurveInCurve(pDraw);
                                if (tRes == 1) {//后面的图元包含当前图元
                                    tCurve->m_nBeContain++;//增加一次被包含的次数
                                }
                            }
                            if (trc.IsInclude(trc1)) {
                                tRes = 0;
                                tRes = pDraw->IsCurveInCurve(tDrawList[j]);
                                if (tRes == 1) {
                                    Curve* tC = (Curve*)tDrawList[j];
                                    tC->m_nBeContain++;//增加一次被包含的次数
                                }
                            }
                        }
                    }
                }
            }

            //CheckPieceContain(pPiece);
        }
    }

    //检查裁片内各个图形被包含的次数

    return m_pNewPieceGroup;
}

CPiece* DataSource::FinePiece_fill(QList<CDraw*>& tDrawList) {
    int nLen = tDrawList.count();
    if (nLen == 0) {
        return nullptr;
    }
    int nMaxIndex = 0;//假设第0个面积最大
    tDrawList[0]->CalcRect();
    double nWidth = tDrawList[0]->m_DrawRect.Width() / DATA_UNIT;
    double nHeight = tDrawList[0]->m_DrawRect.Width() / DATA_UNIT;
    double nArea = nWidth * nHeight;
    double tArea = 0;
    for (int i = 1; i < nLen; i++) {
        CDraw* pDraw = tDrawList[i];
        Curve* pCurve = (Curve*)pDraw;
        pCurve->m_nBeContain = 0;

        tDrawList[i]->CalcRect();
        double tWidth = pDraw->m_DrawRect.Width() / DATA_UNIT;
        double tHeight = pDraw->m_DrawRect.Width() / DATA_UNIT;
        tArea = tWidth * tHeight;
        if (tArea > nArea) {//后边查找到面积更大，则置换
            nMaxIndex = i;
            nArea = tArea;
        }
    }
    //最终得到面积最大的图形，生成裁片轮廓
    CPiece* pPiece = new CPiece();
    pPiece->setDrawType(DRAWTYPE_PIECE);
    NewCurvePara(tDrawList[nMaxIndex], (CDraw*)pPiece);

    CDraw* tDraw = tDrawList[nMaxIndex];

    pPiece->m_CurveList.append(tDraw);//把轮廓加入到裁片
    QString strcolor = CDraw::GetCadColor(tDraw->getLayer()).name();
    tDraw->SetDrawPen(strcolor, tDraw->getLayer());
    tDraw->m_bTemplate = true;
    pPiece->m_pTmDraw = tDraw;
    Curve* tCurve = (Curve*)tDraw;
    tCurve->m_nBeContain = 0;
    pPiece->m_npNum = 1;
    QString str = pPiece->m_strTemplateName;
    if (str == "")
        pPiece->m_sName = QString("Blk%1").arg(nMaxIndex);
    else
        pPiece->m_sName = str;

    tDrawList.removeAt(nMaxIndex);//已经把模板放入到裁片类，所以从链表移除模板数据
    return pPiece;
}

/**
 * @brief CadMgr2D::autoSort_lessFastMove
 * @param ptStart 最短路径参考起点
 */
MPoint DataSource::autoSort_lessFastMove(QList<CDraw*>& t_DrawList, MPoint ptStart)
{
    QList<CDraw*> t_LayerDrawListArr[LAYERNUM];//按图层分类存放图形  12
    QList<CDraw*> t_LayerDibListArr[LAYERNUM];//按图层分类存放位图 12
    QList<CDraw*> t_Group;//专门存放群组数据
    QList<CDraw*> t_Piece;//专门存放裁片数据
    MPoint ptEnd = ptStart;
    int nLen = t_DrawList.count();
    if (nLen == 0) {
        return ptEnd;
    }
    int nLayerCount = m_pLayerInfo->m_LayerList.count();
    if (nLayerCount == 0) {
        return ptEnd;
    }

    //从图形信息数据获取图层编号
    int nFirstLayer = m_pLayerInfo->m_LayerList[0]->m_nLayer;
    int nLastLayer = m_pLayerInfo->m_LayerList[nLayerCount - 1]->m_nLayer;
    //把数据按图层分类
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = t_DrawList[i];
        switch (pDraw->getDrawType()) {
        case DRAWTYPE_GROUP:
        {
            t_Group.append(pDraw);
            //UpdateLayerDrawList(pDraw,t_LayerDrawListArr,t_LayerDibListArr,nFirstLayer,nLastLayer);
            break;
        }
        case DRAWTYPE_TEXT:
        {
            // 文字类型现在使用 m_TextPath 保存，不再需要递归排序处理
            UpdateLayerDrawList(pDraw, t_LayerDrawListArr, t_LayerDibListArr, nFirstLayer, nLastLayer);
            break;
        }
        case DRAWTYPE_PIECE:
        {
            t_Piece.append(pDraw);
            //UpdateLayerDrawList(pDraw,t_LayerDrawListArr,t_LayerDibListArr,nFirstLayer,nLastLayer);
            break;
        }
        default:
        {
            UpdateLayerDrawList(pDraw, t_LayerDrawListArr, t_LayerDibListArr, nFirstLayer, nLastLayer);
            break;
        }
        }
    }
    t_DrawList.clear();

    //排序裁片
    if (true) {
        QList<CDraw*> t_DestDrawList;

        //排序功能函数
        ptEnd = lessMove_layer(ptStart, t_Piece, t_DestDrawList);
        foreach(auto tDraw, t_DestDrawList) {
            t_DrawList.append(tDraw);
        }
        //把群组数据依次添加到末尾
        nLen = t_Piece.count();
        for (int i = 0; i < nLen; i++) {
            CDraw* pDraw = t_Piece[i];
            CPiece* pPiece = (CPiece*)pDraw;
            autoSort_lessFastMove(pPiece->m_CurveList, ptStart);//递归调用整个版面的最短路径排序
        }
    }
    //排序群组
    if (true) {
        QList<CDraw*> t_DestDrawList;

        //排序功能函数
        ptEnd = lessMove_layer(ptEnd, t_Group, t_DestDrawList);
        foreach(auto tDraw, t_DestDrawList) {
            t_DrawList.append(tDraw);
        }
        nLen = t_Group.count();
        for (int i = 0; i < nLen; i++) {
            CDraw* pDraw = t_Group[i];
            CGroup* pGroup = (CGroup*)pDraw;
            autoSort_lessFastMove(pGroup->m_GroupList, ptEnd);//递归调用整个版面的最短路径排序
        }
    }

    //获取到图层顺序列表
    for (int i = 0; i < nLayerCount; i++) {
        //从图形信息数据获取图层编号
        int nLayer = m_pLayerInfo->m_LayerList[i]->m_nLayer;
        //单个图层排序
        QList<CDraw*> t_DestDrawList;
        QList<CDraw*> t_DestDibList;

        //排序功能函数
        ptEnd = lessMove_layer(ptEnd, t_LayerDrawListArr[nLayer], t_DestDrawList);
        foreach(auto tDraw, t_DestDrawList) {
            t_DrawList.append(tDraw);
        }

        ptEnd = lessMove_layer(ptEnd, t_LayerDibListArr[nLayer], t_DestDibList);

        foreach(auto tDibDraw, t_DestDibList) {
            t_DrawList.append(tDibDraw);
        }

        t_DestDrawList.clear();
        t_DestDibList.clear();
        t_LayerDrawListArr[nLayer].clear();
        t_LayerDibListArr[nLayer].clear();
    }

    return ptEnd;
}

/**
 * @brief CadMgr2D::lessMove_layer 图层内最短路径排序
 * @param ptStart 图层排序参考起点，以该点作为参考开始排序
 * @param t_LayerDrawList
 * @param t_LayerDibList
 * @return 返回排序后末尾点
 */
MPoint DataSource::lessMove_layer(MPoint ptStart, QList<CDraw*>& t_LayerDrawList, QList<CDraw*>& t_DestDrawList)
{
    MPoint ptEnd;
    if (t_LayerDrawList.count() == 0) {
        return ptStart;
    }
    //给图形划分区域，首先区域进行排序
    GridData tGrid;
    tGrid.CreatGrid(t_LayerDrawList, 50);//生成网格
    tGrid.AddDrawToGridList(t_LayerDrawList);//把各条曲线加入到网格

    //以ptStart为起点，按网格为单位遍历整个图层图形
    int nCurNodeIndex = tGrid.SearchLessLenGrid(ptStart.toPoint());
    int nNewNodeIndex = 0;

    //遍历网格内所有图形，并且把图形从网格里取出存放到目标位置
    while (true) {
        //在 nCurNodeIndex 编号的网格内 查找距离ptStart最近的曲线
        CDraw* pDraw = nullptr;
        pDraw = tGrid.GetNextSortDraw((ptStart), nNewNodeIndex, nCurNodeIndex);
        nCurNodeIndex = nNewNodeIndex;
        if (pDraw == nullptr) {
            break;
        }
        t_DestDrawList.append(pDraw);//把排序结果加入到目标链表
    }
    ptEnd = ptStart;
    return ptEnd;
}

/** 根据图层编号，把图元数据按图层编号对应的数组存放
 * @brief CadMgr2D::UpdateLayerDrawList
 * @param pDraw
 * @param t_LayerDrawListArr
 * @param t_LayerDibListArr
 */
void DataSource::UpdateLayerDrawList(CDraw* pDraw, QList<CDraw*> t_LayerDrawListArr[], QList<CDraw*> t_LayerDibListArr[], int nFirstLayer, int nLastLayer)
{
    //如果是裁片，则默认把裁片归类到第一个图层，如果是群组，则默认归类到最后一个图层
    if (pDraw->getDrawType() == DRAWTYPE_CURVE) {
        int nLayer = pDraw->getLayer();
        t_LayerDrawListArr[nLayer].append(pDraw);
    }
    else if (pDraw->getDrawType() == DRAWTYPE_DIB) {
        int nLayer = pDraw->getLayer();
        t_LayerDibListArr[nLayer].append(pDraw);
    }
    else if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
        t_LayerDrawListArr[nFirstLayer].append(pDraw);
    }
    else if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
        t_LayerDrawListArr[nLastLayer].append(pDraw);
    }
    else {
        int nLayer = pDraw->getLayer();
        t_LayerDrawListArr[nLayer].append(pDraw);
    }
}

/** 创建加工过程中轨迹跟踪功能数据,设置每一个线段的段号
 * @brief DataSource::CreatLocusData
 * @param cCrdIndex 数据源分配所在的坐标系编号
 * @param tDrawList 数据源,可以是CAD页面里部分数据，也可以是CAD页面里全部数据
 */
int DataSource::CreatLocusData(unsigned char cCrdIndex, QList<CDraw*>& tDrawList)
{
    int nTmpStartIndex = 0;
    int nTmpEndIndex = 0;
    int nLen = tDrawList.count();
    CDraw::setSystemProcessStd(0);//设置当前系统为停止中的状态
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = tDrawList[i];
        pDraw->SetCrdIndex(cCrdIndex);
        pDraw->SetProcessStd(cCrdIndex, 0);//设置图形为未加工状态
        nTmpEndIndex = pDraw->setPointStartIndex(nTmpStartIndex);
        nTmpStartIndex = nTmpEndIndex;

    }
    return nTmpEndIndex;
}

/**
 * @brief DataSource::SetCurrentProcessStd
 * @param cCrdIndex
 * @param nCurrentPointIndex
 * @param tDrawList
 * @return
 */
int DataSource::_setCurrentProcessStd(unsigned char cCrdIndex, unsigned int nCurrentPointIndex, QList<CDraw*>& tDrawList, int* pCurrentPos, int nAxisNum)
{
    if (nAxisNum < 2) {
        return -1;
    }
    int nLen = tDrawList.count();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = tDrawList[i];
        if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
            CGroup* pGroup = (CGroup*)pDraw;
            _setCurrentProcessStd(cCrdIndex, nCurrentPointIndex, pGroup->m_GroupList, pCurrentPos, nAxisNum);
        }
        else if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
            CPiece* pPiece = (CPiece*)pDraw;
            _setCurrentProcessStd(cCrdIndex, nCurrentPointIndex, pPiece->m_CurveList, pCurrentPos, nAxisNum);
        }
        else if (pDraw->getDrawType() == DRAWTYPE_LAYER) {
            CLayer* pLayer = (CLayer*)pDraw;
            _setCurrentProcessStd(cCrdIndex, nCurrentPointIndex, pLayer->m_LayerList, pCurrentPos, nAxisNum);
        }
        else {
            Curve* pCurve = (Curve*)pDraw;
            unsigned char cIndex = pCurve->GetCrdIndex();
            if (cCrdIndex != cIndex) {//坐标系筛选
                continue;
            }
            unsigned char cProcessStd = pCurve->GetProcessStd(cCrdIndex);
            if (cProcessStd == 100) {//表示此图形不加工
                continue;
            }
            unsigned int nPointStartIndex = 0;
            unsigned int nPointEndIndex = 0;
            nPointStartIndex = pCurve->getPointStartIndex();
            nPointEndIndex = pCurve->getPointEndIndex();
            if (nCurrentPointIndex >= nPointEndIndex) {
                pCurve->SetProcessStd(cCrdIndex, CURVE_PROCESS_FINISH);//设置为已加工
            }
            else if (nCurrentPointIndex < nPointStartIndex) {
                pCurve->SetProcessStd(cCrdIndex, CURVE_PROCESS_NORMAL);//设置为未加工
            }
            else {
                pCurve->SetProcessStd(cCrdIndex, CURVE_PROCESS_WORKING);//设置为正在加工
                //当前图形正在加工时，针对这个图形处理实时轨迹
                std::optional<Curve*>  pStdCurve;
                pStdCurve = BusinessUtility::clonePartOfCurveWithStartByNearPt(pCurve, MxPoint(pCurrentPos[0], pCurrentPos[1]));
                pCurve->clear_temporary_list();
                Curve* pNewCurve = nullptr;
                if (pStdCurve) {
                    pNewCurve = pStdCurve.value();
                }
                else if (nCurrentPointIndex == nPointEndIndex - 1)
                {
                    pNewCurve = (Curve*)(pCurve->Clone(nullptr));
                }
                if (pNewCurve)
                {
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
                int nCount = pCurve->GetEleListCount();
                for (int n = 0; n < nCount; n++) {
                    ElementBase* pBase = pCurve->GetEleListNode(n);
                    unsigned int nElePointStartIndex = pBase->getPointStartIndex();
                    unsigned int nElePointEndIndex = pBase->getPointEndIndex();
                    if (nCurrentPointIndex >= nElePointEndIndex) {
                        pBase->SetProcessStd(cCrdIndex, CURVE_PROCESS_FINISH);
                    }
                    else if (nCurrentPointIndex < nElePointStartIndex) {
                        pBase->SetProcessStd(cCrdIndex, CURVE_PROCESS_NORMAL);
                    }
                    else {
                        pBase->SetProcessStd(cCrdIndex, CURVE_PROCESS_WORKING);
                    }
                }
            }
        }
    }
    return 0;
}
/** 外部调用接口，加工数据是原数据时，从运控读当前段号，更新状态到数据源
 * @brief DataSource::SetCurrentProcessStd_Single
 * @param cCrdIndex 坐标系号
 * @param nCurrentPointIndex 当前段号
 * @param pCurrentPos 各轴坐标，单位um
 * @param nAxisNum 轴数量
 * @return
 */
int DataSource::SetCurrentProcessStd_Single(unsigned char cCrdIndex, unsigned int nCurrentPointIndex, int* pCurrentPos, int nAxisNum)
{
    int nRes = _setCurrentProcessStd(cCrdIndex, nCurrentPointIndex, m_DrawList, pCurrentPos, nAxisNum);
    update();
    return nRes;
}

int DataSource::SetCurrentEquidisStd_Single(unsigned char cCrdIndex, int nCurrentPointIndex)
{
    GluePoint::SetCurPointIndex(nCurrentPointIndex);
    return 0;
}
/** 外部调用接口 标记当前系统的加工状态
 * @brief DataSource::SetSystemProcessStd
 * @param nSystemProcessStd  0.停止中  1.加工中  2.暂停中
 */
void DataSource::SetSystemProcessStd(int nSystemProcessStd)
{
    if (nSystemProcessStd != SYSTEM_PROCESS_STD_STOP) {
        //加工过程中临时曲线颜色更改为模拟加工轨迹颜色
        ElementBase::SetClrTemporary(ElementBase::GetClrSimulateProcess());
    }
    else {
        //加工结束，临时曲线改回原色
        ElementBase::SetClrTemporary(ElementBase::GetClrTemporary());
        QMutexLocker locker(&_sourct_mutex);
        //source_lock("SetSystemProcessStd");//lxz
        for (auto& pDraw : m_DrawList) {
            _clearTemporaryList(pDraw);
        }
        //source_unlock("SetSystemProcessStd");//lxz
    }
    CDraw::setSystemProcessStd(nSystemProcessStd);
}

int DataSource::GetSystemProcessStd()
{
    return CDraw::getSystemProcessStd();
}

/** 轨迹跟踪结束时调用此函数去除轨迹跟踪高亮数据
 * @brief DataSource::_clearTemporaryList
 * @param pDraw
 */
void DataSource::_clearTemporaryList(CDraw* pDraw)
{
    if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
        CGroup* pGroup = (CGroup*)pDraw;
        for (auto& tDraw : pGroup->m_GroupList) {
            _clearTemporaryList(tDraw);
        }
    }
    else if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
        CGroup* pGroup = (CGroup*)pDraw;
        for (auto& tDraw : pGroup->m_GroupList) {
            _clearTemporaryList(tDraw);
        }
    }
    else if (pDraw->getDrawType() == DRAWTYPE_LAYER) {
        CGroup* pGroup = (CGroup*)pDraw;
        for (auto& tDraw : pGroup->m_GroupList) {
            _clearTemporaryList(tDraw);
        }
    }
    else if (pDraw->getDrawType() == DRAWTYPE_TEXT) {
        // 文字类型现在使用 m_TextPath 保存，不再需要递归清理处理
    }
    else {
        Curve* pCurve = (Curve*)(pDraw);
        pCurve->clear_temporary_list();
    }
}

QList<CDraw*> DataSource::GetClipList()
{
    QMutexLocker locker(&m_MutexClip);//lxz
    //m_MutexClip.lock();
    QList<CDraw*> tClipList = m_ClipList;
    //m_MutexClip.unlock();
    return tClipList;
}

int DataSource::GetClipListCount()
{
    QMutexLocker locker(&m_MutexClip);//lxz
    //m_MutexClip.lock();
    int nLen = m_ClipList.count();
    //m_MutexClip.unlock();
    return nLen;
}

void DataSource::AppendClip(CDraw* pDraw)
{
    QMutexLocker locker(&m_MutexClip);//lxz
    //m_MutexClip.lock();
    m_ClipList.append(pDraw);
    //m_MutexClip.unlock();
}
CDraw* DataSource::GetClipNode(int nIndex)
{
    QMutexLocker locker(&m_MutexClip);//lxz
    //m_MutexClip.lock();

    CDraw* pDraw = m_ClipList[nIndex];
    //m_MutexClip.unlock();
    return pDraw;
}

void DataSource::ClearClipList()
{
    LOG_INFO("");
    QMutexLocker locker(&m_MutexClip);//lxz
    //m_MutexClip.lock();
    m_ClipList.clear();
    //m_MutexClip.unlock();
}

void DataSource::DeleteClipList()
{
    QList<CDraw*> tClipList;
    QMutexLocker locker(&m_MutexClip);//lxz
    //m_MutexClip.lock();
    foreach(auto pDraw, m_ClipList) {
        tClipList.append(pDraw);
    }
    m_ClipList.clear();
    //m_MutexClip.unlock();
    foreach(auto pDraw, tClipList) {
        delete pDraw;
        pDraw = nullptr;
    }
    tClipList.clear();
}

int DataSource::GetViewType()
{
    return  m_ViewType;
}

QString DataSource::GetViewSubType()
{
    return m_ViewSubType;
}

int DataSource::GetDrawListCount() {
    int nCount = 0;
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("GetDrawListCount");//lxz
    nCount = m_DrawList.count();
    //source_unlock("GetDrawListCount");//lxz
    return nCount;
}
int DataSource::GetSelListCount() {
    int nCount = 0;
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("GetSelListCount");//lxz
    nCount = m_SelList.count();
    //source_unlock("GetSelListCount");//lxz
    return nCount;
}
int DataSource::GetSortListCount() {
    int nCount = 0;
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("GetSortListCount");//lxz
    nCount = m_SortList.count();
    //source_unlock("GetSortListCount");//lxz
    return nCount;
}

CDraw* DataSource::GetDrawListNode(int nIndex)
{
    CDraw* pDraw = nullptr;

    //    source_lock("GetDrawListNode");
    int n = m_DrawList.size();
    if (nIndex < 0 && nIndex >= nIndex)
    {
        //source_unlock("GetDrawListNode");
        return pDraw;
    }

    pDraw = m_DrawList[nIndex];
    //    source_unlock("GetDrawListNode");
    return pDraw;
}

CDraw* DataSource::GetSelListNode(int nIndex)
{
    CDraw* pDraw = nullptr;
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("GetSelListNode");//lxz
    pDraw = m_SelList[nIndex];
    //source_unlock("GetSelListNode");//lxz
    return pDraw;
}

CDraw* DataSource::GetSortListNode(int nIndex)
{
    CDraw* pDraw = nullptr;
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("GetSortListNode");//lxz
    pDraw = m_SortList[nIndex];
    //source_unlock("GetSortListNode");//lxz
    return pDraw;
}

const QList<CDraw*>& DataSource::GetDrawList() const
{
    return m_DrawList;
}

QList<CDraw*>& DataSource::GetDrawList_unlock()
{
    return m_DrawList;
}

const QList<CDraw*>& DataSource::GetSelList() const
{
    return m_SelList;
}

const QList<CDraw*>& DataSource::GetSortList() const
{
    return m_SortList;
}

QList<CDraw*>& DataSource::GetSortList_unlock()
{
    return m_SortList;
}

void DataSource::RemoveDrawListNode(CDraw* pDraw)
{
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("RemoveDrawListNode");//lxz
    m_DrawList.removeOne(pDraw);
    //source_unlock("RemoveDrawListNode");//lxz
}

void DataSource::DeleteDrawListNode(CDraw* pDraw)
{
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("RemoveDrawListNode");//lxz
    if (bool ok = m_DrawList.removeOne(pDraw))
    {
        delete pDraw;
        pDraw = nullptr;
    }
    //source_unlock("RemoveDrawListNode");//lxz
}

void DataSource::RemoveSelListNode(CDraw* pDraw)
{
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("RemoveSelListNode");//lxz
    m_SelList.removeOne(pDraw);
    //source_unlock("RemoveSelListNode");//lxz
}

void DataSource::AppendDrawListNode(CDraw* pDraw)
{
    QMutexLocker locker(&_sourct_mutex);
    //source_lock("AppendDrawListNode");//lxz
    m_DrawList.append(pDraw);
    //source_unlock("AppendDrawListNode");//lxz
}

void DataSource::source_lock(QString strFuncName)
{
    m_nMutexIndex++;

    // 记录函数调用次数（全局变量）
    if (!strFuncName.isEmpty())  g_mutexCallCountMap[strFuncName]++;
    if (m_nMutexIndex > 1 || m_nMutexIndex < 0)
    {
        QString strLog = "before lock-> " + strFuncName + ", m_nMutexIndex=" + QString::number(m_nMutexIndex);
        strLog += " | Mutex map: ";
        for (auto it = g_mutexCallCountMap.begin(); it != g_mutexCallCountMap.end(); ++it) {
            strLog += it.key() + ":" + QString::number(it.value()) + " ";
        }
        LOG_WARNING(strLog.toStdString());
    }
    _sourct_mutex.lock();

    if (m_nMutexIndex > 1 || m_nMutexIndex < 0)
    {
        QString strLog = "end lock-> " + strFuncName + ", m_nMutexIndex=" + QString::number(m_nMutexIndex);
        strLog += " | Mutex map: ";
        for (auto it = g_mutexCallCountMap.begin(); it != g_mutexCallCountMap.end(); ++it) {
            strLog += it.key() + ":" + QString::number(it.value()) + " ";
        }
        LOG_ERROR(strLog.toStdString());
    }
}

void DataSource::source_unlock(QString strFuncName)
{
    m_nMutexIndex--;

    // 记录函数调用次数（全局变量）
    if (!strFuncName.isEmpty()) {
        g_mutexCallCountMap[strFuncName]--;
        // 如果计数为0则清除，不保留
        if (g_mutexCallCountMap[strFuncName] == 0) {
            g_mutexCallCountMap.remove(strFuncName);
        }
    }

    if (m_nMutexIndex != 0)
    {
        QString strLog = "before unlock-> " + strFuncName + ", m_nMutexIndex=" + QString::number(m_nMutexIndex);
        strLog += " | Mutex map: ";
        for (auto it = g_mutexCallCountMap.begin(); it != g_mutexCallCountMap.end(); ++it) {
            strLog += it.key() + ":" + QString::number(it.value()) + " ";
        }
        LOG_WARNING(strLog.toStdString());
    }
    _sourct_mutex.unlock();
}

bool DataSource::source_try_lock(QString strFuncName)
{
    // 尝试获取锁，如果失败立即返回false
    if (!_sourct_mutex.tryLock()) {
        return false;
    }

    // 成功获取锁，更新计数
    m_nMutexIndex++;

    // 记录函数调用次数（全局变量）
    if (!strFuncName.isEmpty()) {
        g_mutexCallCountMap[strFuncName]++;
    }

    // 检查是否有重入锁的问题
    if (m_nMutexIndex > 1 || m_nMutexIndex < 0) {
        QString strLog = "try_lock-> " + strFuncName + ", m_nMutexIndex=" + QString::number(m_nMutexIndex);
        strLog += " | Mutex map: ";
        for (auto it = g_mutexCallCountMap.begin(); it != g_mutexCallCountMap.end(); ++it) {
            strLog += it.key() + ":" + QString::number(it.value()) + " ";
        }
        LOG_WARNING(strLog.toStdString());
    }

    return true;
}

ImageProviderNest* DataSource::get_nest_img_provider()
{
    return CDraw::get_nest_img_provider();
}

ImageProviderTemplate* DataSource::get_vision_img_provider()
{
    return CDraw::get_vision_img_provider();
}

ImageProviderThumbnali* DataSource::get_thumbnali_img_provider()
{
    return CDraw::get_thumbnali_img_provider();
}
void DataSource::set_nest_img_provider(ImageProviderNest* pImageProviderNest)
{
    CDraw::set_nest_img_provider(pImageProviderNest);
}

void DataSource::set_vision_img_provider(ImageProviderTemplate* pImageProviderTemplate)
{
    CDraw::set_vision_img_provider(pImageProviderTemplate);
}

void DataSource::set_thumbnali_img_provider(ImageProviderThumbnali* pImageProviderThumbnali)
{
    CDraw::set_thumbnali_img_provider(pImageProviderThumbnali);
}

void DataSource::set_template_name(int nTemplateIndex, QString strTemplateName) {
    TemplateLibrary* pTemplateLibrary = CPiece::get_template_library();
    int nLen = pTemplateLibrary->m_TemplateList.count();
    for (int i = 0; i < nLen; i++) {
        int nCurIndex = pTemplateLibrary->m_TemplateList[i]->get_template_index();
        if (nTemplateIndex == nCurIndex) {
            pTemplateLibrary->m_TemplateList[i]->set_template_name(strTemplateName);
        }
    }
}

void DataSource::set_template_process(int nTemplateIndex, int nEnableProcess)
{
    TemplateLibrary* pTemplateLibrary = CPiece::get_template_library();
    int nLen = pTemplateLibrary->m_TemplateList.count();
    for (int i = 0; i < nLen; i++) {
        int nCurIndex = pTemplateLibrary->m_TemplateList[i]->get_template_index();
        if (nTemplateIndex == nCurIndex) {
            pTemplateLibrary->m_TemplateList[i]->set_template_process(nEnableProcess);
        }
    }
}
void DataSource::set_template_all_mirror(int nTemplateIndex, int nEnableMirror) {
    TemplateLibrary* pTemplateLibrary = CPiece::get_template_library();
    int nLen = pTemplateLibrary->m_TemplateList.count();
    for (int i = 0; i < nLen; i++) {
        int nCurIndex = pTemplateLibrary->m_TemplateList[i]->get_template_index();
        if (nTemplateIndex == nCurIndex) {
            pTemplateLibrary->m_TemplateList[i]->set_template_all_mirror(nEnableMirror);
        }
    }
}
void DataSource::set_template_shape(int nTemplateIndex, int nChangeShape) {
    TemplateLibrary* pTemplateLibrary = CPiece::get_template_library();
    int nLen = pTemplateLibrary->m_TemplateList.count();
    for (int i = 0; i < nLen; i++) {
        int nCurIndex = pTemplateLibrary->m_TemplateList[i]->get_template_index();
        if (nTemplateIndex == nCurIndex) {
            pTemplateLibrary->m_TemplateList[i]->set_template_shape(nChangeShape);
        }
    }
}
void DataSource::set_template_mirror(int nTemplateIndex, int nMustMirror) {
    TemplateLibrary* pTemplateLibrary = CPiece::get_template_library();
    int nLen = pTemplateLibrary->m_TemplateList.count();
    for (int i = 0; i < nLen; i++) {
        int nCurIndex = pTemplateLibrary->m_TemplateList[i]->get_template_index();
        if (nTemplateIndex == nCurIndex) {
            pTemplateLibrary->m_TemplateList[i]->set_template_mirror(nMustMirror);
        }
    }
}
void DataSource::set_template_lmt_angle(int nTemplateIndex, int nLimitAngle) {
    TemplateLibrary* pTemplateLibrary = CPiece::get_template_library();
    int nLen = pTemplateLibrary->m_TemplateList.count();
    for (int i = 0; i < nLen; i++) {
        int nCurIndex = pTemplateLibrary->m_TemplateList[i]->get_template_index();
        if (nTemplateIndex == nCurIndex) {
            pTemplateLibrary->m_TemplateList[i]->set_template_lmt_angle(nLimitAngle);
        }
    }
}
void DataSource::set_template_select_std(int nTemplateIndex, bool bSelect) {
    TemplateLibrary* pTemplateLibrary = CPiece::get_template_library();
    int nLen = pTemplateLibrary->m_TemplateList.count();
    for (int i = 0; i < nLen; i++) {
        int nCurIndex = pTemplateLibrary->m_TemplateList[i]->get_template_index();
        if (nTemplateIndex == nCurIndex) {
            pTemplateLibrary->m_TemplateList[i]->set_select_std(bSelect);
        }
    }
}
void DataSource::set_template_select_all() {
    TemplateLibrary* pTemplateLibrary = CPiece::get_template_library();
    int nLen = pTemplateLibrary->m_TemplateList.count();
    for (int i = 0; i < nLen; i++) {
        pTemplateLibrary->m_TemplateList[i]->set_select_std(true);
    }
}
void DataSource::set_template_select_null() {
    TemplateLibrary* pTemplateLibrary = CPiece::get_template_library();
    int nLen = pTemplateLibrary->m_TemplateList.count();
    for (int i = 0; i < nLen; i++) {
        pTemplateLibrary->m_TemplateList[i]->set_select_std(false);
    }
}
void DataSource::set_template_select_reverse() {
    TemplateLibrary* pTemplateLibrary = CPiece::get_template_library();
    int nLen = pTemplateLibrary->m_TemplateList.count();
    for (int i = 0; i < nLen; i++) {
        bool bSelect = pTemplateLibrary->m_TemplateList[i]->get_select_std();
        if (bSelect) {
            pTemplateLibrary->m_TemplateList[i]->set_select_std(false);
        }
        else {
            pTemplateLibrary->m_TemplateList[i]->set_select_std(true);
        }
    }
}
void DataSource::delete_select_template() {
    TemplateLibrary* pTemplateLibrary = CPiece::get_template_library();
    //更新缩略图数据
    ImageProviderTemplate* pImageTemplate = CDraw::get_vision_img_provider();

    int nLen = pTemplateLibrary->m_TemplateList.count();
    for (int i = 0; i < nLen; i++) {
        bool bSelect = pTemplateLibrary->m_TemplateList[i]->get_select_std();
        if (bSelect) {
            TemplateNode* pNode = pTemplateLibrary->m_TemplateList[i];
            pTemplateLibrary->m_TemplateList.removeAt(i);
            pImageTemplate->m_imgTemplateList.removeAt(i);
            i--;
            nLen--;
            delete pNode;
            pNode = nullptr;
        }
    }
}
void DataSource::delete_all_template() {
    TemplateLibrary* pTemplateLibrary = CPiece::get_template_library();
    ImageProviderTemplate* pImageTemplate = CDraw::get_vision_img_provider();

    pTemplateLibrary->releaseTemplateList();
    pImageTemplate->m_imgTemplateList.clear();
}

void DataSource::set_part_name(int nPartIndex, QString strPartName)
{
    PartsLibrary* pPartLibrary = CPiece::get_parts_library();
    int nLen = pPartLibrary->m_PartList.count();
    for (int i = 0; i < nLen; i++) {
        int nCurIndex = pPartLibrary->m_PartList[i]->get_part_index();
        if (nPartIndex == nCurIndex) {
            pPartLibrary->m_PartList[i]->set_part_name(strPartName);
        }
    }
}

void DataSource::set_part_total_num(int nPartIndex, int nNestTotalNum)
{
    PartsLibrary* pPartLibrary = CPiece::get_parts_library();
    int nLen = pPartLibrary->m_PartList.count();
    for (int i = 0; i < nLen; i++) {
        int nCurIndex = pPartLibrary->m_PartList[i]->get_part_index();
        if (nPartIndex == nCurIndex) {
            pPartLibrary->m_PartList[i]->set_nest_total_num(nNestTotalNum);
        }
    }
}

void DataSource::set_part_remain_num(int nPartIndex, int nNestRemainNum)
{
    PartsLibrary* pPartLibrary = CPiece::get_parts_library();
    int nLen = pPartLibrary->m_PartList.count();
    for (int i = 0; i < nLen; i++) {
        int nCurIndex = pPartLibrary->m_PartList[i]->get_part_index();
        if (nPartIndex == nCurIndex) {
            pPartLibrary->m_PartList[i]->set_nest_remain_num(nNestRemainNum);
        }
    }
}

void DataSource::set_part_select_std(int nPartIndex, bool bSelect)
{
    PartsLibrary* pPartLibrary = CPiece::get_parts_library();
    int nLen = pPartLibrary->m_PartList.count();
    for (int i = 0; i < nLen; i++) {
        int nCurIndex = pPartLibrary->m_PartList[i]->get_part_index();
        if (nPartIndex == nCurIndex) {
            pPartLibrary->m_PartList[i]->set_select_std(bSelect);
        }
    }
}

void DataSource::set_part_select_all()
{
    PartsLibrary* pPartLibrary = CPiece::get_parts_library();
    int nLen = pPartLibrary->m_PartList.count();
    for (int i = 0; i < nLen; i++) {
        pPartLibrary->m_PartList[i]->set_select_std(true);
    }
}

void DataSource::set_part_select_null()
{
    PartsLibrary* pPartLibrary = CPiece::get_parts_library();
    int nLen = pPartLibrary->m_PartList.count();
    for (int i = 0; i < nLen; i++) {
        pPartLibrary->m_PartList[i]->set_select_std(false);
    }
}

void DataSource::set_part_select_reverse()
{
    PartsLibrary* pPartLibrary = CPiece::get_parts_library();
    int nLen = pPartLibrary->m_PartList.count();
    for (int i = 0; i < nLen; i++) {
        bool bSelect = pPartLibrary->m_PartList[i]->get_select_std();
        if (bSelect) {
            pPartLibrary->m_PartList[i]->set_select_std(false);
        }
        else {
            pPartLibrary->m_PartList[i]->set_select_std(true);
        }
    }
}

/** 界面上操作删除选中的零件
 * @brief DataSource::delete_select_part
 */
void DataSource::delete_select_part()
{
    PartsLibrary* pPartLibrary = CPiece::get_parts_library();
    //更新缩略图数据
    ImageProviderNest* pImageNest = CDraw::get_nest_img_provider();

    int nLen = pPartLibrary->m_PartList.count();
    for (int i = 0; i < nLen; i++) {
        bool bSelect = pPartLibrary->m_PartList[i]->get_select_std();
        if (bSelect) {
            PartNode* pNode = pPartLibrary->m_PartList[i];
            pPartLibrary->m_PartList.removeAt(i);
            pImageNest->m_imgPartList.removeAt(i);
            i--;
            nLen--;
            delete pNode;
            pNode = nullptr;
        }
    }
}

void DataSource::delete_all_part()
{
    PartsLibrary* pPartLibrary = CPiece::get_parts_library();
    ImageProviderNest* pImageNest = CDraw::get_nest_img_provider();

    pPartLibrary->releaseList();
    pImageNest->m_imgPartList.clear();
}

void DataSource::set_board_name(int nBoardIndex, QString strBoardName)
{
    BoardLibrary* pBoardLibrary = CPiece::get_board_library();
    int nLen = pBoardLibrary->m_BoardList.count();
    for (int i = 0; i < nLen; i++) {
        int nCurIndex = pBoardLibrary->m_BoardList[i]->get_board_index();
        if (nBoardIndex == nCurIndex) {
            pBoardLibrary->m_BoardList[i]->set_board_name(strBoardName);
        }
    }
}

void DataSource::set_board_total_num(int nBoardIndex, int nNestTotalNum)
{
    BoardLibrary* pBoardLibrary = CPiece::get_board_library();
    int nLen = pBoardLibrary->m_BoardList.count();
    for (int i = 0; i < nLen; i++) {
        int nCurIndex = pBoardLibrary->m_BoardList[i]->get_board_index();
        if (nBoardIndex == nCurIndex) {
            pBoardLibrary->m_BoardList[i]->set_nest_total_num(nNestTotalNum);
        }
    }
}

void DataSource::set_board_remain_num(int nBoardIndex, int nNestRemainNum)
{
    BoardLibrary* pBoardLibrary = CPiece::get_board_library();
    int nLen = pBoardLibrary->m_BoardList.count();
    for (int i = 0; i < nLen; i++) {
        int nCurIndex = pBoardLibrary->m_BoardList[i]->get_board_index();
        if (nBoardIndex == nCurIndex) {
            pBoardLibrary->m_BoardList[i]->set_nest_remain_num(nNestRemainNum);
        }
    }
}

void DataSource::set_board_select_std(int nBoardIndex, bool bSelect)
{
    BoardLibrary* pBoardLibrary = CPiece::get_board_library();
    int nLen = pBoardLibrary->m_BoardList.count();
    for (int i = 0; i < nLen; i++) {
        int nCurIndex = pBoardLibrary->m_BoardList[i]->get_board_index();
        if (nBoardIndex == nCurIndex) {
            pBoardLibrary->m_BoardList[i]->set_select_std(bSelect);
        }
    }
}

void DataSource::set_board_select_all()
{
    BoardLibrary* pBoardLibrary = CPiece::get_board_library();
    int nLen = pBoardLibrary->m_BoardList.count();
    for (int i = 0; i < nLen; i++) {
        pBoardLibrary->m_BoardList[i]->set_select_std(true);
    }
}

void DataSource::set_board_select_null()
{
    BoardLibrary* pBoardLibrary = CPiece::get_board_library();
    int nLen = pBoardLibrary->m_BoardList.count();
    for (int i = 0; i < nLen; i++) {
        pBoardLibrary->m_BoardList[i]->set_select_std(false);
    }
}

void DataSource::set_board_select_reverse()
{
    BoardLibrary* pBoardLibrary = CPiece::get_board_library();
    int nLen = pBoardLibrary->m_BoardList.count();
    for (int i = 0; i < nLen; i++) {
        bool bSelect = pBoardLibrary->m_BoardList[i]->get_select_std();
        if (bSelect) {
            pBoardLibrary->m_BoardList[i]->set_select_std(false);
        }
        else {
            pBoardLibrary->m_BoardList[i]->set_select_std(true);
        }
    }
}

/** 界面上操作删除选中的零件
 * @brief DataSource::delete_select_part
 */
void DataSource::delete_select_board()
{
    BoardLibrary* pBoardLibrary = CPiece::get_board_library();
    //更新缩略图数据
    ImageProviderNest* pImageNest = CDraw::get_nest_img_provider();

    int nLen = pBoardLibrary->m_BoardList.count();
    for (int i = 0; i < nLen; i++) {
        bool bSelect = pBoardLibrary->m_BoardList[i]->get_select_std();
        if (bSelect) {
            BoardNode* pNode = pBoardLibrary->m_BoardList[i];
            pBoardLibrary->m_BoardList.removeAt(i);
            pImageNest->m_imgBoardList.removeAt(i);
            i--;
            nLen--;
            delete pNode;
            pNode = nullptr;
        }
    }
}

void DataSource::delete_all_board()
{
    BoardLibrary* pBoardLibrary = CPiece::get_board_library();
    ImageProviderNest* pImageNest = CDraw::get_nest_img_provider();

    pBoardLibrary->releaseList();
    pImageNest->m_imgBoardList.clear();
}

void DataSource::set_result_name(int nResultIndex, QString strResultName)
{
    NestResult* pResultLibrary = CPiece::get_nest_result();
    int nLen = pResultLibrary->m_NestResultList.count();
    for (int i = 0; i < nLen; i++) {
        int nCurIndex = pResultLibrary->m_NestResultList[i]->get_result_index();
        if (nResultIndex == nCurIndex) {
            pResultLibrary->m_NestResultList[i]->set_result_name(strResultName);
        }
    }
}

void DataSource::set_result_export_times(int nResultIndex, int nNestTotalNum)
{
    NestResult* pResultLibrary = CPiece::get_nest_result();
    int nLen = pResultLibrary->m_NestResultList.count();
    for (int i = 0; i < nLen; i++) {
        int nCurIndex = pResultLibrary->m_NestResultList[i]->get_result_index();
        if (nResultIndex == nCurIndex) {
            pResultLibrary->m_NestResultList[i]->set_export_times(nNestTotalNum);
        }
    }
}

void DataSource::set_result_select_std(int nResultIndex, bool bSelect)
{
    NestResult* pResultLibrary = CPiece::get_nest_result();
    int nLen = pResultLibrary->m_NestResultList.count();
    for (int i = 0; i < nLen; i++) {
        int nCurIndex = pResultLibrary->m_NestResultList[i]->get_result_index();
        if (nResultIndex == nCurIndex) {
            pResultLibrary->m_NestResultList[i]->set_select_std(bSelect);
        }
    }
}

void DataSource::set_result_select_all()
{
    NestResult* pResultLibrary = CPiece::get_nest_result();
    int nLen = pResultLibrary->m_NestResultList.count();
    for (int i = 0; i < nLen; i++) {
        pResultLibrary->m_NestResultList[i]->set_select_std(true);
    }
}

void DataSource::set_result_select_null()
{
    NestResult* pResultLibrary = CPiece::get_nest_result();
    int nLen = pResultLibrary->m_NestResultList.count();
    for (int i = 0; i < nLen; i++) {
        pResultLibrary->m_NestResultList[i]->set_select_std(false);
    }
}

void DataSource::set_result_select_reverse()
{
    NestResult* pResultLibrary = CPiece::get_nest_result();
    int nLen = pResultLibrary->m_NestResultList.count();
    for (int i = 0; i < nLen; i++) {
        bool bSelect = pResultLibrary->m_NestResultList[i]->get_select_std();
        if (bSelect) {
            pResultLibrary->m_NestResultList[i]->set_select_std(false);
        }
        else {
            pResultLibrary->m_NestResultList[i]->set_select_std(true);
        }
    }
}

/** 界面上操作删除选中的零件
 * @brief DataSource::delete_select_result
 */
void DataSource::delete_select_result()
{
    NestResult* pResultLibrary = CPiece::get_nest_result();
    //更新缩略图数据
    ImageProviderNest* pImageNest = CDraw::get_nest_img_provider();

    int nLen = pResultLibrary->m_NestResultList.count();
    for (int i = 0; i < nLen; i++) {
        bool bSelect = pResultLibrary->m_NestResultList[i]->get_select_std();
        if (bSelect) {
            NestResultNode* pNode = pResultLibrary->m_NestResultList[i];
            pResultLibrary->m_NestResultList.removeAt(i);
            pImageNest->m_imgResultList.removeAt(i);
            i--;
            nLen--;
            delete pNode;
            pNode = nullptr;
        }
    }
}

void DataSource::delete_all_result()
{
    NestResult* pResultLibrary = CPiece::get_nest_result();
    ImageProviderNest* pImageNest = CDraw::get_nest_img_provider();

    pResultLibrary->releaseList();
    pImageNest->m_imgResultList.clear();
}
