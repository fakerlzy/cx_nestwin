#ifndef GURVE_H
#define GURVE_H

#include "CDraw.h"
#include "CPiece.h"

class BASESTRUCT_EXPORT UniqueID
{
protected:
    static std::int64_t nextID;
public:
    std::int64_t id;
    UniqueID();
    UniqueID(const UniqueID& orig);
    UniqueID& operator=(const UniqueID& orig);
};

class BASESTRUCT_EXPORT Curve : public CDraw
{
public:
    Curve();
    virtual ~Curve();

    // 数据结构
    virtual Curve* New() { return new Curve(); }
    void WriteDataFile(QDataStream& dFile);
    void ReadDataFile(QDataStream& dFile);
    //void SaveDxfFile(vector<CADDocument::CurveObject>&pointSet);
    template<typename ELE_T> ELE_T* create_element(int nElementType)
    {   //在总的数据结构里面，追加创建一个基础的数据
        ELE_T* ele = new ELE_T();
        ele->m_ElementType = nElementType;
        append(ele);
        return ele;
    }

    // 图形绘制
    void Draw(QPainter* painter, CadPaintPara* pPara);
    void DrawTemplate(QPainter* painter, CadPaintPara* pPara);
    //移动绘制
    void DrawMove(QPainter* painter, int offsetx, int offsety);
    //旋转绘制
    void DrawRotate(QPainter* painter, int cx, int cy, double angle, bool ccw);
    //缩放绘制
    void DrawDrag(QPainter* painter, double ratiox, double ratioy, int cx, int cy);
    void DrawGluePoint(QPainter* painter, CadPaintPara* pPara);
    void DrawEquidisPoint(QPainter* painter, CadPaintPara* pPara);

    //统计
    void GetLayerArr(int* nLayerArr);
    CRectEx CalcRect(int nType = 0);
    void SetDrawPen(QString strPen, short nLayer);
    void SetMouseOver(bool bIsMouseOver);
    //判断方框是否在曲线内部
    bool IsIncludeRect(CRectEx& tRect);
    bool IsPtInCurve(QPoint point);
    int IsPtOnCurve(QPoint point, MPoint& ppt);

    //判断参数指针指向的图元是否被包含在当前图元内
    int IsCurveInCurve(CDraw* pDraw);
    //随机取一个节点
    QPoint GetRandPoint();

    //判断鼠标是否有在节点上 参数2.图形内图元索引，3.图元内节点索引
    bool IsRectSelDrawNode(CRectEx rcSel, CDraw* pDraw, QList<int>& listEleIndex);
    void DeleteSelCurvePoint();
    //获取曲线长度
    unsigned int GetLength();
    unsigned int GetLengthFastMove();

    //变换(平移、旋转、缩放、镜向)
    void TransMove(int offsetx, int offsety);
    void TransDrag(double ratiox, double ratioy, int x, int y);
    void TransRotate(int cx, int cy, double angle, bool ccw);
    void TransDir();//反向

    // 鼠标操作
    virtual int mousePressEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList);
    virtual int mouseMoveEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList);
    virtual int mouseReleaseEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList);

    void SetSelected(bool bSel);
    void SetVisible(bool bVisible);
    //此函数用于显示各个图元使用的颜色，用于打开图层参数时弹出对应的图层编号
    void SetLayer(QVector<bool>& tHaveLayer, QVector<QString>& strColor);

    void DrawFirstPoint(QPainter* painter, ElementBase* pBase, CadPaintPara* pPara);
    void DrawNumber(QPainter* painter, CadPaintPara* pPara, QString str);
    void DrawNumber_sort(QPainter* painter, CadPaintPara* pPara, QString str);
    void DrawArrow(QPainter* painter, QColor color, CadPaintPara* pPara);
    void SetTechName(QString strTechName);

    void DrawSmallImage(QImage& tImage);

    int IsLineCrossCurve(CLineEx line);

    MPoint GetFirstPoint();
    MPoint GetLastPoint();

    void SetFirstPoint(QPoint pt);
    void SetLastPoint(QPoint pt);
    double GetCurveLen();
    int GetCurvePulLen(double dPul);

    void XMirror(int x);
    void YMirror(int y);
    void XMirrorLayer(int x,unsigned char cLayer);
    void YMirrorLayer(int y,unsigned char cLayer);

    CDraw* Clone(int* pNum = nullptr);
    //修改起点
    bool ModifyStartPoint(CRectEx& rcSel, QPoint logicPt);
    //打断曲线
    bool BreakLine(CRectEx& rcSel, QPoint logicPt);
    //曲线打断后会出现多条线段，执行此函数用于把打断的各个线段独立成曲线
    int UnpackCurve(CDraw** ppCurve);

    //获取所有节点
    int GetAllPoint(QList<MPoint>& tPtList);
    int GetCatchPoint(QList<MPoint>& tPtList);

    int GetAllFeedPoint(QList<MPoint>& tPtList, QList<int>& tFlagList);//获取带改速度标记的节点
    int GetAllFeedPoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList);//获取带改速度标记的节点

    int GetAllGluePoint(QList<GluePoint>& tPtList);
    int GetAllGluePoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList);//获取带改速度标记的节点
    int GetAllGluePoint_2(QList<GluePoint>& tPtList);//标记喷胶点是否为圆弧上的点

    //设置坐标系参数
    void SetPaintPara(CadPaintPara* pPara);

    //判断曲线是否闭合，并且把结果设置到状态变量
    bool IsClosed(double dErr = 0.001);
    void CloseDraw(double dErr = 0.001);

    void SetCurveClose();
    //判断曲线是否为空
    bool IsCurveEmpty();
    //删除标记需要删除的图元
    void ClearFlagDelete();

    //平滑功能
    void CurveSmooth();

    //创建空走路径 ptLast 上一个点坐标  tAvoidanceList.cad里的所有避让线数据   nType 0.创建直线路径  1.创建样条曲线路径
    void CreateFastMoveCurve(MPoint ptLast, QList<CDraw*>& tAvoidanceList, QString& strErr, int nType = 0);
    void CombineDraw(QList<CDraw*>& tDrawList, double dErr);
    void _combineGroup(QList<CDraw*>& tDrawList, double dErr);
    void _lessFastMove(QList<CDraw*>& t_DrawList, MPoint ptStart);
    MPoint lessMove_layer(MPoint ptStart, QList<CDraw*>& t_LayerDrawList, QList<CDraw*>& t_DestDrawList);

    //判断曲线选向(-1:顺时针1:逆时针0:无法判断方向)
    int GetCurveDir();

    //用于统计图元数量
    int GetTotalDrawNum();
    //用于统计路径长度
    int GetTotalDrawLenght();

    //设置填充功能
    void SetFill(int nFillCurve);
    int GetFill();

    int CalGluePt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList, unsigned char cEnableProcess = 0);
    void ClearGluePt();
    int CalEquidisPt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList, unsigned char cEnableProcess = 0);
    void ClearEquidisPt();
    virtual void CreatProcessData(unsigned char cType);
    virtual void ClearProcessData();

    void SelDrawPen(int nLayer, QList<CDraw*>& tSelList);

    QImage get_thumbnail(int twidth, int theight, CadPaintPara* paint_para);

    //合并另一个curve，把节点加入到末尾
    void CombineNextCurve(Curve* pNextCurve, int ncombineType);
    void CombineNextElement();
    Curve* GetAvoidCurve(CLineEx tline, QString& strErr);

    virtual void HighLightElement(int iElementIndex, int iNodexIndex, QPoint ptCatch);

    void SetCrdIndex(unsigned char cCrdIndex);
    unsigned char GetCrdIndex();
    void SetProcessStd(int nIndex, unsigned char cProcessStd);
    unsigned char GetProcessStd(int nIndex);
    virtual void ClearLeaderLine();
    virtual bool HasLeadEdges();
    virtual void OperatorLearderLine(int nType);
    virtual void SetParaLearderLine(FiberLaserTech tLaserTech);

    /************************** 工艺参数设置 *******************************/
    void setShortBitValue(QString strValueName, char __bit, char __val);
    void setCharBitValue(QString strValueName, char __bit, char __val);
    void setShortValue(QString strValueName, unsigned short value, int nType);
    void setCharValue(QString strValueName, unsigned char value, int nType);
    void setFloatValue(QString strValueName, float value, int nType);
    void setIntValue(QString strValueName, int value, int nType);

    //图形加工轨迹显示功能
    virtual unsigned int setPointStartIndex(unsigned int nPointStartIndex);
    virtual unsigned int getPointStartIndex();
    virtual unsigned int getPointEndIndex();

    int count();
    ElementBase* takeLast();
    void clear();
    void append(ElementBase* pBase);
    ElementBase* last();
    ElementBase* back();
    int GetEleListCount();
    ElementBase* GetEleListNode(int tIndex);
    void SetEleListNode(int tIndex, ElementBase* pBase);
    void insertEleListNode(int tIndex, ElementBase* pBase);
    void PushBackEleListNode(ElementBase* pBase);
    void PopBackEleListNode();
    ElementBase* GetEleListFirst();
    ElementBase* GetEleListLast();
    QList<ElementBase*> GetEleListBegin();
    void ClearEleList();
    void RemoveAllEleList();
    void RemoveOneEleList(ElementBase* pBase);

    void DeleteOneEle(ElementBase* pBase);
    void DeleteOneEle(int idx);

    void SetEleList(QList<ElementBase*> tList);
    void MoveEleList(QList<ElementBase*> tList);
    void InsertEleList(int nIndex, ElementBase* pBase);
    QList<ElementBase*>& GetEleList();
    void standardizeEleList();
    void ReverseEleList();
    bool setStartEdge(int edgeId);

    void setCompensateList(QList<ElementBase*> tList);
    QList<ElementBase*> getCompensateList();
    void deleteCompensateList();

    void setOrigList(QList<ElementBase*> tList);
    QList<ElementBase*> getOrigList();

    void clear_temporary_list();
    void PushBackTmpListNode(ElementBase* pBase);
    void PopBackTmpListNode();

    int GetEleListCount_fastmove();
    ElementBase* GetEleListNode_fastmove(int tIndex);
    void SetEleListNode_fastmove(int tIndex, ElementBase* pBase);
    void insertEleListNode_fastmove(int tIndex, ElementBase* pBase);
    void PushBackEleListNode_fastmove(ElementBase* pBase);
    void PopBackEleListNode_fastmove();
    ElementBase* GetEleListFirst_fastmove();
    ElementBase* GetEleListLast_fastmovet();

    void releaseFastMoveList();
    void clearFastMoveList();
    void set_curve_index(int nCurveNumIndex);
    int get_curve_index();
    std::int64_t getUid() { return m_uid; };

    unsigned char  m_cEnableFram = 0;//使能轮廓
    unsigned char  m_cCoordinate = 0;//当前图元所在坐标系编号
    short iChildLevel = -1;
    short iParentLevel = -1;

    bool m_bIsMeasure = false;
    unsigned char m_cTick = 0;
    //    int m_iHoverElementIndex = -1;
    unsigned char m_cFastMoveHeadStd;//标记空走过程中中是否需要抬激光头
    QList<CPiece*> m_PieceList;//图形内部有摆放零件时，零件数据存放此处
    QList<ElementBase*> m_FastMoveList;//曲线前边的空走路径
    QList<ElementBase*> m_EquidisList;//用于存放管理等间距点的曲线数据，curve只包含一个ElementPolyline
    QMutex _mutex;

private:
    QList<ElementBase*> m_origList;//存放原始数据
    QList<ElementBase*> m_ElementList;//规定相邻的两个element不能全是ElementPolyLine
    QList<ElementBase*> m_TemporaryList;//临时曲线，测量时动态生成、手动倒角时显示效果等，测量结束自动删除数据
    unsigned int _nCurveNumIndex=0;

    std::int64_t m_uid;
};

/*
 调用内外轮廓算法（ContourHierarchy -- sort() )后，Curve的 iChildLevel,   iParentLevel 会被赋值。

分别表示自己的父亲是第几层，小孩是第几层。

就像一个倒置的树，最高层是0层，更低的层的数字更大。-1表示（父或子的层）不存在。

有包含关系的两者，才能形成层次，如果两者不相交，中间也没有其他层次，则没有父子关系。

如果两者相交，则必定属于同一层。
*/

#endif // GURVE_H
