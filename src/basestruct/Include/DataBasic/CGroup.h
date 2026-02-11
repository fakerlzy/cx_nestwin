#ifndef CGroup_H
#define CGroup_H

#include "CDraw.h"

class BASESTRUCT_EXPORT CGroup :public CDraw
{
public:
    CGroup();
    virtual ~CGroup();
    void clear();
    void WriteDataFile(QDataStream& dFile);
    void ReadDataFile(QDataStream& dFile);
    //void SaveDxfFile(vector<CADDocument::CurveObject>&pointSet);
    template<typename DRAW_T>
    DRAW_T* create_draw(int nLayer, int nDrawType) {                   //在总的数据结构里面，追加创建一个基础的数据
        DRAW_T* pDraw = new DRAW_T();
        pDraw->m_nLayer = nLayer;
        pDraw->m_nDrawType = nDrawType;
        pDraw->m_crColor = QColor(CDraw::GetCadColor(nLayer));
        m_GroupList.append(pDraw);
        return pDraw;
    }

    // 数据结构
    virtual CGroup* New() { return new CGroup(); }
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

    //设置群组里所有图形的颜色
    void SetDrawPen(QString strPen, short nLayer);
    void SetMouseOver(bool bIsMouseOver);

    //统计
    void GetLayerArr(int* nLayerArr);
    CRectEx CalcRect(int nType = 0);
    //判断方框是否在曲线内部
    bool IsIncludeRect(CRectEx& tRect);
    //判断点是否再曲线内
    bool IsPtInCurve(QPoint point);
    int IsPtOnCurve(QPoint point, MPoint& ppt);
    //判断参数指针指向的图元是否被包含在当前图元内
    int IsCurveInCurve(CDraw* pDraw);
    //随机取一个节点
    QPoint GetRandPoint();

    //判断鼠标是否有在节点上 参数2.被获取到节点的图形 参数3.图形内图元索引，4.图元内节点索引
    bool IsRectSelDrawNode(CRectEx rcSel, CDraw* pDraw, QList<int>& listEleIndex);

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

    void DrawSmallImage(QImage& tImage);

    void SetSelected(bool bSel);
    void SetVisible(bool bVisible);

    //此函数用于显示各个图元使用的颜色，用于打开图层参数时弹出对应的图层编号
    void SetLayer(QVector<bool>& tHaveLayer, QVector<QString>& strColor);

    MPoint GetFirstPoint();
    MPoint GetLastPoint();
    int GetAllPoint(QList<MPoint>& tPtList);
    int GetCatchPoint(QList<MPoint>& tPtList);

    void DrawNumber(QPainter* painter, CadPaintPara* pPara, QString str);
    void DrawNumber_sort(QPainter* painter, CadPaintPara* pPara, QString str);
    void SetTechName(QString strTechName);
    void XMirror(int x);
    void YMirror(int y);
    void XMirrorLayer(int x,unsigned char cLayer);
    void YMirrorLayer(int y,unsigned char cLayer);

    CDraw* Clone(int* pNum = nullptr);
    bool ModifyStartPoint(CRectEx& rcSel, QPoint logicPt);
    //打断曲线
    bool BreakLine(CRectEx& rcSel, QPoint logicPt);
    //曲线打断后会出现多条线段，执行此函数用于把打断的各个线段独立成曲线
    int UnpackCurve(CDraw** ppCurve);
    //设置坐标系参数
    void SetPaintPara(CadPaintPara* pPara);
    //判断曲线是否闭合，并且把结果设置到状态变量
    bool IsClosed(double dErr = 0.01);
    void CloseDraw(double dErr = 0.01);

    //判断曲线是否为空
    bool IsCurveEmpty();
    //删除标记需要删除的图元
    void ClearFlagDelete();
    //用于统计图元数量
    int GetTotalDrawNum();
    //用于统计路径长度
    int GetTotalDrawLenght();

    //平滑功能
    void CurveSmooth();
    //创建空走路径 ptLast 上一个点坐标  tAvoidanceList.cad里的所有避让线数据   nType 0.创建直线路径  1.创建样条曲线路径
    void CreateFastMoveCurve(MPoint ptLast, QList<CDraw*>& tAvoidanceList, QString& strErr, int nType = 0);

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

    //当群组是一个填充类型，可以把该群组组合成一张图
    void CreatGroupBmp();
    QImage GetGroupImage();
    QImage get_thumbnail(int twidth, int theight, CadPaintPara* paint_para);

    void SetCrdIndex(unsigned char cCrdIndex);
    void SetProcessStd(int nIndex, unsigned char cProcessStd);

    void setOrigList(QList<CDraw*> oList) { m_OrigList = oList; };
    QList<CDraw*> getOrigList() { return m_OrigList; }

    unsigned char getGroupType() { return m_groupType; }
    void setGroupType(unsigned char type) { m_groupType = type; }

    QString getGroupName() { return m_strGroupName; }
    void setGroupName(QString name) { m_strGroupName = name; }
    CDraw * getGroupListNode(int nIndex);

    QList<CDraw*> getGroupList()
    {
        return m_GroupList;
    }

    void setGroupList(QList<CDraw*> groupList)
    {
        m_GroupList = groupList;
    }

    void appendGroupItem(CDraw* pItem)
    {
        m_GroupList.append(pItem);
    }

    void clearGroupList()
    {
        m_GroupList.clear();
    }

    void clearOrigList()
    {
        m_OrigList.clear();
    }

    virtual void HighLightElement(int iElementIndex, int iNodexIndex, QPoint ptCatch);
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

    QList<CDraw*> m_GroupList;

private:
    // original shapes
    QList<CDraw*> m_OrigList;
    unsigned char m_groupType = GT_NONE;
    QString m_strGroupName;
};

#endif // CGroup_H
