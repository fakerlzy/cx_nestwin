#ifndef ElementBase_H
#define ElementBase_H

#include <QPainter>
#include <QMouseEvent>
#include<QPainterPath>
#include <qmath.h>
#include <QList>

#include <optional>

#include "CommonHeader.h"
#include "LightDB/MxElementId.h"
#include "CLineEx.h"

#define USE_LIGHT_DB 1

#define DATA_UNIT  10000.0  //单位0.01um

#define ELEMENT_UNDEFINE	0xFF	    //未定义类型
#define ELEMENT_POLYLINE	0x00		//多段线
#define ELEMENT_GROUP	    0x01		//群组
#define ELEMENT_BLOCK	    0x02		//块
#define ELEMENT_SCAN	    0x03		//扫描线
#define ELEMENT_POINT	    0x04		//点
#define ELEMENT_DIB		    0x05		//位图
#define ELEMENT_ELLIPSE	    0x06		//椭圆
#define ELEMENT_CIRCLE      0x07		//整圆
#define ELEMENT_ARC         0x08		//圆弧
#define ELEMENT_SPLINE      0x09		//样条
#define ELEMENT_TEXT        0xa0        //文字

#define GLUE_NORMAL_POINT   0
#define GLUE_WORK_POINT   1

enum class MoveType
{
    MOVE = 0,
    ROTATE,
    SCALE
};

/*****************************************************************************
  QPoint inline functions
 *****************************************************************************/
class BASESTRUCT_EXPORT MPoint {
public:
    int xp = 0;
    int yp = 0;
    int zp = 0;
    int up = 0;
    int vp = 0;
    int wp = 0;
    int m_nRadius=0;//值为0表示此变量不启用，非0值表示数据由圆弧转化来的，运控使用时需要注意限制目标速度
    unsigned char m_cEnableEquidis = 1;
public:
    MPoint();
    MPoint(int xpos, int ypos);
    void WriteDataFile(QDataStream& dFile);
    void ReadDataFile(QDataStream& dFile);
    void SetEnableEquidis(unsigned char cEnableEquidis);
    unsigned char GetEnableEquidis();
    void SetRadius(int nRadius);
    int GetRadius();
    QPoint toPoint() const;
    bool isNull();

    int x() const;

    int y() const;

    void setX(int xpos);

    void setY(int ypos);

    int  manhattanLength();
    int& rx();

    int& ry();

    MPoint& operator+=(const MPoint& p)
    {
        xp += p.xp; yp += p.yp; return *this;
    }

    MPoint& operator-=(const MPoint& p)
    {
        xp -= p.xp; yp -= p.yp; return *this;
    }

    MPoint& operator*=(float factor)
    {
        xp = qRound(xp * factor); yp = qRound(yp * factor); return *this;
    }

    MPoint& operator*=(double factor)
    {
        xp = qRound(xp * factor); yp = qRound(yp * factor); return *this;
    }

    MPoint& operator*=(int factor)
    {
        xp = xp * factor; yp = yp * factor; return *this;
    }

    friend bool operator==(const MPoint& p1, const MPoint& p2)
    {
        return p1.xp == p2.xp && p1.yp == p2.yp;
    }

    friend bool operator!=(const MPoint& p1, const MPoint& p2)
    {
        return p1.xp != p2.xp || p1.yp != p2.yp;
    }

    friend MPoint operator+(const MPoint& p1, const MPoint& p2)
    {
        return MPoint(p1.xp + p2.xp, p1.yp + p2.yp);
    }

    friend MPoint operator-(const MPoint& p1, const MPoint& p2)
    {
        return MPoint(p1.xp - p2.xp, p1.yp - p2.yp);
    }

    friend MPoint operator*(const MPoint& p, float factor)
    {
        return MPoint(qRound(p.xp * factor), qRound(p.yp * factor));
    }

    friend  MPoint operator*(const MPoint& p, double factor)
    {
        return MPoint(qRound(p.xp * factor), qRound(p.yp * factor));
    }

    friend  MPoint operator*(const MPoint& p, int factor)
    {
        return MPoint(p.xp * factor, p.yp * factor);
    }

    friend  MPoint operator*(float factor, const MPoint& p)
    {
        return MPoint(qRound(p.xp * factor), qRound(p.yp * factor));
    }
    friend  MPoint operator*(double factor, const MPoint& p)
    {
        return MPoint(qRound(p.xp * factor), qRound(p.yp * factor));
    }

    friend  MPoint operator*(int factor, const MPoint& p)
    {
        return MPoint(p.xp * factor, p.yp * factor);
    }

    MPoint operator+(const MPoint& p)
    {
        return p;
    }

    MPoint operator-(const MPoint& p)
    {
        return MPoint(-p.xp, -p.yp);
    }

    MPoint& operator/=(qreal c)
    {
        xp = qRound(xp / c);
        yp = qRound(yp / c);
        return *this;
    }

    friend  MPoint operator/(const MPoint& p, qreal c)
    {
        return MPoint(qRound(p.xp / c), qRound(p.yp / c));
    }
};

class BASESTRUCT_EXPORT GluePoint
{
public:
    GluePoint(MPoint pt, int nPtType, int nptDir = 0, double dAngle = 0);
    GluePoint();
    ~GluePoint();
    void append_point(MPoint pt, int nPtType = GLUE_WORK_POINT);
    void set_point_value(int nIndex, MPoint pt, int nPtType = GLUE_WORK_POINT);
    MPoint get_point_value(int nIndex);
    int get_point_count();
    void remove_point_at(int nIndex);
    void TransMove(int offsetx, int offsety);
    void TransDrag(double ratiox, double ratioy, int x, int y);
    void TransRotate(int cx, int cy, double angle, bool ccw);
    void DrawGluePoint(QPainter* painter, CadPaintPara* pPara);
    void DrawSimulatePoint(QPainter* painter, CadPaintPara* pPara, unsigned char cTechType);
    void CheckRepeatPoint();
    static void SetCurPointIndex(int nCurPointIndex);
    static int GetCurPointIndex();
    static void ClearAppendPointIndex();
    static int GetAppendPointIndex();
    static void SetSimulateState(int nSimulate);
    static int GetSimulateState();
    static MPoint GetSimulatePoint(int nIndex);

public:
    int m_nPtType;//节点类型  0.普通运动节点  1.喷胶点  2.圆弧圆心
    int m_nPtDirect; //圆弧旋转方向， 为圆弧时使用，点为圆心
    double m_dAngle; //旋转轴 弧度变化量
    QList<int> m_PoinIdList;
private:
    QList<MPoint> m_PointList;
};

enum ELEMENT_TECHTYPE
{
    TECH_NONE = 0,
    TECH_MOVE,
    TECH_SLAGCLEAR,
    TECH_LEADIN,
    TECH_LEADOUT,
    TECH_MICRO,
    TECH_OVERCUT,
    TECH_UNDERCUT,
    TECH_COLDPOINT,
    TECH_GROOVE,
    TECH_SHAREEDGE,
    TECH_FLYCUT_ON,
    TECH_FLYCUT_OFF,
    TECH_RING_CUT,
    TECH_FAST_MOVE,//空走线
    TECH_COMPENSATE
};

class BASESTRUCT_EXPORT ElementBase
{
public:
    ElementBase();
    virtual ~ElementBase();

    // 数据结构
    virtual ElementBase* New() = 0;
    virtual void DeleteElement();
    virtual void ClearLeaderLine();
    virtual void WriteDataFile(QDataStream& dFile);
    virtual void ReadDataFile(QDataStream& dFile);

    // 图形绘制
    virtual void Draw(QPainter* painter, CadPaintPara* pPara) = 0;
    virtual void DrawTemplate(QPainter* painter, CadPaintPara* pPara) = 0;
    virtual void DrawFirstPoint(QPainter* painter) = 0;
    virtual void DrawNumber(QPainter* painter, QString str, CadPaintPara* pPara) = 0;
    virtual void DrawNumber_sort(QPainter* painter, QString str, CadPaintPara* pPara) = 0;
    virtual void DrawArrow(QPainter* painter, QColor color, CadPaintPara* pPara);

    void DrawBase(QPainter* painter, CadPaintPara* pPara);
    virtual void DrawSmallImage(QImage& tImage) = 0;

    //移动绘制，鼠标移动某个图元时，需要动态显示图元当前状态
    virtual void DrawMove(QPainter* painter, int offsetx, int offsety) = 0;
    //旋转绘制
    virtual void DrawRotate(QPainter* painter, int cx, int cy, double angle, bool ccw) = 0;
    //缩放绘制
    virtual void DrawDrag(QPainter* painter, double ratiox, double ratioy, int cx, int cy) = 0;

    virtual void DrawGluePoint(QPainter* painter, CadPaintPara* pPara) = 0;

    virtual void HighLightElement(bool bHighLight, int iNodexIndex, MPoint ptCatch);

    void SetCrdIndex(unsigned char cCrdIndex);
    virtual void SetProcessStd(int nIndex,unsigned char cProcessStd);

    //统计
    virtual CRectEx CalcRect(int nType = 0);
    virtual void SetDrawPen(QString strPen, short nLayer) = 0;

    //判断方框是否在曲线内部
    virtual bool IsIncludeRect(CRectEx& tRect) = 0;
    //判断是否再闭合曲线内
    virtual bool IsPtInCurve(MPoint point) = 0;
    virtual int IsPtOnCurve(MPoint point, MPoint& ppt) = 0;
    //随机取一个节点
    virtual MPoint GetRandPoint() = 0;

    //获取曲线长度
    virtual unsigned int GetLength() = 0;

    //变换(平移、旋转、缩放、镜向)
    virtual void TransMove(int offsetx, int offsety);
    virtual void TransDrag(double ratiox, double ratioy, int x, int y);
    virtual void TransRotate(int cx, int cy, double angle, bool ccw);
    virtual void TransDir();

    // 鼠标操作
    virtual int mousePressEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) { Q_UNUSED(event) return 0; }
    virtual int mouseMoveEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) { Q_UNUSED(event) return 0; }
    virtual int mouseReleaseEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) { Q_UNUSED(event) return 0; }
    virtual void hoverMoveEvent(QHoverEvent* event, MPoint ptLogic, QList<MPoint>& ptList) { Q_UNUSED(event) return; }
    virtual void wheelEvent(QWheelEvent* event, MPoint ptLogic) { Q_UNUSED(event) }

    // 计算操作
    virtual MPoint GetFirstPoint() const = 0;
    virtual MPoint GetLastPoint() const = 0;
    virtual void SetFirstPoint(MPoint pt) = 0;
    virtual void SetLastPoint(MPoint pt) = 0;
    virtual double GetCurveLen() const = 0;
    virtual int GetCurvePulLen(double dPul) const = 0;
    virtual void XMirror(int x) = 0;
    virtual void YMirror(int y) = 0;

    //复制
    virtual ElementBase* Clone(void) = 0;

    virtual int IsLineCrossCurve(CLineEx line/*, MPoint ptCross = MPoint(0,0)*/) = 0;

    virtual int CatchOnElement(CRectEx rt, QTransform screenTrans, MPoint* ptCross = nullptr) = 0;

    static QRect PointToRect(QPoint point, int width);
    //判断鼠标是否点击在节点上,2.图元内节点索引
    virtual bool IsRectSelDrawNode(CRectEx rcSel, int& nPtIndex) = 0;

    //获取所有节点
    virtual int GetAllPoint(QList<MPoint>& tPtList) = 0;
    virtual int GetCatchPoint(QList<MPoint>& tPtList);
    virtual int GetAllFeedPoint(QList<MPoint>& tPtList, QList<int>& tFlagList) = 0;//获取带改速度标记的节点
    virtual int GetAllFeedPoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList) = 0;//获取带改速度标记的节点

    virtual int GetAllGluePoint(QList<GluePoint>& tPtList) = 0;
    virtual int GetAllGluePoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList) = 0;//获取带改速度标记的节点
    virtual int GetAllGluePoint_2(QList<GluePoint>& tPtList) = 0;//标记喷胶点是否为圆弧上的点

    //鼠标经过时节点放大显示
    virtual void ShowEditPoint(int nWidth = 0) = 0;
    virtual void SelEditPoint() = 0;
    virtual void MoveEditPoint(int nPtIndex, MPoint ptNew) = 0;
    virtual void AddEditPoint(int nPtIndex) = 0;
    virtual void DeleteEditPoint(int nPtIndex) = 0;

    virtual MPoint GetPoint(int nPtIndex) = 0;
    virtual void AddPoint(MPoint pt) = 0;

    //节点编辑功能
    virtual int GetEditPoint(QList<MPoint>& tPtList) = 0;

    //修改起点
    virtual bool ModifyStartPoint(CRectEx& rcSel, MPoint logicPt) = 0;
    //打断曲线
    virtual int BreakLine(CRectEx& rcSel, MPoint logicPt) = 0;
    //设置坐标系参数
    virtual void SetPaintPara(CadPaintPara* pPara) = 0;
    //平滑功能
    virtual void ElementSmooth() = 0;
    virtual bool IsCurveEmpty() = 0;
    //判断曲线选向(-1:顺时针1:逆时针0:无法判断方向)
    virtual int GetCurveDir() = 0;

    virtual ElementBase* GetAvoidCurve(CLineEx tline, QString& strErr) = 0;

    //进行首尾长度调整
    virtual void length_adjust(QString type, int length) = 0;

    //用于统计图元数量
    virtual int GetTotalDrawNum() = 0;
    virtual int CalGluePt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList) = 0;
    virtual void ClearGluePt();

    virtual bool isRectValid() = 0;

    virtual int getDirty() const = 0;
    virtual void setDirty(bool dirty) = 0;

    virtual void SetSelected(bool bSel) = 0;
    void CloneBase(ElementBase* pBase);

    void resetRect();

    MPoint toMPoint(QPoint pt) {
        return MPoint(pt.x(), pt.y());
    }
    bool HasLeadEdges()
    {
        return m_leaderInList.size() > 0 || m_leaderOutList.size() > 0;
    }

    QList<ElementBase*> getLeadInElements()
    {
        QMutexLocker lock(&this->_mutex);
        return m_leaderInList;
    };

    void setLeadInElements(QList<ElementBase*>& leaderInList)
    {
        _mutex.lock();
        m_leaderInList = leaderInList;
        _mutex.unlock();
    };

    QList<ElementBase*> getLeadOutElements()
    {
        QMutexLocker lock(&this->_mutex);
        return m_leaderOutList;
    };

    void setLeadOutElements(QList<ElementBase*>& leaderOutList)
    {
        _mutex.lock();
        m_leaderOutList = leaderOutList;
        _mutex.unlock();
    };

    void appendLeadIn(ElementBase* pEdge)
    {
        _mutex.lock();
        m_leaderInList.append(pEdge);
        _mutex.unlock();
    };

    void appendLeadOut(ElementBase* pEdge)
    {
        _mutex.lock();
        m_leaderOutList.append(pEdge);
        _mutex.unlock();
    };

    void appendLeadIn(QList<ElementBase*> edges)
    {
        _mutex.lock();
        m_leaderInList.append(edges);
        _mutex.unlock();
    };

    void appendLeadOut(QList<ElementBase*> edges)
    {
        _mutex.lock();
        m_leaderOutList.append(edges);
        _mutex.unlock();
    };

    int getLeadInCount()
    {
        QMutexLocker lock(&this->_mutex);
        return m_leaderInList.count();
    }

    int getLeadOutCount()
    {
        QMutexLocker lock(&this->_mutex);
        return m_leaderOutList.count();
    }

    void cloneLeadIn(ElementBase* pEle);
    void cloneLeadOut(ElementBase* pEle);

<<<<<<< HEAD:Libs/Include/DataBasic/ElementBase.h

    static void reset_gcode_std_vec(int nGcodeLineNum,unsigned char cCrdNum);
    static void set_gcode_std_vec(int nLineIndex,int nCrdIndex,unsigned char cValue);

=======
>>>>>>> 625bf3e7c67fdd3c7130924fb0307d29207626e9:Libs/Include/BaseStruct/DataBasic/ElementBase.h
    static CadColor* get_cad_color();

    static void SetShowStart(unsigned char sShowStart);              //显示起点
    static void SetShowCurvePath(unsigned char sShowCurvePath);                //显示方向
    static void SetShowRect(unsigned char sShowRect);				//是否显示外框
    static void SetShowNoClose(unsigned char sShowNoClose);			//是否红色显示不闭合图形
    static void SetShowNode(unsigned char sShowNode);				//显示节点
    static void SetShowNum(unsigned char sShowNum);            //显示图形序号
    static void SetShowCurveNum(unsigned char sShowCurveNum);       //按图形显示序号
    static void SetShowPieceNum(unsigned char sShowPieceNum);       //显示零件、群组内部序号
    static void SetCurveNumIndex(unsigned int nCurveNumIndex);       //按图形显示序号
    static void SetPieceNumIndex(unsigned int nPieceNumIndex);       //显示零件、群组内部序号
    static void SetCurveNumIndex_sort(unsigned int nCurveNumIndex);       //按图形显示序号
    static void SetPieceNumIndex_sort(unsigned int nPieceNumIndex);       //显示零件、群组内部序号

    static void SetShowPiece(unsigned char sShowPiece);              //显示裁片外观
    static void SetShowEquidisPoint(unsigned char sShowEquidisPoint);          //显示喷胶点
    static void SetEnableEditPoint(unsigned char bEnableEditPoint);        //启用节点编辑
    static void SetKeyboardCtrl(unsigned char bKeyboardCtrl);        //记录键盘Ctrl是否按下 0.抬起 1.按下
    static void SetKeyboardShift(unsigned char bKeyboardShift);        //记录键盘Shift是否按下

    static void SetCurRunGluePointIndex(int nCurRunGluePointIndex);//当前已经运行完成的节点编号
    static void SetCalCompareIndex(int nCalCompareIndex);//绘制节点图形时对此变量进行递增，该节点所在的值小于m_nCurRunGluePointIndex则把节点变成实心
    static void SetCurRunLayerList(QList<int> tCurRunLayerList);
    static void SetOrigin(int nOrigin);//0.左上 1.右上 2.右下 3.左下
    static void SetSmallSize(double dSmallSize);//小图尺寸,单位毫米
    static void SetScale(double dScale);//记录默认CAD显示时的标刻值

    static unsigned int GetWriteVersion(); //数据结构发生变化时，为了避免读取旧的二进制文件出现内存冲突，每变化一次数据结构此变量值递增
    static unsigned int GetReadVersion(); //数据结构发生变化时，为了避免读取旧的二进制文件出现内存冲突，每变化一次数据结构此变量值递增

    static unsigned char GetShowStart();              //显示起点
    static unsigned char GetShowCurvePath();                //显示方向
    static unsigned char GetShowRect();				//是否显示外框
    static unsigned char GetShowNoClose();			//是否红色显示不闭合图形
    static unsigned char GetShowNode();				//显示节点
    static unsigned char GetShowNum();            //显示图形序号
    static unsigned char GetShowCurveNum();       //按图形显示序号
    static unsigned char GetShowPieceNum();       //显示零件、群组内部序号
    static int GetCurveNumIndex();       //按图形显示序号
    static int GetPieceNumIndex();       //显示零件、群组内部序号
    static int GetCurveNumIndex_sort();       //按图形显示序号
    static int GetPieceNumIndex_sort();       //显示零件、群组内部序号

    static unsigned char GetShowPiece();              //显示裁片外观
    static unsigned char GetShowEquidisPoint();          //显示喷胶点
    static unsigned char GetEnableEditPoint();        //启用节点编辑
    static unsigned char GetKeyboardCtrl();        //记录键盘Ctrl是否按下 0.抬起 1.按下
    static unsigned char GetKeyboardShift();        //记录键盘Shift是否按下

    static int GetCurRunGluePointIndex();//当前已经运行完成的节点编号
    static int GetCalCompareIndex();//绘制节点图形时对此变量进行递增，该节点所在的值小于m_nCurRunGluePointIndex则把节点变成实心
    static void GetCurRunLayerList(QList<int>& tCurRunLayerList);
    static int GetOrigin();//0.左上 1.右上 2.右下 3.左下
    static double GetSmallSize();//小图尺寸,单位毫米
    static double GetScale();//记录默认CAD显示时的标刻值

<<<<<<< HEAD:Libs/Include/DataBasic/ElementBase.h
    static void SetClrLeaderLine(QColor clrValue);
    static void SetClrMicro(QColor clrValue);
    static void SetClrOvercut(QColor clrValue);
    static void SetClrGapcut(QColor clrValue);
    static void SetClrUnCloseBorder(QColor clrValue);
    static void SetClrStartPoint(QColor clrValue);
    static void SetClrRingCut(QColor clrValue);
    static void SetClrFastMove(QColor clrValue);
    static void SetClrFlycutOff(QColor clrValue);
    static void SetClrTemporary(QColor clrValue);
    static void SetClrMeasureDist(QColor clrValue);
    static void SetClrMeasureCurve(QColor clrValue);
    static void SetClrCadBk(QColor clrValue);
    static void SetClrCadBkFram(QColor clrValue);
    static void SetClrRulerBkFram(QColor clrValue);
    static void SetClrCadGrid(QColor clrValue);
    static void SetClrRulerBk(QColor clrValue);
    static void SetClrRulerText(QColor clrValue);
    static void SetClrFinishProcess(QColor clrValue);
    static void SetClrSimulateProcess(QColor clrValue);
    static void SetClrGridCatch(QColor clrValue);
    static void SetClrDrawCatch(QColor clrValue);
    static void SetClrAxisLine(QColor clrValue);
    static void SetClrCadInfo(QColor clrValue);
    static void SetClrCadWorkFrame(QColor clrValue);

    static QColor GetClrLeaderLine();
    static QColor GetClrMicro();
    static QColor GetClrOvercut();
    static QColor GetClrGapcut();
    static QColor GetClrUnCloseBorder();
    static QColor GetClrStartPoint();
    static QColor GetClrRingCut();
    static QColor GetClrFastMove();
    static QColor GetClrFlycutOff();
    static QColor GetClrTemporary();
    static QColor GetClrMeasureDist();
    static QColor GetClrMeasureCurve();
    static QColor GetClrCadBk();
    static QColor GetClrCadBkFram();
    static QColor GetClrRulerBkFram();
    static QColor GetClrCadGrid();
    static QColor GetClrRulerBk();
    static QColor GetClrRulerText();
    static QColor GetClrFinishProcess();
    static QColor GetClrSimulateProcess();
    static QColor GetClrGridCatch();
    static QColor GetClrDrawCatch();
    static QColor GetClrAxisLine();
    static QColor GetClrCadInfo();
    static QColor GetClrCadWorkFrame();
=======
    static void SetClrLeaderLine(QColor clrValue);//引线颜色
    static void SetClrMicro(QColor clrValue);//微连线
    static void SetClrOvercut(QColor clrValue);//过切颜色
    static void SetClrGapcut(QColor clrValue);//缺口颜色
    static void SetClrUnCloseBorder(QColor clrValue);//未闭合加亮显示
    static void SetClrStartPoint(QColor clrValue);//未闭合加亮显示
    static void SetClrRingCut(QColor clrValue);//环切线
    static void SetClrFastMove(QColor clrValue);//空移线
    static void SetClrFlycutOff(QColor clrValue);//飞切关光线
    static void SetClrTemporary(QColor clrValue);//临时曲线颜色
    static void SetClrMeasureDist(QColor clrValue);//测量直线
    static void SetClrMeasureCurve(QColor clrValue);//测量曲线
    static void SetClrCadBk(QColor clrValue);//CAD背景色
    static void SetClrCadBkFram(QColor clrValue);//CAD工作区外围背景
    static void SetClrRulerBkFram(QColor clrValue);//CAD工作区外围背景
    static void SetClrCadGrid(QColor clrValue);//网格线颜色
    static void SetClrRulerBk(QColor clrValue);//刻度尺背景色
    static void SetClrRulerText(QColor clrValue);//刻度尺字体颜色
    static void SetClrFinishProcess(QColor clrValue);//完成加工曲线颜色
    static void SetClrSimulateProcess(QColor clrValue);//模拟加工过程曲线颜色
    static void SetClrGridCatch(QColor clrValue);//网格节点颜色
    static void SetClrDrawCatch(QColor clrValue);//图形节点颜色
    static void SetClrAxisLine(QColor clrValue);//极轴提示线颜色

    static QColor GetClrLeaderLine();//引线颜色
    static QColor GetClrMicro();//微连线
    static QColor GetClrOvercut();//过切颜色
    static QColor GetClrGapcut();//缺口颜色
    static QColor GetClrUnCloseBorder();//未闭合加亮显示
    static QColor GetClrStartPoint();//未闭合加亮显示
    static QColor GetClrRingCut();//环切线
    static QColor GetClrFastMove();//空移线
    static QColor GetClrFlycutOff();//飞切关光线
    static QColor GetClrTemporary();//临时曲线颜色
    static QColor GetClrMeasureDist();//测量直线
    static QColor GetClrMeasureCurve();//测量曲线
    static QColor GetClrCadBk();//CAD背景色
    static QColor GetClrCadBkFram();//CAD背景色
    static QColor GetClrRulerBkFram();//CAD背景色
    static QColor GetClrCadGrid();//网格线颜色
    static QColor GetClrRulerBk();//刻度尺背景色
    static QColor GetClrRulerText();//刻度尺字体颜色
    static QColor GetClrFinishProcess();//完成加工曲线颜色
    static QColor GetClrSimulateProcess();//模拟加工过程曲线颜色
    static QColor GetClrGridCatch();//网格节点颜色
    static QColor GetClrDrawCatch();//图形节点颜色
    static QColor GetClrAxisLine();//极轴提示线颜色
>>>>>>> 625bf3e7c67fdd3c7130924fb0307d29207626e9:Libs/Include/BaseStruct/DataBasic/ElementBase.h

    //    bool m_bIsClose;//记录是否是闭合曲线

    bool m_bFinished = false;     //鼠标操作结束的标志量
    bool m_bCurveNode = false;
    bool m_bDirty = false;
    bool m_bSelected = false;
    unsigned char m_ElementType = ELEMENT_POLYLINE;			//图元类型
    unsigned char m_cLaserHead = 0;//记录当前线条是开激光或者关激光  0.关激光 1.开激光
    unsigned char m_cLaserOpen = 0;//记录当前线条是开激光或者关激光  0.关激光 大于0表达开激光，1~255数值可以表达开激光功率比例值
    unsigned char m_cEmptyMove = 0;
    unsigned char m_cCrdIndex = 0;
    unsigned char m_cProcessStd[2] = {0};
    unsigned char m_cCurMouseHoverWidth = 0;
    unsigned char m_cTechType = TECH_NONE;//单段线的工艺类型
    //绘图变量
    short m_cDrawStep = -1;
    short m_nLayer = 6;
    QColor m_crColor;              //曲线颜色

    std::optional<CRectEx> m_elementRect;
    MPoint m_ptMouseCurveNode;

    bool m_bHighLight = false;
    bool m_bMeasure = false;
    int m_iCatchIndex = -1;
    MPoint m_ptCatch;

    QPainter* m_Painter;
    CadPaintPara* paint_para = nullptr;   //绘制参数
    QString m_drawtype;

    QVector<GluePoint> m_ComparePoint;

    //节点编辑
    QList<int> m_listHoverPtIndex;//记录被鼠标经过节点的索引
    QList<int> m_listPressPtIndex;//记录被鼠标点击节点的索引
    int m_nStartPosId;
    int m_nEndPosId;
    int m_nCalcRectWithoutTech = 0;//记录当前计算边框是否不带工艺数据
    unsigned int m_nPointStartIndex=0;//以点为单位记录曲线起点的编号（相对于真个CAD所有点）
    unsigned int m_nPointEndIndex = 0;

#if USE_LIGHT_DB
    MxElementId getId();
    void setId(const MxElementId& id);
#endif

protected:
    //引线单独设置数据结构在此处，主要是实现让单个Curve就能表达微连加引线的情况
    QList<ElementBase*> m_leaderInList;//存放引线
    QList<ElementBase*> m_leaderOutList;//存放引线

protected:
    mutable QMutex _mutex;

#if USE_LIGHT_DB
    MxElementId m_id;
#endif
};

#endif // ElementBase_H
