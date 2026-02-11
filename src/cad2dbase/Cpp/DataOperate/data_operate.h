#ifndef DATAOPERATE_H
#define DATAOPERATE_H

#include "../DataSource/data_source.h"
#include "../DataDraw/data_draw.h"
#include "Cad2dBase_global.h"
#include <DataBasic/CDraw.h>

#include <BaseStruct/DataBasic/ElementPolyline.h>
#include <BaseStruct/DataBasic/ElementCircle.h>
#include <BaseStruct/DataBasic/ElementArc.h>
#include <DataAlgorithm/unordered_dense.h>

#include <mutex>
#include <vector>
#include <iostream>
#include <variant>

#include <QMetaType>

struct CutKey
{
    Curve* pCurve;
    int eleId;

    bool operator<(const CutKey& other) const
    {
        return pCurve < other.pCurve || eleId < other.eleId;
    }

    bool operator==(const CutKey& other) const
    {
        return pCurve == other.pCurve && eleId == other.eleId;
    }
};

struct CutKeyHasher {
    size_t operator()(const CutKey& c) const
    {
        // Combine hashes of x and y using the bitwise XOR
        return std::hash<void*>()(c.pCurve) ^ (std::hash<int>()(c.eleId) << 1);
    }
};

template<typename K, typename V, typename Hash = std::hash<K>>
class ConcurrentHashMap {
private:
    ankerl::unordered_dense::map<K, V, CutKeyHasher> map;
    mutable std::mutex mutex_;

public:
    void insert(const K& key, const V& value)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        map[key] = value;
    }

    bool get(const K& key, V& value) const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = map.find(key);
        if (it != map.end()) {
            value = it->second;
            return true;
        }
        return false;
    }

    void clear()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        map.clear();
    }
};

struct CatchInfoWithEle
{
    Curve* pCurve;
    // new created element
    std::variant<ElementArc*, ElementPolyline*> pNewEle;
    int eleId;
    int ptId;
    MPoint ptCatch;
};

struct CatchInfo
{
    Curve* pCurve;
    int eleId;
    int ptId;
    MPoint ptCatch;
};

struct ExtInfo
{
    bool startCalculated = false;
    bool endCalculated = false;
    std::optional<MPoint> maybeNewStartPt;
    std::optional<MPoint> maybeNewEndPt;
};

Q_DECLARE_METATYPE(std::vector<CDraw*>);

class CAD2DBASE_EXPORT DataOperate : public QObject
{
    Q_OBJECT
public:
    DataOperate(QString id, QString module_id = "do_"); //do代表data_operate，需要和前面的id拼接
    ~DataOperate();

signals:
    void update();  //刷新CAD
    void property_type(QString ttype);  //vector矢量 text文本 bitmap位图 null没有选中任何图形
    void set_image(QImage& tImage);

    void update_cur_filename(QString strCurFileName_bk);
    void qml_edit_text();
    void setStopPos(QString strCurSelCadId, QString strStopPosX, QString strStopPosY);
    void setMovePos(QString strCurSelCadId, QString strMovePosX, QString strMovePosY);
    void qml_FinishDraw();
    void qml_fresh_parameter();
    void finish_draw_ellipse();//绘制椭圆完成信号
    void set_text_by_cpp(QStringList textList);
    void measure_dist_result(QString strLength, QString strSide1, QString strSide2, QString strAngle);
    void measure_curve_result(QString strLength);
    void createCutData(int, int, int, int, int, bool);
    void createCutDataWithCurveList(const QList<Curve*>& curveList, int startElemId, int startNodeId, int xpos, int ypos, bool bStart);

    void leader_line(std::vector<CDraw*> drawings);

public:
    DataSource* m_source; //记录数据对象
    DataDraw* m_draw;
    void handle_cmd(QString cmd);

public:
    // 鼠标操作
    void mousePressEvent(QMouseEvent* event);
    void mouseDoubleClickEvent(QMouseEvent* event);
    void mouseMoveEvent(QMouseEvent* event);
    void mouseReleaseEvent(QMouseEvent* event);
    void hoverMoveEvent(QHoverEvent* event);
    void hoverEnterEvent(QHoverEvent* event);
    void hoverLeaveEvent(QHoverEvent* event);
    void wheelEvent(QWheelEvent* event);
    //键盘操作
    void keyPressEvent(QKeyEvent* event);
    void keyReleaseEvent(QKeyEvent* event);

    // 触摸屏操作
    virtual void touch_pressed(double x, double y);      //单指按下
    virtual void touch_release(double x, double y);      //触摸松开
    virtual void touch_move(double x, double y);         //单指移动
    virtual void touch_double_pressed();                 //双指按下
    virtual void touch_double_move(double x, double y);  //双指移动
    virtual void touch_scale(double distance, double x, double y); //双指缩放

    void change_style(QString style);
    void SetViewType(int tViewtype, QString strSubType);
    int OnCheckCatch(QPoint& ptLogic, QPoint ptDev, int nCheckType = 0);
    int OnCheckPageAxis(QPoint& ptLogic, QPoint ptLastLogic, QPoint ptDev, int nCheckType = 0);

    void OnLButtonDownSel(QMouseEvent* event);
    void OnMouseMoveSel(QMouseEvent* event);
    void OnHoverMoveSel(QHoverEvent* event);
    void OnLButtonUpSel(QMouseEvent* event);
    void OnRButtonDownSel(QMouseEvent* event);
    void OnDbLButtonDownSel(QMouseEvent* event);

    void OnLButtonDownDraw(QMouseEvent* event);
    void OnMouseMoveDraw(QMouseEvent* event);
    void OnHoverMoveDraw(QHoverEvent* event);
    void OnLButtonUpDraw(QMouseEvent* event);
    void OnRButtonDownDraw(QMouseEvent* event);
    void OnDbLButtonDownDraw(QMouseEvent* event);

    void OnLButtonDownView(QMouseEvent* event);
    void OnMouseMoveView(QMouseEvent* event);
    void OnLButtonUpView(QMouseEvent* event);
    void OnRButtonDownView(QMouseEvent* event);
    void OnDbLButtonDownView(QMouseEvent* event);

    void OnLButtonDownVision(QMouseEvent* event);
    void OnMouseMoveVision(QMouseEvent* event);
    void OnHoverMoveVision(QHoverEvent* event);
    void OnLButtonUpVision(QMouseEvent* event);
    void OnRButtonDownVision(QMouseEvent* event);
    void OnRButtonUpVision(QMouseEvent* event);
    void OnDbLButtonDownVision(QMouseEvent* event);

    void OnLButtonDownEdit(QMouseEvent* event);
    void OnMouseMoveEdit(QMouseEvent* event);
    void OnHoverMoveEdit(QHoverEvent* event);
    void OnLButtonUpEdit(QMouseEvent* event);
    void OnRButtonDownEdit(QMouseEvent* event);
    void OnRButtonUpEdit(QMouseEvent* event);
    void OnDbLButtonDownEdit(QMouseEvent* event);

    void OnLButtonDownSort(QMouseEvent* event);
    void OnHoverMoveSort(QHoverEvent* event);
    void OnLButtonUpSort(QMouseEvent* event);
    void OnRButtonDownSort(QMouseEvent* event);
    void OnDbLButtonDownSort(QMouseEvent* event);

    //处理键盘按键操作
    void OnKeyLeft();
    void OnKeyRight();
    void OnKeyUp();
    void OnKeyDown();

    void SetDrawStep(int iStep);
    void CurrentDrawRightBtEnd();
    void CurrentDrawEnd();
    void CurrentDrawEsc();
    void CurrentDrawEnter();
    void CurrentDrawEnd_measureDist();
    void SetCheckDrawType();

    // catchTech : whether catch element with tech
    int CatchElement(QPoint ptCur, int* pElementIndex = nullptr, int* pNodeIndex = nullptr, MPoint* ptCatch = nullptr, bool catchEleWithTech = true);

    void clearCache();

    // 新增：递归展开 CDraw 为 Curve 列表
    void FlattenDrawToCurveList(CDraw* pDraw, QList<Curve*>& outCurveList);

    // 新增：捕获元素用于加工，返回 Curve 列表
    bool CatchElementForProcess(QPoint ptCur, QList<Curve*>& outCurveList, int* outStartCurveIndex, int* outStartElemIndex, int* outStartNodeIndex, MPoint* outStartPoint);

public:
    QString _id; //ID号

    //bool isDrawSelectRect = false;

    int m_nCurHoverIndex;//记录当前鼠标经过时图形的编号，默认值-1
    int m_nScaleFreq = 0;
    int m_nPolygonSideNum = 3;

private:
    int m_iDrawStep = -1;

    std::optional<CatchInfo> m_maybeCatchInfo;
    std::optional<CatchInfoWithEle> m_maybeCatchInfoWithEle;

    std::map<Curve*, ExtInfo> m_extMap;

    // original curve + eleId -> sub edges
    ConcurrentHashMap <CutKey, std::vector<ElementBase*>, CutKeyHasher> m_subEleMap;
};

#endif // DATAOPERATE_H
