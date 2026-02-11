#ifndef ElementCircle_H
#define ElementCircle_H

#include "ElementBase.h"

#define PT_CIRCLE_START 0
#define PT_CIRCLE_CENTER 1

class BASESTRUCT_EXPORT ElementCircle : public ElementBase
{
public:
    ElementCircle();
    ~ElementCircle() override;

    // 数据结构
    virtual ElementBase* New() override { return new ElementCircle(); }
    void DeleteElement() override;

    void WriteDataFile(QDataStream& dFile) override;
    void ReadDataFile(QDataStream& dFile) override;

    void update_new_data();
    // 图形绘制
    void Draw(QPainter* painter, CadPaintPara* pPara) override;
    void DrawCircle(QPainter* painter, CadPaintPara* pPara, MPoint ptStart, MPoint ptCenter);
    void DrawCircleNormal(QPainter* painter, CadPaintPara* pPara,int nDisable=0);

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

    void DrawSmallImage(QImage& tImage) override;
    void HighLightElement(bool bHighLight, int iNodexIndex, MPoint ptCatch) override;

    //统计
    CRectEx CalcRect(int nType = 0) override;
    void SetDrawPen(QString strPen, short nLayer) override;

    //判断方框是否在曲线内部
    bool IsIncludeRect(CRectEx& tRect) override;
    //判断点是否再闭合曲线内
    bool IsPtInCurve(MPoint point) override;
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

    ElementBase* Clone(void) override;
    //修改起点
    bool ModifyStartPoint(CRectEx& rcSel, MPoint logicPt) override;
    //打断曲线
    int BreakLine(CRectEx& rcSel, MPoint logicPt) override;

    //圆数据转换成离散点
    void CircleToPolyline();
    //xy对应圆心坐标,r为半径,size用于设置划分的间距
    void div_circle(QList<MPoint>& m_BasePointList, double x, double y, double r, double startAngle = 0, double endAngle = 360, double Convexity = 1);
    void div_circle_pri(QList<MPoint>& BasePointList, double x, double y, double r, double size);

    void BezierCircle(MPoint center, int radius, int radiusY, int SubDevNum = 100);
    void CircleToPolyline_2();
    void BezierCircle_2(MPoint center, int radius, int SubDevNum = 100);

    int IsLineCrossCurve(CLineEx line) override;

    virtual int CatchOnElement(CRectEx rt, QTransform screenTrans, MPoint* ptCross = nullptr) override;

    int GetAllPoint(QList<MPoint>& tPtList) override;
    int GetCatchPoint(QList<MPoint>& tPtList) override;
    int GetAllFeedPoint(QList<MPoint>& tPtList, QList<int>& tFlagList) override;//获取带改速度标记的节点
    int GetAllFeedPoint_1(QList<MPoint>& tPtList, QList<int>& tFlagList, QList<int>& tSumList) override;//获取带改速度标记的节点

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

    //设置坐标系参数
    void SetPaintPara(CadPaintPara* pPara) override;
    //平滑功能
    void ElementSmooth() override;
    //判断图形是否为空
    bool IsCurveEmpty() override;
    //判断曲线选向(-1:顺时针1:逆时针0:无法判断方向)
    int GetCurveDir() override;
    //
    ElementBase* GetAvoidCurve(CLineEx tline, QString& strErr) override;

    //进行首尾长度调整
    void length_adjust(QString type, int length) override;
    int GetTotalDrawNum() override;

    int CalGluePt(double dMaxDist, double dMinDist, double dPointLen, int* npTotalPoint, QList<GluePoint*>& pGluePointList) override;
    int CalGluePara(double dMinPtLen, double dMaxPtLen, int* pnPrecision, int nSumLen, double tdPspPointLen, double* pdNewDist, int* pnErr);
    double CalGluePtCoor(int nClose, double dNewPsplen, int* pnPrecision, MPoint pt1, MPoint pt2, double nResidue);
    bool IsClose(double dErr = 0.01);

    bool isRectValid() override;

    int getDirty() const override;
    void setDirty(bool dirty) override;

    void SetSelected(bool bSel) override;
    //图形加工轨迹显示功能
    unsigned int setPointStartIndex(unsigned int nPointStartIndex) override;
    unsigned int getPointStartIndex() override;
    unsigned int getPointEndIndex() override;

    MPoint _get_flex_point(MPoint& begin, MPoint& end, int length);

    int getRadius() const;
    void setRadius(int r);

    void setCenter(MPoint pt);
    MPoint getCenter() const;

    void setStart(MPoint pt);
    MPoint getStart() const;

    bool getCCW() const;
    void setCCW(bool ccw);

    // 存放圆的离散点
    QVector<MPoint> m_BasePointList;

private:
    MPoint m_ptCircleList[2];
    int m_nRadius;//圆弧半径  大于0劣弧  小于0 优弧
    bool m_bCCW;
};

#endif // ElementCircle_H
