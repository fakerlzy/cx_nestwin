#include "DataBasic/CDraw.h"
#include "DataBasic/global.h"
#include "enhanced_logging.h"

CDraw::CDraw() {
    m_bFinished = false;               //鼠标操作结束的标志量
    m_bSelected = false;				//是否选中
    m_cDrawType = 0;			//图元类型
    m_cLayer = 0;				//图层序号
    m_crColor = "#000000";              //曲线颜色
    m_bTemplate = false;
    m_bNeedToBeDeleted = false;
    m_strTechName = "";
    m_nSortIndex = 0;
}

CDraw::~CDraw() {
    // 清空图元里面基础数据类型的数据

    // 清空其它类里面的数据
}

void CDraw::WriteDataFile(QDataStream& dFile)
{
    unsigned int nVersion = g_nWriteVersion;

    dFile << nVersion;

    m_FiberLaserTech.WriteDataFile(dFile);
    m_DrawRect.WriteDataFile(dFile);//图元外接矩形边框

    if (g_nWriteVersion >= 1) {
        dFile << m_bFinished;               //鼠标操作结束的标志量
        dFile << m_bSelected;				//是否选中
        dFile << m_cDrawType;			//图元类型
        dFile << m_cLayer;				//图层序号
        dFile << m_crColor;              //曲线颜色
        dFile << m_nSortIndex;           //图元编号
        dFile << m_bClosed;             //记录是否是闭合曲线
        dFile << m_bTemplate;          //标记是否是裁判外框
        dFile << m_bMouseOver;         //标记鼠标是否经过
        dFile << m_DrawImage;
        //dFile << m_strTechName;
        dFile << m_cTechIndex;
    }
}
void CDraw::ReadDataFile(QDataStream& dFile)
{
    unsigned int nVersion = 0;
    dFile >> nVersion;
    g_nReadVersion = nVersion;

    m_FiberLaserTech.ReadDataFile(dFile);
    m_DrawRect.ReadDataFile(dFile);				//图元外接矩形边框

    if (g_nReadVersion >= 1) {
        dFile >> m_bFinished;               //鼠标操作结束的标志量
        dFile >> m_bSelected;				//是否选中
        dFile >> m_cDrawType;			//图元类型
        dFile >> m_cLayer;				//图层序号
        dFile >> m_crColor;              //曲线颜色
        dFile >> m_nSortIndex;           //图元编号
        dFile >> m_bClosed;             //记录是否是闭合曲线
        dFile >> m_bTemplate;          //标记是否是裁判外框
        dFile >> m_bMouseOver;         //标记鼠标是否经过
        dFile >> m_DrawImage;
        //dFile >> m_strTechName;
        dFile >> m_cTechIndex;
        m_bSelected = false;
    }
}
QRect CDraw::PointToRect(QPoint& point, int width) {
    return QRect(QPoint(point.x() - width, point.y() - width), QPoint(point.x() + width, point.y() + width));
}

bool CDraw::isSelected()
{
    return m_bSelected;
}


/** 设置当前正在运行的段号
 * @brief CDraw::setPointCurrentIndex
 * @param nPointCurrentIndex 当前段号
 */
void CDraw::setPointCurrentIndex(unsigned int nPointCurrentIndex, int nCrdIndex)
{
    g_nPointCurrentIndex[nCrdIndex] = nPointCurrentIndex;
}
/** 设置当前控制器实时坐标
 * @brief CDraw::setCurrentCrdPosition
 * @param pCurrentPos 坐标值存储缓冲区，单位脉冲
 * @param nAxisNum 坐标轴数量
 */
void CDraw::setCurrentCrdPosition(int *pCurrentPos, int nAxisNum,int nCrdIndex)
{
    if (!pCurrentPos) {
        LOG_ERROR("pCurrentPos is null");
        return;
    }
    
    if(nAxisNum>10){
        LOG_WARNING("nAxisNum > 10, clamping to 10");
        nAxisNum = 10;
    }
    if(nAxisNum<0){
        LOG_WARNING("nAxisNum < 0, setting to 0");
        nAxisNum = 0;
    }
    for(int i=0;i<nAxisNum;i++){
        g_nCurrentPos[nCrdIndex][i] = pCurrentPos[i];
    }
}

void CDraw::setSystemProcessStd(int nSystemProcessStd)
{
    g_nSystemProcessStd = nSystemProcessStd;
}

int CDraw::getSystemProcessStd()
{
    return g_nSystemProcessStd;
}

unsigned char CDraw::GetOrigin()//0.左上 1.右上 2.右下 3.左下
{
    return g_cOrigin;
}
unsigned char CDraw::GetShowJumpPath()
{
    return g_cShowJumpPath;
}
unsigned char CDraw::GetEnableAvoidLine()
{
    return g_cEnableAvoidLine;
}
unsigned char CDraw::GetAvoidLayer()
{
    return g_cAvoidLayer;
}
void CDraw::SetOrigin(unsigned char cOrigin)//0.左上 1.右上 2.右下 3.左下
{
    g_cOrigin = cOrigin;
}
void CDraw::SetShowJumpPath(unsigned char cShowJumpPath)
{
    g_cShowJumpPath = cShowJumpPath;
}
void CDraw::SetEnableAvoidLine(unsigned char cEnableAvoidLine)
{
    g_cEnableAvoidLine = cEnableAvoidLine;
}
void CDraw::SetAvoidLayer(unsigned char cAvoidLayer)
{
    g_cAvoidLayer = cAvoidLayer;
}

unsigned int CDraw::GetWriteVersion() //数据结构发生变化时，为了避免读取旧的二进制文件出现内存冲突，每变化一次数据结构此变量值递增
{
    return g_nWriteVersion;
}
unsigned int CDraw::GetReadVersion() //数据结构发生变化时，为了避免读取旧的二进制文件出现内存冲突，每变化一次数据结构此变量值递增
{
    return g_nReadVersion;
}

QColor CDraw::GetCadColor(int nIndex)
{
    return g_CadColor.GetCadColor(nIndex);
}

void CDraw::SetCadColor(QColor clrValue, int nIndex)
{
    g_CadColor.SetCadColor(clrValue, nIndex);
}

ImageProviderNest* CDraw::get_nest_img_provider()
{
    return (g_pImageNest);
}

ImageProviderTemplate* CDraw::get_vision_img_provider()
{
    return (g_pImageVision);
}

ImageProviderThumbnali *CDraw::get_thumbnali_img_provider()
{
    return g_pImageThumbnali;
}

void CDraw::set_nest_img_provider(ImageProviderNest* pImageProviderNest)
{
    g_pImageNest = pImageProviderNest;
}

void CDraw::set_vision_img_provider(ImageProviderTemplate* pImageProviderTemplate)
{
    g_pImageVision = pImageProviderTemplate;
}

void CDraw::set_thumbnali_img_provider(ImageProviderThumbnali *pImageProviderThumbnali)
{
    g_pImageThumbnali = pImageProviderThumbnali;
}

#if USE_LIGHT_DB
MxElementId CDraw::getId()
{
    return m_id;
}

void CDraw::setId(const MxElementId& id)
{
    m_id = id;
}
#endif
