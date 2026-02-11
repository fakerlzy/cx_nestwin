#ifndef CSORTFUNC_H
#define CSORTFUNC_H

#include <vector>
#include <list>

#include "CCurve.h"
#include "../DataBasic/CadMath.h"

#include "BaseStruct_global.h"

//节点，图形点存储不需要用到，只是排序的时候用到
struct PointNode
{
    QPoint cpoint;
    int id;
};

//单个图形的点集和父图形的id 我知道 正在看结构
struct PointNodeList
{
    //图案点集

    // 我这边要记录图层
    std::vector<MPoint> Pattern; //
    //自己本身的id
    int id;
    //被包含的父图形的id
    int fatherid;
    //包含在里面的子图形的id 有多个 只有一层子图形 不包括子图形的子图形
    std::vector<int> subsetid;

    //排序结果只是list的id  图元在vector<PointNodeList>里面  根据id 找vector<PointNodeList>l
    CDraw* tDraw;//
    int m_nDrawType;//图形种类
    PointNodeList()
    {
        id = 0;
        fatherid = 0;
        m_nDrawType = DRAWTYPE_CIRCLE;
    }
};

struct PatternPoints
{
    int lastid;
    int id;
    int nextid;

    std::vector<QPoint> patternPoints;
    QPoint headPoint;
    QPoint tailPoint;
};

struct PatternInfo
{
    int id;

    QPoint headPoint;
    QPoint tailPoint;
};

class BASESTRUCT_EXPORT GridElement {
public:

    void SetElement(CDraw* pDraw, int nHeadFlag, int nEndFlag)
    {
        m_pDraw = pDraw;
        m_nHeadFlag = nHeadFlag;
        m_nEndFlag = nEndFlag;
    }
    /** 把节点加入到网格里之前需要检测一下是首点还是末点在网格内，需要再CDraw对象里对网格编号进行标记
     * @brief CheckElement
     * @param nNodeIndex
     */
    void CheckElement(int nNodeIndex) {
        if (m_nHeadFlag == 1) {
            m_pDraw->m_nHeadGridIndex = nNodeIndex;
        }
        if (m_nEndFlag == 1) {
            m_pDraw->m_nEndGridIndex = nNodeIndex;
        }
    }
    int GetHeadDist(MPoint ptStart)
    {
        int nDist = 9999999;
        MPoint ptHead = m_pDraw->GetFirstPoint();
        nDist = CadMath::ndist(ptStart.toPoint(), ptHead.toPoint());
        return nDist;
    }
    int GetEndDist(MPoint ptStart)
    {
        int nDist = 9999999;
        MPoint ptEnd = m_pDraw->GetLastPoint();
        nDist = CadMath::ndist(ptStart.toPoint(), ptEnd.toPoint());
        return nDist;
    }
    CDraw* GetDraw(int& nHeadFlag, int& nEndFlag) {
        nHeadFlag = m_nHeadFlag;
        nEndFlag = m_nEndFlag;
        return m_pDraw;
    }
    CDraw* GetDraw() {
        return m_pDraw;
    }
private:
    CDraw* m_pDraw = nullptr;
    int m_nHeadFlag = 0;//1.起点在网格里
    int m_nEndFlag = 0;//1.终点在网格
};

//单个网格内的曲线数据
class BASESTRUCT_EXPORT GridNode {
public:
    ~GridNode() {
        m_GridDrawList.clear();
    }

    void SetNode(CRectEx trc, int nNodeIndex) {
        m_rc = trc;
        m_nNodeIndex = nNodeIndex;
    }
    void AddElementList(GridElement pElement)
    {
        pElement.CheckElement(m_nNodeIndex);//加入节点数据之前，给CDraw类里首点末点的所在网格位置进行赋值
        m_GridDrawList.append(pElement);
    }
    /** 检查点是否在网格内
     * @brief CheckPointPos
     * @param pt
     * @return 0.不再 1.在方格内
     */
    int CheckPointPos(QPoint pt)
    {
        int nRes = 0;

        return nRes;
    }
    /** 获取点到网格中心的距离
     * @brief GetCenterDist
     * @param pt
     * @return
     */
    int GetCenterDist(QPoint pt)
    {
        int nRes = 0;
        QPoint ptCenter = m_rc.CenterPoint();
        nRes = CadMath::ndist(ptCenter, pt);
        return nRes;
    }
    /** 根据输入的点坐标，找出网格内距该点长度最小的曲线
     * @brief GetNextSortDraw
     * @param ptStart  参考起始点
     * @param nAutoDir 0.不自动调转曲线方向  1.查找时，起点跟末点都检索，如果检索到曲线的末点距离最短则自动调转该曲线方向
     * @return
     */
    CDraw* GetNextSortDraw(MPoint& ptStart, int nAutoDir)
    {
        CDraw* pDraw = nullptr;
        int nHeadDist = 9999999;//记录搜索一遍之后当前点距离曲线首点最小距离
        int nEndDist = 9999999;//记录搜索一遍之后当前点距离曲线末点最小距离
        int nHeadIndex = -1;//首点最小距离的索引
        int nEndIndex = -1;//末点最小距离索引
        int nCount = m_GridDrawList.count();
        for (int i = 0; i < nCount; i++) {
            int ntHead = m_GridDrawList[i].GetHeadDist(ptStart);
            if (ntHead < nHeadDist) {
                nHeadDist = ntHead;
                nHeadIndex = i;
            }
            if (nAutoDir == 1) {
                int ntEnd = m_GridDrawList[i].GetEndDist(ptStart);
                if (ntEnd < nEndDist) {
                    nEndDist = ntEnd;
                    nEndIndex = i;
                }
            }
        }
        int nHeadFlag = 0;
        int nEndFlag = 0;
        if (nAutoDir == 0) {//只处理首点数据
            if (nHeadIndex == -1) {
                return nullptr;
            }
            else {
                pDraw = m_GridDrawList[nHeadIndex].GetDraw(nHeadFlag, nEndFlag);
                m_GridDrawList.removeAt(nHeadIndex);//从网格里删除该节点
                pDraw->m_nHeadGridIndex = -1;//标注此曲线已不在网格里
                if (nEndFlag == 1) {//如果末尾点也在该网格内直接删除不用跳转去其他网格删除数据
                    pDraw->m_nEndGridIndex = -1;//
                }
                ptStart = pDraw->GetLastPoint();
                return pDraw;
            }
        }
        else if (nAutoDir == 1) {//首点 末点都要考虑
            if (nEndDist < nHeadDist) {//需传送末点数据输出到函数外
                if (nEndIndex == -1) {
                    return nullptr;
                }
                else {
                    pDraw = m_GridDrawList[nEndIndex].GetDraw(nHeadFlag, nEndFlag);
                    m_GridDrawList.removeAt(nEndIndex);
                    pDraw->m_nEndGridIndex = -1;//标注此曲线已不在网格
                    if (nHeadFlag == 1) {//如果首点也在该网格内，则直接删除不用跳转去其他网格删除数据
                        pDraw->TransDir();
                        pDraw->m_nHeadGridIndex = -1;
                    }
                    ptStart = pDraw->GetLastPoint();
                    return pDraw;
                }
            }

            if (nHeadIndex == -1) {
                return nullptr;
            }
            else {
                pDraw = m_GridDrawList[nHeadIndex].GetDraw(nHeadFlag, nEndFlag);
                m_GridDrawList.removeAt(nHeadIndex);
                pDraw->m_nHeadGridIndex = -1;//标注此曲线已不在网格里
                if (nEndFlag == 1) {//如果末尾点也在该网格内直接删除不用跳转去其他网格删除数据
                    pDraw->m_nEndGridIndex = -1;//
                }
                ptStart = pDraw->GetLastPoint();
                return pDraw;
            }
        }
        return pDraw;
    }
    void removeOne(CDraw* pDraw)
    {
        int nLen = m_GridDrawList.count();
        for (int i = 0; i < nLen; i++) {
            CDraw* tCurDraw = m_GridDrawList[i].GetDraw();
            if (pDraw == tCurDraw) {
                m_GridDrawList.removeAt(i);
            }
        }
    }
    int getCount() {
        return m_GridDrawList.count();
    }
private:
    int m_nNodeIndex = 0;
    CRectEx m_rc;
    //单个网格内曲线数据节点内容
    QList<GridElement> m_GridDrawList;

public:
    bool ptInGridNode(QPoint pt)
    {
        return m_rc.PtInRect(pt, 0);
    }
};

class BASESTRUCT_EXPORT GridData {
private:
    /*
    排序数据制作步骤
    1.先根据所有图形的最外框尺寸，生成一张网格
    2.遍历曲线链表所有数据，把各个图形以网格为单位归类
    3.以单个网格为搜索范围生成新的加工顺序

    */
    void AddGridNode(CRectEx trc)
    {
        int nCount = m_GridList.count();
        GridNode tNode;
        tNode.SetNode(trc, nCount);
        m_GridList.append(tNode);
    }

public:
    ~GridData() {
        m_GridList.clear();
    }
    void ClearList()
    {
        m_GridList.clear();
    }
    /** 生成网格，网格按弓形排序
     * @brief CreatGrid
     * @param tDrawList 图层数据
     * @param dCellSize 网格尺寸
     */
    void CreatGrid(QList<CDraw*>& tDrawList, double dCellSize, int nUseOneGrid = 1)
    {
        if (dCellSize == 0.0) {
            return;
        }
        CRectEx tDrawRect;
        bool bFlag = false;
        //计算外边框
        foreach(CDraw * pDraw, tDrawList) {
            if (pDraw) {
                CRectEx DrawRect = pDraw->CalcRect();
                if (!bFlag)
                {
                    tDrawRect = DrawRect;
                    bFlag = true;
                }
                else
                {
                    tDrawRect.AddRect(DrawRect);
                }
            }
        }

        //对外边框进行弓形路径分割
        int nCellSize = dCellSize * DATA_UNIT;//mm转换成0.1um
        if (nUseOneGrid == 1) {
            nCellSize = tDrawRect.Width() > tDrawRect.Height() ? tDrawRect.Width() : tDrawRect.Height();
        }
        int nLineIndex = 0;
        int minX = -9000000;
        int minY = -9000000;
        int maxY = minY + nCellSize;
        int maxX = minX + nCellSize;
        while (maxY < tDrawRect.Ymax) {//Y方向从小到大遍历
            minY = nCellSize * nLineIndex + tDrawRect.Ymin;
            maxY = nCellSize * (nLineIndex + 1) + tDrawRect.Ymin;
            if (maxY > tDrawRect.Ymax) {//最后一行不整除，则减小Y方向的递加
                maxY = tDrawRect.Ymax;
            }

            //偶数行X坐标从小到大，奇数行X坐标从大到小
            if (nLineIndex % 2 == 0) {//偶数行
                int nColumnX = 0;
                while (maxX < tDrawRect.Xmax) {
                    minX = nCellSize * nColumnX + tDrawRect.Xmin;
                    maxX = nCellSize * (nColumnX + 1) + tDrawRect.Xmin;
                    if (maxX > tDrawRect.Xmax) {//最后一行不整除，则减小X方向的递加
                        maxX = tDrawRect.Xmax;
                    }
                    CRectEx curRc(minX, minY, maxX, maxY);
                    AddGridNode(curRc);
                    nColumnX++;
                }
            }
            else {//奇数行
                int nColumnX = 0;
                while (minX > tDrawRect.Xmin) {
                    maxX = tDrawRect.Xmax - nCellSize * nColumnX + tDrawRect.Xmin;
                    minX = tDrawRect.Xmax - nCellSize * (nColumnX + 1) + tDrawRect.Xmin;
                    //                    if(minX<0){
                    //                        minX = 0;
                    //                    }
                    CRectEx curRc(minX, minY, maxX, maxY);
                    AddGridNode(curRc);
                    nColumnX++;
                }
            }

            nLineIndex++;
        }
    }

    //添加曲线到网格，需要遍历网格
    void AddDrawToGridList(QList<CDraw*>& tDrawList)
    {
        foreach(auto pDraw, tDrawList) {
            bool bClose = pDraw->IsClosed();
            if (bClose == true) {
                //闭合曲线 说明两个点都是在同一个网格内，不用额外再遍历
                QPoint ptStart = pDraw->GetFirstPoint().toPoint();
                //遍历所有网格
                int nNodeCount = m_GridList.count();
                for (int i = 0; i < nNodeCount; i++) {
                    bool tIn = false;
                    tIn = m_GridList[i].ptInGridNode(ptStart);
                    if (tIn == true) {
                        GridElement tEle;
                        tEle.SetElement(pDraw, 1, 1);
                        m_GridList[i].AddElementList(tEle);
                        break;
                    }
                }
            }
            else {//非闭合曲线，首点和末点的位置存在三种情况
                QPoint ptStart = pDraw->GetFirstPoint().toPoint();
                QPoint ptEnd = pDraw->GetFirstPoint().toPoint();
                int nHeadFlag = 0;
                int nEndFlag = 0;
                //遍历所有网格
                int nNodeCount = m_GridList.count();
                for (int i = 0; i < nNodeCount; i++) {
                    bool tHeadIn = false;
                    bool tEndIn = false;
                    tHeadIn = m_GridList[i].ptInGridNode(ptStart);//判断首点是否在该网格内
                    tEndIn = m_GridList[i].ptInGridNode(ptEnd);//判断末点是否在该网格内
                    GridElement tEle;
                    if (tHeadIn == true && tEndIn == false) {
                        nHeadFlag = 1;
                        tEle.SetElement(pDraw, nHeadFlag, 0);
                        m_GridList[i].AddElementList(tEle);
                    }
                    else if (tHeadIn == false && tEndIn == true) {
                        nEndFlag = 1;
                        tEle.SetElement(pDraw, 0, nEndFlag);
                        m_GridList[i].AddElementList(tEle);
                    }
                    else if (tHeadIn == true && tEndIn == true) {
                        nHeadFlag = 1;
                        nEndFlag = 1;
                        tEle.SetElement(pDraw, nHeadFlag, nEndFlag);
                        m_GridList[i].AddElementList(tEle);
                    }

                    if (nHeadFlag == 1 && nEndFlag == 1) {
                        break;
                    }
                }
            }
        }
    }

    /**
     * @brief GetGirdIndex
     * @param ptStart 待判断的点，以点坐标算出该点所在的网格
     * @return 返回网格序号 0开始数起
     */
    int GetGirdIndex(QPoint ptStart)
    {
        int nIndex = 0;
        int nCount = m_GridList.count();
        for (int i = 0; i < nCount; i++) {
            int nRes = 0;
            nRes = m_GridList[i].CheckPointPos(ptStart);
            if (nRes == 1) {
                nIndex = i;
                break;
            }
        }

        return nIndex;
    }

    /** 查找某个点距离网格中心点最近距离的网格编号
     * @brief SearchLessLenGrid
     * @param ptStart
     * @return
     */
    int SearchLessLenGrid(QPoint ptStart)
    {
        int nIndex = 0;
        int nCount = m_GridList.count();
        int nDist = 100000000;
        for (int i = 0; i < nCount; i++) {
            int nRes = 0;
            nRes = m_GridList[i].GetCenterDist(ptStart);
            if (nDist >= nRes && m_GridList[i].getCount() != 0) {
                nDist = nRes;
                nIndex = i;
            }
        }

        return nIndex;
    }

    /** 根据输入的点坐标找出当前待排序的曲线
     * @brief GetNextSortDraw
     * @param ptStart 起始参考点，搜索完图形之后也同时更新此坐标
     * @param nNewNodeIndex 下一次搜寻所在的网格
     * @param nCurNodeIndex 输入当前待搜索网格
     * @return 返回当前获取到的图形，如果值为null表示搜索完毕
     */
    CDraw* GetNextSortDraw(MPoint& ptStart, int& nNewNodeIndex, int nCurNodeIndex)
    {
        int nPreIndex = nCurNodeIndex;
        int nNextIndex = nCurNodeIndex;
        CDraw* pDraw = nullptr;
        int nAutoDir = 1;
        int nGridNum = m_GridList.count();
        if (nGridNum == 0) {
            return pDraw;
        }
        pDraw = m_GridList[nCurNodeIndex].GetNextSortDraw(ptStart, nAutoDir);
        if (pDraw == nullptr) {//当前网格没有搜索到合适的节点，则往两个方向延伸遍历
            while (true) {
                if (nPreIndex > 0) {
                    nPreIndex--;
                }//往前延伸查找曲线
                pDraw = m_GridList[nPreIndex].GetNextSortDraw(ptStart, nAutoDir);
                if (pDraw != nullptr) {
                    break;
                }

                if (nNextIndex < nGridNum - 1) {
                    nNextIndex++;
                }//往后延伸查找曲线
                pDraw = m_GridList[nNextIndex].GetNextSortDraw(ptStart, nAutoDir);
                if (pDraw != nullptr) {
                    break;
                }

                if (nPreIndex == 0 && nNextIndex == nGridNum - 1) {
                    break;
                }
            }
        }

        if (pDraw != nullptr) {
            if (pDraw->m_nHeadGridIndex == -1 && pDraw->m_nEndGridIndex == -1) {
                //说明整条线在该网格内，并且网格内已经清除曲线数据,网格索引还在当前网格
                nNewNodeIndex = nCurNodeIndex;
            }
            else {
                if (pDraw->m_nHeadGridIndex != -1 && pDraw->m_nEndGridIndex == -1) {
                    //需要处理首点节点从网格内删除,末尾点已经删除，网格索引跳转到首点所在的位置
                    m_GridList[pDraw->m_nHeadGridIndex].removeOne(pDraw);
                    pDraw->TransDir();
                    nNewNodeIndex = pDraw->m_nHeadGridIndex;
                }
                if (pDraw->m_nHeadGridIndex == -1 && pDraw->m_nEndGridIndex != -1) {
                    //需要处理末尾点从网格内删除，首点已经删除，网格索引跳转到末尾点所在的位置
                    m_GridList[pDraw->m_nEndGridIndex].removeOne(pDraw);
                    nNewNodeIndex = pDraw->m_nEndGridIndex;
                }
                if (pDraw->m_nHeadGridIndex != -1 && pDraw->m_nEndGridIndex != -1) {
                    qDebug() << "排序异常,CSortFunc.h ,函数GetNextSortDraw";
                }
            }
            ptStart = pDraw->GetLastPoint();
        }

        return pDraw;
    }

private:
    QList<GridNode> m_GridList;//整个图形生成的网格数据
};

class SortPattern
{
public:
    SortPattern();
    ~SortPattern();

public://成员变量
    std::vector<PointNodeList> m_PatternSet;
    std::vector<int> SuccessSort;
    std::vector<int> FailSort;
    std::vector<QPoint> m_pointSet;

    int m_nSortCurveNum;//记录待排序的图元数量
public://成员函数
    //在这边增加函数，做数据导入等功能
    void ClearListData();
    void CreatSortData(QList<CDraw*>& t_SelList, int nMethod = 0);
    void SortFunc(int nMethod, QList<CDraw*>& tDrawList, QList<CDraw*>* pVisionGlueList = nullptr, QPoint curPt = QPoint(0, 0), bool bDistMode = true);
    void MatchingSort(QList<CDraw*>& tDrawList, QList<CDraw*>& m_SelList);
    int CalDist(QPoint pt1, QPoint pt2);
    //返回线段索引，参数2标记是首点还是末点
    int GetStartPoint(QList<CDraw*>* pVisionGlueList, int& nPosition);
    //指定计算参考点  以及选用 最远或最近的 模式
    int GetStartPoint(QPoint ptRef, bool distMode, QList<CDraw*>* pVisionGlueList, int& nPosition);

    //最短空走
    void MostShortPath(QList<CDraw*>& tDrawList);
    std::vector<PointNodeList> inclusionFunc(std::vector<PointNodeList> PatternSet);
    std::vector<PointNode> LeftToRight(std::vector<PointNode> PointSet);
    std::vector<PointNode> RightToLeft(std::vector<PointNode> PointSet);
    std::vector<PointNode> UpToDown(std::vector<PointNode> PointSet);
    std::vector<PointNode> DownToUp(std::vector<PointNode> PointSet);

    void GridSort(std::vector<QPoint> pointSet);

    //仅仅适用于有网格走势的排序  坐标系 原点在左上角 x往右  y往下

    std::vector<int> GridBlockSort(std::vector<QPoint> pointSet, double PatternWidth, double DrawHeadX, double DrawXWidth);

    std::vector<PointNode> GridUpSideDown(std::vector<PointNode> PointSet, bool Ori);
    bool isCollinear(QPoint CurrentPoint, QPoint point1, QPoint point2);
    std::vector<int> ContinuousSort(std::vector<PatternPoints> PatternSet);

    bool PartDistSort(int firstIndex, int firstFlag, std::vector<PatternInfo> PatternSet, std::vector<int>* SortIndex, std::vector<int>* CurveFlag);

    std::list<PointNode> ListSort(std::vector<PointNodeList> PatternSet, int nSortMethod);

    PointNode getPointNode(std::vector<PointNode> pNodeList, int id);
    PointNodeList getPointNodeList(std::vector<PointNodeList> pNodeList, int id);
    double get_angle(QPoint point1, QPoint point2, QPoint pointCross);
};

#endif // CSORTFUNC_H
