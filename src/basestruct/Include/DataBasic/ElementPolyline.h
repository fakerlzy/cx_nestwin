#ifndef ElementPolyline_H
#define ElementPolyline_H

#include "ElementBase.h"

class BASESTRUCT_EXPORT ElementPolyline : public ElementBase
{
public:
    ElementPolyline();
    ~ElementPolyline();

    // 数据结构
    virtual ElementBase* New() override { return new ElementPolyline(); }
    void DeleteElement() override;
    void WriteDataFile(QDataStream& dFile) override;
    void ReadDataFile(QDataStream& dFile) override;

    // 图形绘制
    void Draw(QPainter* painter, CadPaintPara* pPara) override;
    void DrawPolylineNormal(QPainter* painter, CadPaintPara* pPara,int nDisable=0);
    void DrawTemplate(QPainter* painter, CadPaintPara* pPara) override;
    void DrawFirstPoint(QPainter* painter) override;
    void DrawNumber(QPainter* painter, QString str, CadPaintPara* pPara) override;
    void DrawNumber_sort(QPainter* painter, QString str, CadPaintPara* pPara) override;
    void DrawArrow(QPainter* painter, QColor color, CadPaintPara* pPara) override;

    //移动绘制
    void DrawMove(QPainter* painter, int offsetx, int offsety) override;
    //旋转绘制
    void DrawRotate(QPainter* painter, int cx, int cy, double angle, bool ccw) override;
    //缩放绘制
    void DrawDrag(QPainter* painter, double ratiox, double ratioy, int cx, int cy) override;
    void DrawGluePoint(QPainter* painter, CadPaintPara* pPara) override;
    void DrawEquidisPoint(QPainter* painter, CadPaintPara* pPara);

    void DrawSmallImage(QImage& tImage) override;
    void HighLightElement(bool bHighLight, int iNodexIndex, MPoint ptCatch) override;

    //统计
    CRectEx CalcRect(int nType = 0) override;
    void SetDrawPen(QString strPen, short nLayer) override;

    //判断方框是否在曲线内部
    bool IsIncludeRect(CRectEx& tRect) override;
    //判断点是否再闭合曲线内
    bool IsPtInCurve_1(MPoint point);
    bool IsPtInCurve(MPoint point) override;
    int dcmp(double x);//三态函数，判断两个double在eps精度下的大小关系
    bool OnSegment(MPoint P1, MPoint P2, MPoint Q);//判断点是否在P1和P2线段上
    int IsPtOnCurve(MPoint point, MPoint& ppt) override;
    //随机取一个节点
    MPoint GetRandPoint() override;

    //判断鼠标是否点击在节点上,参数2.图形内图元索引，3.图元内节点索引
    bool IsRectSelDrawNode(CRectEx rcSel, int& nPtIndex) override;

    //获取曲线长度
    unsigned int GetLength() override;

    //变换(平移、旋转、缩放、镜向)
    void TransMove(int offsetx, int offsety) override;
    void TransDrag(double ratiox, double ratioy, int x, int y) override;
    void TransRotate(int cx, int cy, double angle, bool ccw) override;
    void TransDir() override;//反向

    // 鼠标操作
    virtual int mousePressEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) override;
    virtual int mouseMoveEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) override;
    virtual int mouseReleaseEvent(QMouseEvent* event, MPoint ptLogic, QList<MPoint>& ptList) override;
    virtual void hoverMoveEvent(QHoverEvent* event, MPoint ptLogic, QList<MPoint>& ptList) override;

    void CreatePolygon(MPoint logicPt, int nPolygonSideNum);

    int IsLineCrossCurve(CLineEx line) override;
    virtual int CatchOnElement(CRectEx rt, QTransform screenTrans, MPoint* ptCross = nullptr) override;

    //找到交点就把交点坐标传出,此函数可以用于增加节点，也可以用于修改起点bSetStart为true
    bool FineCrossPoint(CRectEx& rcSel, MPoint& resultPt, bool bSetStart = false);

    MPoint GetFirstPoint() const override;
    MPoint GetLastPoint() const override;
    void SetFirstPoint(MPoint pt) override;
    void SetLastPoint(MPoint pt) override;
    double GetCurveLen() const override;
    int GetCurvePulLen(double dPul) const override;

    void XMirror(int x) override;
    void YMirror(int y) override;
    void XMirrorLayer(int x,unsigned char cLayer) override;
    void YMirrorLayer(int y,unsigned char cLayer) override;

    ElementPolyline* Clone(void) override;
    int GetAllPoint(QList<MPoint>& tPtList) override;
    int GetCatchPoint(QList<MPoint>& tPtList) override;
    int GetAllFeedPoint(QList<MPoint>& tPtList, QList<int>& tFlagList) override;//获取带改速度标记的节点
    int GetAllFeedPoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList) override;//获取带改速度标记的节点
    int GetAllFeedPointEquidis(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList);//获取带改速度标记的节点

    int GetAllGluePoint(QList<GluePoint>& tPtList) override;
    int GetAllGluePoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList) override;
    int GetAllGluePoint_2(QList<GluePoint>& tPtList) override;//标记喷胶点是否为圆弧上的点

    void CalSpeedLookAhead(double& tangle, double dis, double dis2, int& nSumDis, int& nRecordIndex, int& i, QList<int>& tFlagList);
    void CalDirChangeAhead(int nDirX, int nDirY, double dis, int i, int& nSumDis, int& nRecordIndex, QList<int>& tFlagList);
    void CalGluePoint(double tangle, double dis, int& nGluePointSumDis, QList<int>& tSumList);

    //鼠标经过时高亮显示待编辑的节点
    void ShowEditPoint(int nWidth = 0) override;
    void SelEditPoint() override;
    void MoveEditPoint(int nPtIndex, MPoint ptNew) override;
    void AddEditPoint(int nPtIndex) override;
    void DeleteEditPoint(int nPtIndex) override;

    MPoint GetPoint(int nPtIndex) override;
    void AddPoint(MPoint pt) override;
    int GetEditPoint(QList<MPoint>& tPtList) override;//获取需要被编辑的节点坐标
    int SetEditPointTechInfo(int nValue, int nIndex) override;
    int ResetAllPointTechInfo(int nValue, int nIndex) override;

    //修改起点
    bool ModifyStartPoint(CRectEx& rcSel, MPoint logicPt) override;
    //打断曲线
    int BreakLine(CRectEx& rcSel, MPoint logicPt) override;
    //设置坐标系参数
    void SetPaintPara(CadPaintPara* pPara) override;
    //平滑功能
    void ElementSmooth() override;
    //判断图形是否为空
    bool IsCurveEmpty() override;
    //判断曲线选向(-1:顺时针1:逆时针0:无法判断方向)
    int GetCurveDir() override;

    // set ptId-th point as the start point
    bool setStartPoint(int ptId);

    ElementBase* GetAvoidCurve(CLineEx tline, QString& strErr) override;

    //进行首尾长度调整
    void length_adjust(const QString type, const int length) override;
    int GetTotalDrawNum() override;

    int CalGluePt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList) override;
    int CalGluePara(double dMinPtLen, double dMaxPtLen, int* pnPrecision, int nSumLen, double tdPspPointLen, double* pdNewDist, int* pnErr);
    double CalGluePtCoor(int nPtIndex, int nClose, double dNewPsplen, int* pnPrecision, MPoint pt1, MPoint pt2, double nResidue);

    int CalEquidisPt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList);
    int CalEquidisPara(double dMinPtLen, double dMaxPtLen, int* pnPrecision, int nSumLen, double tdPspPointLen, double* pdNewDist, int* pnErr);
    double CalEquidisPtCoor(int nPtIndex, int nClose, double dNewPsplen, int* pnPrecision, MPoint pt1, MPoint pt2, double nResidue);

    bool IsClose(double dErr = 0.01);

    bool isRectValid() override;

    int getDirty() const override;
    void setDirty(bool dirty) override;

    void SetSelected(bool bSel) override;
    //图形加工轨迹显示功能
    unsigned int setPointStartIndex(unsigned int nPointStartIndex) override;
    unsigned int getPointStartIndex() override;
    unsigned int getPointEndIndex() override;

    int GetPtListCount() const;
    QVector<MPoint> GetPts();
    MPoint GetPtListNode(int tIndex) const;
    void SetPtListNode(int tIndex, MPoint pt);
    void insertListNode(int tIndex, MPoint pt);
    void PushBackListNode(MPoint pt);
    void PopBackListNode();
    void ClearPointList();
    MPoint* GetPtListBegin();
    MPoint* GetPtListEnd();
    MPoint GetPtListFirst() const;
    MPoint GetPtListLast() const;
    void SetPtList(QVector<MPoint>& pts);

    static void SetDrawRectX(int nValue);
    static void SetDrawRectY(int nValue);
    static void SetDrawRectW(int nValue);
    static void SetDrawRectH(int nValue);
    static int GetDrawRectX();
    static int GetDrawRectY();
    static int GetDrawRectW();
    static int GetDrawRectH();
private:
    MPoint _get_flex_point(MPoint& begin, MPoint& end, int length);
    //用于曲线分割功能，查找交点
    int _fine_cross_point(CRectEx& rcSel, MPoint& resultPt);

public:
    // 基础数据
    int m_nPolylineLen = 0;
    int m_nTmpListLen;//记录临时链表长度
    QList<MPoint> m_TmpPointList;
    static int  m_drawRect_x;
    static int  m_drawRect_y;
    static int  m_drawRect_w;
    static int  m_drawRect_h;

private:
    QVector<MPoint> m_basePointList;
};

#endif // ElementPolyline_H
