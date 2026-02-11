#ifndef DRAW_H
#define DRAW_H

#include "qlist.h"

#include <QPainter>

#include "FiberLaserTech.h"
#include "BaseStruct_global.h"
#include "ImageProvider.h"

#define DRAWTYPE_ELLIPSE	0x00		//椭圆
#define DRAWTYPE_CIRCLE     0x01		//整圆
#define DRAWTYPE_POINT      0x02		//点
#define DRAWTYPE_CURVE      0x03		//曲线
#define DRAWTYPE_GROUP      0x04		//群组
#define DRAWTYPE_PIECE      0x05		//块、裁片
#define DRAWTYPE_TEXT		0x06		//字体
#define DRAWTYPE_SCAN       0x07		//扫描线
#define DRAWTYPE_DIB		0x08		//位图
#define DRAWTYPE_LAYER		0x09		//图层

//CAD模块工作状态标志
#define VIEWTYPE_SEL            0			//选择模式
#define VIEWTYPE_DRAW           1			//绘图模式
#define VIEWTYPE_VIEW           2			//拖动画布模式
#define VIEWTYPE_PTEDIT         3			//节点编辑
#define VIEWTYPE_VISION         4           //视觉模板操作模式
#define VIEWTYPE_ORDER          5			//手动排序
#define VIEWTYPE_DRAWCUTIN      6			//手动引线
#define VIEWTYPE_MODIFYCUTIN	7           //修改引线

#define VIEWTYPE_DRAW_POLYLINE  0
#define VIEWTYPE_DRAW_SPLINE    1
#define VIEWTYPE_DRAW_RECT      2
#define VIEWTYPE_DRAW_SQUARE    3
#define VIEWTYPE_DRAW_ELLIPSE   4
#define VIEWTYPE_DRAW_CIRCLE    5
#define VIEWTYPE_DRAW_ARC       6
#define VIEWTYPE_DRAW_POINT     7
#define VIEWTYPE_DRAW_LINE      8

#define SIGN(val)	(val < 0 ? -1 : (val > 0 ? 1 : 0))

//=========================================================================//
//记录输入设备的相关状态												   //
//=========================================================================//
typedef struct SKeyStatus
{
    //记录鼠标按键状态
    bool	bLButtonDown;		//左键是否按下
    unsigned int	nLButtonTimes;		//左键点击次数(用于图元绘制用)
    bool	bRButtonDown;		//右键是否按下
    bool	bMouseMove;			//鼠标移动
    bool	bMButtonDown;		//中键是否按下

    //控制键状态
    unsigned int nFlags;				//按键状态

    bool bLeftDown;				//上下左右键是否按下
    bool bRightDown;
    bool bDownDown;
    bool bUpDown;

    //鼠标操作时，记录相关点位置
    QPoint m_FirstPoint;
    QPoint m_SecondPoint;
    QPoint m_PrePoint;
    QPoint m_mouseMovePt;
    SKeyStatus()
    {
        bLButtonDown = false;
        bRButtonDown = false;
        nLButtonTimes = 0;
        bMouseMove = false;
        nFlags = 0;
        bLeftDown = false;
        bRightDown = false;
        bDownDown = false;
        bUpDown = false;

        bMButtonDown = false;

        InitSetMousePoint(QPoint(0, 0));
    }

    void InitSetMousePoint(QPoint point)
    {
        m_FirstPoint = point;
        m_SecondPoint = point;
        m_PrePoint = point;
        m_mouseMovePt = point;
        nFlags = 0;
    }
} SKeyStatus;

enum GroupType
{
    GT_NONE,
    GT_COEDGE,
    GT_BRIDGE,
    GT_FLYCUT,
    GT_COMPENSATE,
    GT_SMOOTH_CORNER,
    GT_OVER_UNDER_CUT,
};

class BASESTRUCT_EXPORT CDraw
{
public:
    CDraw();
    virtual ~CDraw();
    virtual void clear() = 0;

    // 数据结构
    virtual CDraw* New() = 0;
    virtual void WriteDataFile(QDataStream& dFile);
    virtual void ReadDataFile(QDataStream& dFile);
    static QRect PointToRect(QPoint& point, int width);

    //virtual void SaveDxfFile(vector<CADDocument::CurveObject>&pointSet)=0;
    // 图形绘制
    virtual void Draw(QPainter* painter, CadPaintPara* pPara) = 0;
    virtual void DrawTemplate(QPainter* painter, CadPaintPara* pPara) = 0;
    //移动绘制
    virtual void DrawMove(QPainter* painter, int offsetx, int offsety) = 0;
    //旋转绘制
    virtual void DrawRotate(QPainter* painter, int cx, int cy, double angle, bool ccw) = 0;
    //缩放绘制
    virtual void DrawDrag(QPainter* painter, double ratiox, double ratioy, int cx, int cy) = 0;

    virtual void DrawGluePoint(QPainter* painter, CadPaintPara* pPara) = 0;
    virtual void DrawEquidisPoint(QPainter* painter, CadPaintPara* pPara) = 0;
    //统计
    virtual void GetLayerArr(int* nLayerArr) = 0;
    virtual CRectEx CalcRect(int nType = 0) = 0;
    virtual void SetDrawPen(QString strPen, short nLayer) = 0;
    virtual void SetMouseOver(bool bIsMouseOver) = 0;
    virtual void SetTechName(QString strTechName) = 0;
    //判断方框是否在曲线内部
    virtual bool IsIncludeRect(CRectEx& tRect) = 0;
    virtual bool IsPtInCurve(QPoint point) = 0;
    virtual int IsPtOnCurve(QPoint point, MPoint& ppt) = 0;
    //判断参数指针指向的图元是否被包含在当前图元内
    virtual int IsCurveInCurve(CDraw* pDraw) = 0;
    //随机取一个节点
    virtual QPoint GetRandPoint() = 0;
    //参数2.图形内图元索引，3.图元内节点索引
    virtual bool IsRectSelDrawNode(CRectEx rcSel, CDraw* pDraw, QList<int>& listEleIndex) = 0;

    //获取曲线长度
    virtual unsigned int GetLength() = 0;
    virtual unsigned int GetLengthFastMove() = 0;

    //变换(平移、旋转、缩放、镜向)
    virtual void TransMove(int offsetx, int offsety) = 0;
    virtual void TransDrag(double ratiox, double ratioy, int x, int y) = 0;
    virtual void TransRotate(int cx, int cy, double angle, bool ccw) = 0;
    virtual void TransDir() = 0;
    // 鼠标操作
    virtual int mousePressEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) = 0;
    virtual int mouseMoveEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) = 0;
    virtual int mouseReleaseEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) = 0;

    virtual void DrawSmallImage(QImage& tImage) = 0;
    virtual void SetSelected(bool bSel) = 0;
    virtual void SetVisible(bool bVisible) = 0;
    //此函数用于显示各个图元使用的颜色，用于打开图层参数时弹出对应的图层编号
    virtual void SetLayer(QVector<bool>& tHaveLayer, QVector<QString>& strColor) = 0;
    virtual MPoint GetFirstPoint() = 0;
    virtual MPoint GetLastPoint() = 0;

    virtual int GetAllPoint(QList<MPoint>& tPtList) = 0;
    virtual int GetCatchPoint(QList<MPoint>& tPtList) = 0;

    virtual void DrawNumber(QPainter* painter, CadPaintPara* pPara, QString str) = 0;
    virtual void DrawNumber_sort(QPainter* painter, CadPaintPara* pPara, QString str) = 0;

    virtual void XMirror(int x) = 0;
    virtual void YMirror(int y) = 0;
    virtual void XMirrorLayer(int x,unsigned char cLayer) = 0;
    virtual void YMirrorLayer(int y,unsigned char cLayer) = 0;

    //复制
    virtual CDraw* Clone(int* pNum = nullptr) = 0;

    //修改起点
    virtual bool ModifyStartPoint(CRectEx& rcSel, QPoint logicPt) = 0;
    //打断曲线
    virtual bool BreakLine(CRectEx& rcSel, QPoint logicPt) = 0;
    //曲线打断后会出现多条线段，执行此函数用于把打断的各个线段独立成曲线
    virtual int UnpackCurve(CDraw** ppCurve) = 0;
    //设置坐标系参数
    virtual void SetPaintPara(CadPaintPara* pPara) = 0;

    //判断曲线是否闭合，并且把结果设置到状态变量
    virtual bool IsClosed(double dErr = 0.01) = 0;
    virtual void CloseDraw(double dErr = 0.01) = 0;
    //判断曲线是否为空
    virtual bool IsCurveEmpty() = 0;
    //删除标记需要删除的图元
    virtual void ClearFlagDelete() = 0;

    virtual void SelDrawPen(int nLayer, QList<CDraw*>& tSelList) = 0;

    //平滑功能
    virtual void CurveSmooth() = 0;
    //创建空走路径
    virtual void CreateFastMoveCurve(MPoint ptLast, QList<CDraw*>& tAvoidanceList, QString& strErr, int nType = 0) = 0;

    //用于统计图元数量
    virtual int GetTotalDrawNum() = 0;
    //用于统计路径长度
    virtual int GetTotalDrawLenght() = 0;
    //设置填充功能
    virtual void SetFill(int nFillCurve) = 0;
    virtual int GetFill() = 0;

    virtual int CalGluePt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList, unsigned char cEnableProcess = 0) = 0;
    virtual void ClearGluePt() = 0;
    virtual int CalEquidisPt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList, unsigned char cEnableProcess = 0) = 0;
    virtual void ClearEquidisPt() = 0;


    virtual void CreatProcessData(unsigned char cType) = 0;
    virtual void ClearProcessData() = 0;

    virtual void HighLightElement(int iElementIndex, int iNodexIndex, QPoint ptCatch) = 0;
    bool isSelected();
    virtual void SetCrdIndex(unsigned char cCrdIndex) = 0;
    virtual void SetProcessStd(int nIndex, unsigned char cProcessStd) = 0;
    //##############引线功能################
    virtual void ClearLeaderLine() = 0;
    virtual bool HasLeadEdges() = 0;

    //0.关闭引线 1.开启引线
    virtual void OperatorLearderLine(int nType) = 0;
    virtual void SetParaLearderLine(FiberLaserTech tLaserTech) = 0;

    /************************** 工艺参数设置 *******************************/
    virtual void setShortBitValue(QString strValueName, char __bit, char __val) = 0;
    virtual void setCharBitValue(QString strValueName, char __bit, char __val) = 0;
    /**
     * @brief setShortValue
     * @param __src 将要被修改的数据
     * @param value 新数据
     * @param nType 0.直接赋值 1.或运算  2.与运算  3.异或运算
     */
    virtual void setShortValue(QString strValueName, unsigned short value, int nType) = 0;
    virtual void setCharValue(QString strValueName, unsigned char value, int nType) = 0;
    virtual void setFloatValue(QString strValueName, float value, int nType) = 0;
    virtual void setIntValue(QString strValueName, int value, int nType) = 0;

    //图形加工轨迹显示功能
    virtual unsigned int setPointStartIndex(unsigned int nPointStartIndex)=0;
    virtual unsigned int getPointStartIndex()=0;
    virtual unsigned int getPointEndIndex()=0;
    static void setPointCurrentIndex(unsigned int nPointCurrentIndex,int nCrdIndex);
    static void setCurrentCrdPosition(int *pCurrentPos,int nAxisNum,int nCrdIndex);
    static void setSystemProcessStd(int nSystemProcessStd);
    static int getSystemProcessStd();

    static unsigned char GetOrigin();//0.左上 1.右上 2.右下 3.左下
    static unsigned char GetShowJumpPath();
    static unsigned char GetEnableAvoidLine();
    static unsigned char GetAvoidLayer();
    static void SetOrigin(unsigned char cOrigin);//0.左上 1.右上 2.右下 3.左下
    static void SetShowJumpPath(unsigned char cShowJumpPath);
    static void SetEnableAvoidLine(unsigned char cEnableAvoidLine);
    static void SetAvoidLayer(unsigned char cAvoidLayer);

    static unsigned int GetWriteVersion(); //数据结构发生变化时，为了避免读取旧的二进制文件出现内存冲突，每变化一次数据结构此变量值递增
    static unsigned int GetReadVersion(); //数据结构发生变化时，为了避免读取旧的二进制文件出现内存冲突，每变化一次数据结构此变量值递增

    static QColor GetCadColor(int nIndex);
    static void SetCadColor(QColor clrValue, int nIndex);

    static ImageProviderNest* get_nest_img_provider();
    static ImageProviderTemplate* get_vision_img_provider();
    static ImageProviderThumbnali* get_thumbnali_img_provider();
    static void set_nest_img_provider(ImageProviderNest* pImageProviderNest);
    static void set_vision_img_provider(ImageProviderTemplate* pImageProviderTemplate);
    static void set_thumbnali_img_provider(ImageProviderThumbnali* pImageProviderThumbnali);

    unsigned char getDrawType() const
    {
        return m_cDrawType;
    }

    void setDrawType(unsigned char drawType)
    {
        m_cDrawType = drawType;
    }

    unsigned char getLayer() const
    {
        return m_cLayer;
    }

    void setLayer(unsigned char layer)
    {
        m_cLayer = layer;
    }

    QColor getColor() const
    {
        return m_crColor;
    }

    void setColor(QColor color)
    {
        m_crColor = color;
    }

    FiberLaserTech getFiberLaserTech() const
    {
        return m_FiberLaserTech;
    }

    void setFiberLaserTech(FiberLaserTech tech)
    {
        m_FiberLaserTech = tech;
    }

#if USE_LIGHT_DB
    MxElementId getId();
    void setId(const MxElementId& id);
#endif

protected:
#if USE_LIGHT_DB
    MxElementId m_id;
#endif

protected:
    bool        m_bSelected;				//是否选中
public:
    bool        m_bVisible = true;
    bool        m_bFinished;               //鼠标操作结束的标志量
    bool        m_bClosed;             //记录是否是闭合曲线
    bool        m_bTemplate;          //标记是否是裁片外框
    bool        m_bNeedToBeDeleted;       //做CAD算法处理之后标记当前图元需要算法结束后被删除
    bool        m_bMouseOver;         //标记鼠标是否经过
    bool        m_bCurveNode;//绘图时捕捉节点功能
    bool        m_bNoNeedPart;
    unsigned char         m_cTechIndex;//与m_strTechName对应  0.切割 1.雕刻
    unsigned char m_nBeContain;//被包含次数
    unsigned char m_cCrdIndex = 0;//图形所在的坐标系编号
    unsigned char m_cProcessStd[2] = { 0 };//标记图形加工状态

    int         m_nSortIndex;           //图元编号
    int         m_nHeadGridIndex = -1;        //曲线起点 所在的网格编号，此变量是排序时临时使用
    int         m_nEndGridIndex = -1;        //曲线终点 所在的网格编号，此变量是排序时临时使用
    CRectEx     m_DrawRect;				//图元外接矩形边框
    QImage      m_DrawImage;            //缩略图 60*60像素
    QString     m_strTechName;          //记录当前图元工艺类型
    QString     m_strSortIndex;
    //临时变量
    //绘图时捕捉节点功能
    QList<MPoint> m_ptMouseCurveNode;
    //节点编辑
    QList<int> m_listEleIndex;//记录被铺捉到节点的图形在list的索引

protected:
    unsigned char         m_cDrawType;			//图元类型
    unsigned char         m_cLayer;				//图层序号
    QColor      m_crColor;              //曲线颜色
    FiberLaserTech m_FiberLaserTech;//记录光纤激光工艺

    unsigned int m_nPointStartIndex = 0;//以点为单位记录曲线起点的编号（相对于整个CAD所有点）
    unsigned int m_nPointEndIndex = 0;

};

#endif // DRAW_H
