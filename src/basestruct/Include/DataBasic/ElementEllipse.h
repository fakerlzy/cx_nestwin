#ifndef ElementEllipse_H
#define ElementEllipse_H

#include "ElementBase.h"

class BASESTRUCT_EXPORT ElementEllipse : public ElementBase
{
public:
    ElementEllipse();
    ~ElementEllipse() override;

    // 数据结构
    virtual ElementBase* New() override { return new ElementEllipse(); }
    void DeleteElement() override;
    void WriteDataFile(QDataStream& dFile) override;
    void ReadDataFile(QDataStream& dFile) override;

    // 图形绘制
    void Draw(QPainter* painter, CadPaintPara* pPara) override;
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

    virtual void SetProcessStd(int nIndex, unsigned char cProcessStd) override;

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

    int IsLineCrossCurve(CLineEx line) override;

    virtual int CatchOnElement(CRectEx rt, QTransform screenTrans, MPoint* ptCross = nullptr) override;

    void EllipseToPolyline();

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
    ElementBase* GetAvoidCurve(CLineEx tline, QString& strErr) override;

    //进行首尾长度调整
    void length_adjust(QString type, int length) override;

    QPointF roots(double r1, double r2, int j, int N);
    //离散椭圆为多边形
    void discretizeEllipse(MPoint ptCen, double r1, double r2, double alpha, double L);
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

    void SetCCW(bool ccw) { m_bCCW = ccw; }

    int getArcCount() { return m_BaseArcList.size(); }
    void clearArcs() { m_BaseArcList.clear(); }

    void setArcList(QList<ElementBase*>& arcList);
    QList<ElementBase*> getArcList() { return m_BaseArcList; };

    // 基础数据
    double m_x; //左上角的X坐标点
    double m_y; //左上角的Y坐标点
    double m_ndh; //椭圆的高度
    double m_ndw; //椭圆的宽度

    double m_dAngleStart = 0;
    double m_dAngleEnd = 2 * 3.14159265358979323846;
    // long axis to x axis in CCW;
    double m_dRotateAngle = 0;

    bool m_bCCW = true;
    MPoint m_center;
    MPoint m_start;
    MPoint m_focus1;
    MPoint m_focus2;

    QList <double> root_out;//存储根
    QList <double> p_out; //存储整合后的根

    int m_nMouseStd = 0;//0.抬起 1.按下

    // 存放圆的离散点
    QList<MPoint> m_BasePointList;
    //画图时临时使用的成员变量
    int m_nFirstX;
    int m_nFirstY;
    int m_nCurX;
    int m_nCurY;

private:
    QList<ElementBase*> m_BaseArcList;
};

#endif // ElementEllipse_H
