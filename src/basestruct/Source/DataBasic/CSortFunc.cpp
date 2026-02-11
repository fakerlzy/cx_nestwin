#include "DataBasic/CSortFunc.h"
#include "DataBasic/CGroup.h"
#include <qmath.h>
//////////////////////////////////////////////////////////////////////////
//排序类

using namespace std;

SortPattern::SortPattern()
{
}

SortPattern::~SortPattern()
{
}

void SortPattern::MostShortPath(QList<CDraw*>& tDrawList)
{
    vector<CLineEx> lineVec;

    int nMostRowIndex = 0;//标记距离0点最近的线段 两个点其中一点距离最近
    int nMostColumnIndex = 0;
    int nMinLen = 10000;
    m_nSortCurveNum = 0;

    //把链表数据转换为数组数据，并且求出距离0点最近的曲线节点
    int nLen = tDrawList.size();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = tDrawList[i];
        Curve* pCurve = (Curve*)pDraw;
    }
}

void SortPattern::ClearListData()
{
    int nsize = m_PatternSet.size();
    for (int i = 0; i < nsize; i++)
    {
        if (m_PatternSet.at(i).Pattern.size() != 0)
        {
            m_PatternSet.at(i).Pattern.clear();
        }
    }
    m_PatternSet.clear();
}

void SortPattern::CreatSortData(QList<CDraw*>& t_SelList, int nMethod)
{
    int nLen = t_SelList.size();
    if (nLen <= 0)
    {
        ClearListData();
        return;
    }
    //因为这是从1开始的
    int nCurveIndex = 1;
    PointNodeList tNodeVec;
    MPoint tPointNode;
    ClearListData();

    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = t_SelList[i];
        Curve* pCurve = (Curve*)pDraw;
        if (pDraw->getDrawType() == DRAWTYPE_CURVE) {
            QList<MPoint> tList;
            int nPtNum = 0;
            nPtNum = pCurve->GetAllPoint(tList);
            for (int j = 0; j < nPtNum; j++) {
                tNodeVec.Pattern.push_back(tList[j]);
            }
            QPoint point = pDraw->m_DrawRect.CenterPoint();
            if (nMethod == 5)
            {
                m_pointSet.push_back(point);
            }
        }

        else if (pDraw->getDrawType() == DRAWTYPE_POINT) {
            QList<MPoint> tList;
            int nPtNum = 0;
            nPtNum = pCurve->GetAllPoint(tList);
            tNodeVec.Pattern.push_back(tList[0]);
            tNodeVec.Pattern.push_back(tList[0]);
        }
        else if (pCurve->getDrawType() == DRAWTYPE_GROUP || pCurve->getDrawType() == DRAWTYPE_PIECE) {
            tPointNode.setX(pCurve->m_DrawRect.Xmin); //这里专门传群组外框的点集
            tPointNode.setY(pCurve->m_DrawRect.Ymin);
            tNodeVec.Pattern.push_back(tPointNode);
            tPointNode.setX(pCurve->m_DrawRect.Xmax);
            tPointNode.setY(pCurve->m_DrawRect.Ymin);
            tNodeVec.Pattern.push_back(tPointNode);
            tPointNode.setX(pCurve->m_DrawRect.Xmax);
            tPointNode.setY(pCurve->m_DrawRect.Ymax);
            tNodeVec.Pattern.push_back(tPointNode);
            tPointNode.setX(pCurve->m_DrawRect.Xmin);
            tPointNode.setY(pCurve->m_DrawRect.Ymax);
            tNodeVec.Pattern.push_back(tPointNode);

            QPoint point = pDraw->m_DrawRect.CenterPoint();
            if (nMethod == 5)
            {
                m_pointSet.push_back(point);
            }
        }

        tNodeVec.id = nCurveIndex;
        tNodeVec.fatherid = -1;
        tNodeVec.subsetid = vector<int>();
        tNodeVec.tDraw = pDraw;
        m_PatternSet.push_back(tNodeVec);//把单个图形 加入数组，这里就是了 ok
        tNodeVec.Pattern.clear();
        nCurveIndex++;
    }
}

//可以了 试一下 好
void SortPattern::SortFunc(int nMethod, QList<CDraw*>& tDrawList, QList<CDraw*>* pVisionGlueList, QPoint curPt, bool bDistMode)
{
    int nPosition = 1;
    int nNode = 0;

    int nSize = 0;
    int nCurveW = 0;
    int nLen = tDrawList.size();
    if (nLen == 0)
        return;
    if (true)
    {
        if (tDrawList[0]->getDrawType() == DRAWTYPE_GROUP || tDrawList[0]->getDrawType() == DRAWTYPE_PIECE)
        {
            CDraw* pGroup = (tDrawList[0]);
            nCurveW = pGroup->m_DrawRect.Width();//群组外框宽度
            int nCurveH = pGroup->m_DrawRect.Height();
            nSize = nCurveW <= nCurveH ? nCurveW : nCurveH;
        }
    }
    if (nMethod < 6)
    {
        if (nMethod == 4)
            nNode = GetStartPoint(&tDrawList, nPosition);

        CreatSortData(tDrawList, nMethod);//
    }
    else if (nMethod == 6)//单模板
    {
        //CreatSortData(m_CadMgr.m_VisionGlueList);//这个是点胶图形线段
    }
    else if (nMethod == 7 || nMethod == 8)//
    {
        nNode = GetStartPoint(pVisionGlueList, nPosition);//距离中心点最远距离
        CreatSortData(*pVisionGlueList);
    }
    else if (nMethod == 9)
    {
        //可以随便选点看效果 稍等
        nNode = GetStartPoint(curPt, bDistMode, pVisionGlueList, nPosition);
        CreatSortData(*pVisionGlueList);
    }
    m_PatternSet = inclusionFunc(m_PatternSet);

    if (nMethod == 4)
    {
        vector<PatternInfo> PatternSet;

        //vector<VsPoint> pointSet;
        for (int i = 0; i < m_PatternSet.size(); i++)
        {
            //pointSet.push_back({ m_PatternSet[i].Pattern[0].x, m_PatternSet[i].Pattern[0].y });

            PatternInfo Pinfo;

            Pinfo.id = i;
            //坐标头
            Pinfo.headPoint = m_PatternSet[i].Pattern[0].toPoint();
            //坐标尾
            Pinfo.tailPoint = m_PatternSet[i].Pattern[m_PatternSet[i].Pattern.size() - 1].toPoint();

            PatternSet.push_back(Pinfo);
        }

        //线段排序结果
        vector<int> SortResult;
        //对应线段的起始点  1是头开始  2是尾开始  第一个参数表示内部点胶线图形的索引吗 比如有5条点胶线，我需要把第三条 末尾点作为起点就传2，2
        //是的 了解，那我等会把这个功能加上来
        vector<int> SortFlag;

        PartDistSort(nNode, nPosition, PatternSet, &SortResult, &SortFlag);
        tDrawList.clear();
        //这个for循环调试看看
        for (int i = 0; i < SortResult.size(); i++)
        {
            //cout << SortResult[i] << "   " << SortFlag[i] << endl;
            //1是头
            if (SortFlag[i] == 1)
            {
                tDrawList.append(m_PatternSet.at(SortResult[i]).tDraw);
            }
            else//这样就对了 是 这个也对的 我们这样做测试，就是把那条第二号线别删除，和下边那部分不删除，其他删掉，看看啥结果 我来编辑图形 稍等
            {
                //先翻转加工顺序后加入 5和6好像没有翻转顺序 是啊
                Curve* pCurve = (Curve*)m_PatternSet.at(SortResult[i]).tDraw;
                pCurve->TransDir();
                tDrawList.append(m_PatternSet.at(SortResult[i]).tDraw);
            }
        }
    }
    else if (nMethod == 5)
    {
    }
    else if (nMethod == 6)
    {
    }
    else if (nMethod == 7)//
    {
    }
    else if (nMethod == 8 || nMethod == 9)//内部轮廓最短路径排序
    {
        vector<PatternInfo> PatternSet;

        //vector<VsPoint> pointSet;
        for (uint i = 0; i < m_PatternSet.size(); i++)
        {
            //pointSet.push_back({ m_PatternSet[i].Pattern[0].x, m_PatternSet[i].Pattern[0].y });

            PatternInfo Pinfo;

            Pinfo.id = i;

            if (m_PatternSet[i].Pattern.size() == 0)
                continue;
            //坐标头
            Pinfo.headPoint = m_PatternSet[i].Pattern[0].toPoint();
            //坐标尾
            Pinfo.tailPoint = m_PatternSet[i].Pattern[m_PatternSet[i].Pattern.size() - 1].toPoint();

            PatternSet.push_back(Pinfo);
        }

        //线段排序结果
        vector<int> SortResult;
        //对应线段的起始点  1是头开始  2是尾开始  第一个参数表示内部点胶线图形的索引吗 比如有5条点胶线，我需要把第三条 末尾点作为起点就传2，2
        //是的 了解，那我等会把这个功能加上来
        vector<int> SortFlag;
        if (PatternSet.size() == 0)
        {
            return;
        }

        //本来就空 是的，我在找原因看看  不是看这个  是看nNode, nPosition的生成函数 这两个值在哪里来的 我就是在看这个 这两个值我看了一下不是指针或引用，说明值是其他地方生成好的
        PartDistSort(nNode, nPosition, PatternSet, &SortResult, &SortFlag);

        pVisionGlueList->clear();
        QList<CDraw*> tGlueList;
        //这个for循环调试看看
        for (int i = 0; i < SortResult.size(); i++)
        {
            //cout << SortResult[i] << "   " << SortFlag[i] << endl;
            //1是头
            Curve* pCurve = (Curve*)m_PatternSet.at(SortResult[i]).tDraw;
            if (pCurve->getLayer() != 6) {
                tGlueList.append(m_PatternSet.at(SortResult[i]).tDraw);
            }
            else {
                if (SortFlag[i] == 1)
                {
                    pVisionGlueList->append(m_PatternSet.at(SortResult[i]).tDraw);
                }
                else//2是尾开始 好的 下了 好 看上去你的排序是正确的，我检查一下看看我这边是否有疏漏  放到第4个按钮  手画试试 好的
                {
                    //先翻转加工顺序后加入 5和6好像没有翻转顺序 是啊
                    pCurve->TransDir();
                    pVisionGlueList->append(m_PatternSet.at(SortResult[i]).tDraw);
                }
            }
        }
        foreach(auto tDraw, tGlueList) {
            pVisionGlueList->append(tDraw);
        }
        tGlueList.clear();
    }
    else//小于6
    {
        //新的函数再这边应用不？
        tDrawList.clear();
        //带包含从左往右排序
        list<PointNode> PointSetSorted = ListSort(m_PatternSet, nMethod);

        for (list<PointNode>::iterator plist = PointSetSorted.begin(); plist != PointSetSorted.end(); plist++)
        {
            PointNode tempPoint = (PointNode)*plist;
            int nIndex = tempPoint.id - 1;//我是说这个 是啊 0开始的  那之前为什么加了1 这一行吗  在导入数据那里，没有吧 我看看
            tDrawList.append(m_PatternSet.at(nIndex).tDraw);//在这边通过排序过的索引，重新添加CDraw*，就实现链表节点重组 ok
        }
    }
}

void SortPattern::MatchingSort(QList<CDraw*>& tDrawList, QList<CDraw*>& m_SelList)
{
    SortFunc(5, tDrawList);//弓形排序，排序群组

    //遍历弓形排序的结果，群组内进行最短路径排序

    m_SelList.clear();
    int nLen = tDrawList.size();
    if (nLen > 0)
    {
        for (int i = 0; i < nLen; i++) {
            CDraw* pDraw = tDrawList[i];
            if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
                CGroup* pGroup = (CGroup*)pDraw;

                auto items = pGroup->getGroupList();
                for (CDraw* tDraw : items) {
                    Curve* tCurve = (Curve*)tDraw;
                    m_SelList.append(tDraw);
                }
                pGroup->clearGroupList();

                QPoint ptRef;
                QPoint ptLast;
                if (pDraw->m_nSortIndex == 1)//如果是第一个编号
                {
                    //算出离原点最近的 这样就可以了 好的 我感觉这边已经是写好了 看看效果 但是有一个问题是 bDistMod为那是小问题  先跑跑看 好，那就设置为ture
                    ptRef = QPoint(0, 0);
                    if (m_SelList.size() != 0)
                    {
                        SortFunc(9, tDrawList, &(m_SelList), ptRef, false); //可以注释吗 截图  现在就不用了  匹配完再排的序号 那就在8号那边return就好这边就不改
                        //不用全局变量，这边就能获取到最后一个点
                        CDraw* lastDraw = m_SelList[0];
                        Curve* lastCurve = (Curve*)lastDraw;
                        if (lastCurve->GetEleListCount() > 0)
                            ptLast = lastCurve->last()->GetLastPoint().toPoint();
                        else
                            ptLast = QPoint(0, 0);
                    }
                }
                else
                {
                    //当前点为上一个群组的末尾点,距离末尾点最近的作为起始点
                    if (m_SelList.size() != 0)
                    {
                        SortFunc(9, tDrawList, &(m_SelList), ptLast, false); //可以注释吗 截图  现在就不用了  匹配完再排的序号 那就在8号那边return就好这边就不改
                    }
                }

                int nAddIndex = m_SelList.size();
                for (int k = 0; k < nAddIndex; k++) {
                    CDraw* tDraw = m_SelList[k];
                    pGroup->appendGroupItem(tDraw);
                }
                m_SelList.clear();
            }
        }
    }
}

int SortPattern::CalDist(QPoint pt1, QPoint pt2)
{
    return (int)(qSqrt((pt1.x() - pt2.x()) * (pt1.x() - pt2.x()) + (pt1.y() - pt2.y()) * (pt1.y() - pt2.y())));
}

//返回线段索引，参数2标记是首点还是末点
int SortPattern::GetStartPoint(QList<CDraw*>* pVisionGlueList, int& nPosition)
{
    //遍历链表找出距离框中心最长的距离
    int nLen = pVisionGlueList->size();
    CRectEx tRect;
    bool bFlag = false;
    QPoint* ptCurNode = new  QPoint[nLen];//收集图形内的端点
    QPoint* ptNextNode = new  QPoint[nLen];//收集图形内的端点
    Curve* pArrCurve[5000];
    double* curMaxLen = new double[nLen];
    double* nextMaxLen = new double[nLen];
    double  dCurMax = 0;
    double  dNextMax = 0;
    int nCurMaxIndex[50] = { 0 };//存放最大距离有重复多条时，依次存放
    int nNextMaxIndex[50] = { 0 };
    int nCurSame = 0;//记录相同长度的数量
    int nNextSame = 0;
    int nNode = 0;
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = (*pVisionGlueList)[i];
        Curve* pCurve = (Curve*)pDraw;
        QList<MPoint> ptList;
        pCurve->GetAllPoint(ptList);
        if (ptList.count() <= 1) {
            continue;
        }
        QPoint curPt = pCurve->GetFirstPoint().toPoint();
        QPoint nextPt = pCurve->GetLastPoint().toPoint();
        ptCurNode[nNode] = curPt;
        ptNextNode[nNode] = nextPt;
        pArrCurve[nNode] = pCurve;
        nNode++;
        if (nNode == pVisionGlueList->size())
            break;
        if (pDraw)
        {
            CRectEx DrawRect = pDraw->CalcRect();

            if (!bFlag)
            {
                tRect = DrawRect;
                bFlag = true;
            }
            else
            {
                tRect.AddRect(DrawRect);
            }
        }
    }

    QPoint cenPt = tRect.CenterPoint();
    for (int i = 0; i < nNode; i++)//算出距离中心点的距离
    {
        int tdist;// = CalDist(cenPt, ptCurNode[i]);
        tdist = CadMath::dist(SDPoint(cenPt.x(), cenPt.y()), SDPoint(ptCurNode[i].x(), ptCurNode[i].y()));
        curMaxLen[i] = tdist;
        if (curMaxLen[i] > dCurMax)//一找到新的较大值，则清空重复记录
        {
            dCurMax = curMaxLen[i];
            nCurSame = 0;
            memset(nCurMaxIndex, 0, sizeof(int) * 10);//出现新的最大值则清空它
            nCurMaxIndex[nCurSame] = i;
            nCurSame++;
        }
        else if (curMaxLen[i] == dCurMax)//记录重复多个最大距离
        {
            nCurMaxIndex[nCurSame] = i;
            nCurSame++;
        }
        //tdist = CalDist(cenPt, ptNextNode[i]);
        tdist = CadMath::dist(SDPoint(cenPt.x(), cenPt.y()), SDPoint(ptNextNode[i].x(), ptNextNode[i].y()));
        nextMaxLen[i] = tdist;
        if (nextMaxLen[i] > dNextMax)
        {
            dNextMax = nextMaxLen[i];
            nNextSame = 0;
            memset(nNextMaxIndex, 0, sizeof(int) * 10);
            nNextMaxIndex[nNextSame] = i;
            nNextSame++;
        }
        else if (nextMaxLen[i] == dNextMax)
        {
            nNextMaxIndex[nNextSame] = i;
            nNextSame++;
        }
    }
    //完成计算中心分别到图元起点和图元末尾的最大距离
    if (dCurMax != dNextMax)
    {
        if (dCurMax > dNextMax)
        {
            if (nCurSame == 1)
            {
                nNode = nCurMaxIndex[nCurSame - 1];
            }
            else if (nCurSame > 1)
            {
                double dZeroDist = 10000;
                //比较点的X Y的值，值小的做为起点
                for (int i = 0; i < nCurSame; i++)
                {
                    int tNode = nCurMaxIndex[i];
                    double tdist = CalDist(ptCurNode[tNode], QPoint(tRect.Xmin, tRect.Ymin));
                    if (tdist < dZeroDist)
                    {
                        nNode = tNode;
                        dZeroDist = tdist;
                    }
                }
            }
            nPosition = 1;
        }
        else if (dCurMax < dNextMax)
        {
            if (nNextSame == 1)
            {
                nNode = nNextMaxIndex[nNextSame - 1];
            }
            else if (nNextSame > 1)
            {
                double dZeroDist = 10000;
                //比较点的X Y的值，值小的做为起点
                for (int i = 0; i < nNextSame; i++)
                {
                    int tNode = nNextMaxIndex[i];
                    double tdist = CalDist(ptNextNode[tNode], QPoint(tRect.Xmin, tRect.Ymin));
                    if (tdist < dZeroDist)
                    {
                        nNode = tNode;
                        dZeroDist = tdist;
                    }
                }
            }
            nPosition = 2;
        }
    }
    else if (dCurMax == dNextMax)
    {
        //查看是否是同一曲线的
        if (nCurSame == 1 && nNextSame == 1)
        {
            int nCurNode = nCurMaxIndex[nCurSame - 1];
            int nNextNode = nNextMaxIndex[nNextSame - 1];
            if (nCurNode == nNextSame)
                nNode = nCurNode;
            else
            {
                double tcurdist = CalDist(ptCurNode[nCurNode], QPoint(tRect.Xmin, tRect.Ymin));
                double tnextdist = CalDist(ptNextNode[nCurNode], QPoint(tRect.Xmin, tRect.Ymin));
                if (tcurdist < tnextdist)
                {
                    nNode = nCurNode;
                    nPosition = 1;
                }
                else
                {
                    nNode = nNextNode;
                    nPosition = 2;
                }
            }
        }
        else
        {
            double dZeroDist = 10000;
            //比较点的X Y的值，值小的做为起点
            for (int i = 0; i < nCurSame; i++)
            {
                int tNode = nCurMaxIndex[i];
                double tdist = CalDist(ptCurNode[tNode], QPoint(tRect.Xmin, tRect.Ymin));
                if (tdist < dZeroDist)
                {
                    nNode = tNode;
                    dZeroDist = tdist;
                    nPosition = 1;
                }
            }
            for (int i = 0; i < nNextSame; i++)
            {
                int tNode = nNextMaxIndex[i];
                double tdist = CalDist(ptNextNode[tNode], QPoint(tRect.Xmin, tRect.Ymin));
                if (tdist < dZeroDist)
                {
                    nNode = tNode;
                    dZeroDist = tdist;
                    nPosition = 2;
                }
            }
        }
    }

    return nNode;
}

//指定计算参考点  以及选用 最远或最近的 模式
int SortPattern::GetStartPoint(QPoint ptRef, bool distMode, QList<CDraw*>* pVisionGlueList, int& nPosition)
{
    //ptRef 替换 中心点 好的
    //遍历链表找出距离框中心最长的距离
    CRectEx tRect;
    bool bFlag = false;
    MPoint ptCurNode[500];//收集图形内的端点
    MPoint ptNextNode[500];//收集图形内的端点
    Curve* pArrCurve[500];
    double  curMaxLen[500] = { 0 };
    double  nextMaxLen[500] = { 0 };
    double  dCurMax = 0;
    double  dNextMax = 0;
    int nCurMaxIndex[50] = { 0 };//存放最大距离有重复多条时，依次存放
    int nNextMaxIndex[50] = { 0 };
    int nCurSame = 0;//记录相同长度的数量
    int nNextSame = 0;
    int nNode = 0;
    int nLen = pVisionGlueList->size();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = (*pVisionGlueList)[i];
        Curve* pCurve = (Curve*)pDraw;
        QList<MPoint> ptList;
        pCurve->GetAllPoint(ptList);
        MPoint curPt = ptList[0];
        MPoint nextPt = ptList[1];
        ptCurNode[nNode] = curPt;
        ptNextNode[nNode] = nextPt;
        pArrCurve[nNode] = pCurve;
        nNode++;
        if (nNode == pVisionGlueList->size())
            break;
        if (pDraw)
        {
            CRectEx DrawRect = pDraw->CalcRect();

            if (!bFlag)
            {
                tRect = DrawRect;
                bFlag = true;
            }
            else
            {
                tRect.AddRect(DrawRect);
            }
        }
    }

    //下面是算最远的 方便加上算最近的吗 好的 我加一个模式
    QPoint cenPt = ptRef;
    if (distMode == true)
    {
        for (int i = 0; i < nNode; i++)//算出距离中心点的距离
        {
            curMaxLen[i] = CalDist(cenPt, ptCurNode[i].toPoint());
            if (curMaxLen[i] > dCurMax)//一找到新的较大值，则清空重复记录
            {
                dCurMax = curMaxLen[i];
                nCurSame = 0;
                memset(nCurMaxIndex, 0, sizeof(int) * 10);//出现新的最大值则清空它
                nCurMaxIndex[nCurSame] = i;
                nCurSame++;
            }
            else if (curMaxLen[i] == dCurMax)//记录重复多个最大距离
            {
                nCurMaxIndex[nCurSame] = i;
                nCurSame++;
            }
            nextMaxLen[i] = CalDist(cenPt, ptNextNode[i].toPoint());
            if (nextMaxLen[i] > dNextMax)
            {
                dNextMax = nextMaxLen[i];
                nNextSame = 0;
                memset(nNextMaxIndex, 0, sizeof(int) * 10);
                nNextMaxIndex[nNextSame] = i;
                nNextSame++;
            }
            else if (nextMaxLen[i] == dNextMax)
            {
                nNextMaxIndex[nNextSame] = i;
                nNextSame++;
            }
        }
        //完成计算中心分别到图元起点和图元末尾的最大距离
        if (dCurMax != dNextMax)
        {
            if (dCurMax > dNextMax)
            {
                if (nCurSame == 1)
                {
                    nNode = nCurMaxIndex[nCurSame - 1];
                }
                else if (nCurSame > 1)
                {
                    double dZeroDist = 10000;
                    //比较点的X Y的值，值小的做为起点
                    for (int i = 0; i < nCurSame; i++)
                    {
                        int tNode = nCurMaxIndex[i];
                        double tdist = CalDist(ptCurNode[tNode].toPoint(), QPoint(tRect.Xmin, tRect.Ymin));
                        if (tdist < dZeroDist)
                        {
                            nNode = tNode;
                            dZeroDist = tdist;
                        }
                    }
                }
                nPosition = 1;
            }
            else if (dCurMax < dNextMax)
            {
                if (nNextSame == 1)
                {
                    nNode = nNextMaxIndex[nNextSame - 1];
                }
                else if (nNextSame > 1)
                {
                    double dZeroDist = 10000;
                    //比较点的X Y的值，值小的做为起点
                    for (int i = 0; i < nNextSame; i++)
                    {
                        int tNode = nNextMaxIndex[i];
                        double tdist = CalDist(ptNextNode[tNode].toPoint(), QPoint(tRect.Xmin, tRect.Ymin));
                        if (tdist < dZeroDist)
                        {
                            nNode = tNode;
                            dZeroDist = tdist;
                        }
                    }
                }
                nPosition = 2;
            }
        }
        else if (dCurMax == dNextMax)
        {
            //查看是否是同一曲线的
            if (nCurSame == 1 && nNextSame == 1)
            {
                int nCurNode = nCurMaxIndex[nCurSame - 1];
                int nNextNode = nNextMaxIndex[nNextSame - 1];
                if (nCurNode == nNextSame)
                    nNode = nCurNode;
                else
                {
                    double tcurdist = CalDist(ptCurNode[nCurNode].toPoint(), QPoint(tRect.Xmin, tRect.Ymin));
                    double tnextdist = CalDist(ptNextNode[nCurNode].toPoint(), QPoint(tRect.Xmin, tRect.Ymin));
                    if (tcurdist < tnextdist)
                    {
                        nNode = nCurNode;
                        nPosition = 1;
                    }
                    else
                    {
                        nNode = nNextNode;
                        nPosition = 2;
                    }
                }
            }
            else
            {
                double dZeroDist = 10000;
                //比较点的X Y的值，值小的做为起点
                for (int i = 0; i < nCurSame; i++)
                {
                    int tNode = nCurMaxIndex[i];
                    double tdist = CalDist(ptCurNode[tNode].toPoint(), QPoint(tRect.Xmin, tRect.Ymin));
                    if (tdist < dZeroDist)
                    {
                        nNode = tNode;
                        dZeroDist = tdist;
                        nPosition = 1;
                    }
                }
                for (int i = 0; i < nNextSame; i++)
                {
                    int tNode = nNextMaxIndex[i];
                    double tdist = CalDist(ptNextNode[tNode].toPoint(), QPoint(tRect.Xmin, tRect.Ymin));
                    if (tdist < dZeroDist)
                    {
                        nNode = tNode;
                        dZeroDist = tdist;
                        nPosition = 2;
                    }
                }
            }
        }
    }
    else if (distMode == false)
    {
        dCurMax = 10000;
        dNextMax = 10000;
        for (int i = 0; i < nNode; i++)//算出距离中心点的距离
        {
            curMaxLen[i] = CalDist(cenPt, ptCurNode[i].toPoint());
            if (curMaxLen[i] < dCurMax)//一找到新的较大值，则清空重复记录
            {
                dCurMax = curMaxLen[i];
                nCurSame = 0;
                memset(nCurMaxIndex, 0, sizeof(int) * 10);//出现新的最大值则清空它
                nCurMaxIndex[nCurSame] = i;
                nCurSame++;
            }
            else if (curMaxLen[i] == dCurMax)//记录重复多个最大距离
            {
                nCurMaxIndex[nCurSame] = i;
                nCurSame++;
            }
            nextMaxLen[i] = CalDist(cenPt, ptNextNode[i].toPoint());
            if (nextMaxLen[i] < dNextMax)
            {
                dNextMax = nextMaxLen[i];
                nNextSame = 0;
                memset(nNextMaxIndex, 0, sizeof(int) * 10);
                nNextMaxIndex[nNextSame] = i;
                nNextSame++;
            }
            else if (nextMaxLen[i] == dNextMax)
            {
                nNextMaxIndex[nNextSame] = i;
                nNextSame++;
            }
        }
        //完成计算中心分别到图元起点和图元末尾的最大距离
        if (dCurMax != dNextMax)
        {
            if (dCurMax < dNextMax)
            {
                if (nCurSame == 1)
                {
                    nNode = nCurMaxIndex[nCurSame - 1];
                }
                else if (nCurSame > 1)
                {
                    double dZeroDist = 10000;
                    //比较点的X Y的值，值小的做为起点
                    for (int i = 0; i < nCurSame; i++)
                    {
                        int tNode = nCurMaxIndex[i];
                        double tdist = CalDist(ptCurNode[tNode].toPoint(), QPoint(tRect.Xmin, tRect.Ymin));
                        if (tdist < dZeroDist)
                        {
                            nNode = tNode;
                            dZeroDist = tdist;
                        }
                    }
                }
                nPosition = 1;
            }
            else if (dCurMax > dNextMax)
            {
                if (nNextSame == 1)
                {
                    nNode = nNextMaxIndex[nNextSame - 1];
                }
                else if (nNextSame > 1)
                {
                    double dZeroDist = 10000;
                    //比较点的X Y的值，值小的做为起点
                    for (int i = 0; i < nNextSame; i++)
                    {
                        int tNode = nNextMaxIndex[i];
                        double tdist = CalDist(ptNextNode[tNode].toPoint(), QPoint(tRect.Xmin, tRect.Ymin));
                        if (tdist < dZeroDist)
                        {
                            nNode = tNode;
                            dZeroDist = tdist;
                        }
                    }
                }
                nPosition = 2;
            }
        }
        else if (dCurMax == dNextMax)
        {
            //查看是否是同一曲线的
            if (nCurSame == 1 && nNextSame == 1)
            {
                int nCurNode = nCurMaxIndex[nCurSame - 1];
                int nNextNode = nNextMaxIndex[nNextSame - 1];
                if (nCurNode == nNextSame)
                    nNode = nCurNode;
                else
                {
                    double tcurdist = CalDist(ptCurNode[nCurNode].toPoint(), QPoint(tRect.Xmin, tRect.Ymin));
                    double tnextdist = CalDist(ptNextNode[nCurNode].toPoint(), QPoint(tRect.Xmin, tRect.Ymin));
                    if (tcurdist < tnextdist)
                    {
                        nNode = nCurNode;
                        nPosition = 1;
                    }
                    else
                    {
                        nNode = nNextNode;
                        nPosition = 2;
                    }
                }
            }
            else
            {
                double dZeroDist = 10000;
                //比较点的X Y的值，值小的做为起点
                for (int i = 0; i < nCurSame; i++)
                {
                    int tNode = nCurMaxIndex[i];
                    double tdist = CalDist(ptCurNode[tNode].toPoint(), QPoint(tRect.Xmin, tRect.Ymin));
                    if (tdist < dZeroDist)
                    {
                        nNode = tNode;
                        dZeroDist = tdist;
                        nPosition = 1;
                    }
                }
                for (int i = 0; i < nNextSame; i++)
                {
                    int tNode = nNextMaxIndex[i];
                    double tdist = CalDist(ptNextNode[tNode].toPoint(), QPoint(tRect.Xmin, tRect.Ymin));
                    if (tdist < dZeroDist)
                    {
                        nNode = tNode;
                        dZeroDist = tdist;
                        nPosition = 2;
                    }
                }
            }
        }
    }
    return nNode;
}

vector<PointNodeList> SortPattern::inclusionFunc(vector<PointNodeList> PatternSet)
{
    if (PatternSet.size() < 1) {
        return vector<PointNodeList>();
    }
    if (PatternSet.size() == 1) {
        return PatternSet;
    }
    //所有矩形一对一比较，判断是否包含于图形内
    for (int i = 0; i < PatternSet.size(); i++)
    {
        //当前矩形
        vector<MPoint> CurrentRectangle = PatternSet[i].Pattern;

        //与其它矩形比较
        for (int j = 0; j < PatternSet.size(); j++)
        {
            //自己和自己不用比较，跳过下一个
            if (i == j)
                continue;
            //如果它们的父图案的id不一样，不是在同一层的，不进行比较，跳过
            if (PatternSet[i].fatherid != PatternSet[j].fatherid)
                continue;

            vector<MPoint> TempRectangle = PatternSet[j].Pattern;

            bool isInner = true;
            for (int c = 0; c < CurrentRectangle.size(); c++)
            {
                MPoint CurrCPoint = CurrentRectangle[c];
                double angleSum = 0;

                for (int t = 0; t < TempRectangle.size(); t++)
                {
                    MPoint TempCPoint = TempRectangle[t];

                    MPoint TempNPoint;
                    if (t + 1 == TempRectangle.size())
                        TempNPoint = TempRectangle[0];
                    else
                        TempNPoint = TempRectangle[t + 1];

                    double angle = get_angle(TempCPoint.toPoint(), TempNPoint.toPoint(), CurrCPoint.toPoint());
                    angleSum += angle;
                }
                if (abs(angleSum - 360.0) >= 0.001)
                {
                    //包含标志为 false 不包含
                    isInner = false;
                    break;
                }
            }

            //如果标志为true

            if (isInner)
            {
                //cout << i << " 包含于 " << j << endl;

                //把待检测矩形的id(j) 赋值给 当前矩形(i)的父图案图层id(fatherR)
                PatternSet[i].fatherid = j;
                //将当前矩形的循环 i=-1 循环重新开始遍历 做一个迭代
                i = -1;
                break;
            }
            //else
            //	cout << i << " 同级于 " << j << endl;

            //直到不再检测到有包含关系便会退出迭代，包含排序结束
        }
    }

    //ok了 听听张国荣的歌就好了 哈哈 歌还有这效果 可以介绍一下那个链表的样子吗
    //遍历所有图形，寻找自己的子图形
    for (int i = 0; i < PatternSet.size(); i++)
    {
        //当前矩形的id作为父图形id 来找属于自己的子图案
        int fatherid = PatternSet[i].id - 1;
        for (int j = 0; j < PatternSet.size(); j++)
        {
            //自己与自己不需要查询
            if (i == j)
                continue;

            //如果待查询矩形id 等于 当前矩形的父图案id 便把它加进去子图形集合
            if (PatternSet[j].fatherid == fatherid)
            {
                PatternSet[i].subsetid.push_back(PatternSet[j].id);
            }
        }
    }

    return PatternSet;
}

//从左到右
vector<PointNode> SortPattern::LeftToRight(vector<PointNode> PointSet)
{
    if (PointSet.size() < 1) {
        return vector<PointNode>();
    }
    if (PointSet.size() == 1) {
        return PointSet;
    }
    //把 x y 均为最小的点作为起始点
    PointNode FirstPoint;
    for (int i = 0; i < PointSet.size(); i++)
    {
        if (i == 0)
        {
            FirstPoint.id = PointSet[i].id;
            FirstPoint.cpoint.setX(PointSet[i].cpoint.x());
            FirstPoint.cpoint.setY(PointSet[i].cpoint.y());
        }
        else
        {
            if (PointSet[i].cpoint.x() < FirstPoint.cpoint.x())
            {
                FirstPoint.id = PointSet[i].id;
                FirstPoint.cpoint.setX(PointSet[i].cpoint.x());
                FirstPoint.cpoint.setY(PointSet[i].cpoint.y());
            }
            else if (PointSet[i].cpoint.x() == FirstPoint.cpoint.x() && PointSet[i].cpoint.y() <= FirstPoint.cpoint.y())//少了个等于
            {
                FirstPoint.id = PointSet[i].id;
                FirstPoint.cpoint.setX(PointSet[i].cpoint.x());
                FirstPoint.cpoint.setY(PointSet[i].cpoint.y());
            }
        }
    }
    //cout << "FirstPoint: " << FirstPoint.id << " (" << FirstPoint.cpoint.x << " " << FirstPoint.cpoint.y << ")  " << endl;

    //排序后的点
    vector<PointNode> PointSetSorted;
    //把第一个的点放进去
    PointSetSorted.push_back(FirstPoint);

    // 随缘法 根据较小的x和最小距离来排序
    while (true) {
        //比前一个点的x大，而且也是最小的x
        double xmin = NULL;
        //和前一个的x比较大小，它可能有同样小的x 的坐标
        for (int i = 0; i < PointSet.size(); i++)
        {
            //已经添加了的就不用判断，跳过
            bool isRepeat = false;
            for (int j = 0; j < PointSetSorted.size(); j++)
            {
                if (PointSetSorted[j].cpoint.x() == PointSet[i].cpoint.x() && PointSetSorted[j].cpoint.y() == PointSet[i].cpoint.y())
                {
                    isRepeat = true;
                    break;
                }
            }
            if (isRepeat)
                continue;

            //比已添加的最后一个大，才需要判断
            if (PointSetSorted[PointSetSorted.size() - 1].cpoint.x() <= PointSet[i].cpoint.x())
            {
                if (xmin == NULL)
                    xmin = PointSet[i].cpoint.x();

                //较大之中 找最小
                if (PointSet[i].cpoint.x() <= xmin)
                {
                    xmin = PointSet[i].cpoint.x();
                }
            }
        }

        if (xmin == NULL)
            break;

        //把最小的一个或几个坐标存起来
        vector<PointNode> Pointxmin;
        for (int i = 0; i < PointSet.size(); i++)
        {
            //已经添加了的就不用判断，跳过
            bool isRepeat = false;
            for (int j = 0; j < PointSetSorted.size(); j++)
            {
                if (PointSetSorted[j].cpoint.x() == PointSet[i].cpoint.x() && PointSetSorted[j].cpoint.y() == PointSet[i].cpoint.y())
                {
                    isRepeat = true;
                    break;
                }
            }
            if (isRepeat)
                continue;

            if (PointSet[i].cpoint.x() == xmin)
            {
                Pointxmin.push_back(PointSet[i]);
            }
        }

        //如果只有一个，那就不需要判断距离，直接赋值即可
        //如果最小坐标有好几个点，那么就用距离最小的那个 ，最小的空运行距离
        double DisMin = NULL;
        PointNode nearPoint;
        for (int i = 0; i < Pointxmin.size(); i++)
        {
            double dis = sqrt(pow(Pointxmin[i].cpoint.x() - PointSetSorted[PointSetSorted.size() - 1].cpoint.x(), 2) + pow(Pointxmin[i].cpoint.y() - PointSetSorted[PointSetSorted.size() - 1].cpoint.y(), 2));
            if (DisMin == NULL)
            {
                DisMin = dis;
                nearPoint = Pointxmin[i];
            }
            else if (dis <= DisMin)
            {
                nearPoint = Pointxmin[i];
            }
        }
        PointSetSorted.push_back(nearPoint);
    }

    if (PointSetSorted.size() != PointSet.size())
        return PointSet;
    else
        return PointSetSorted;
}

//从右到左
vector<PointNode> SortPattern::RightToLeft(vector<PointNode> PointSet)
{
    if (PointSet.size() < 1) {
        return vector<PointNode>();
    }
    if (PointSet.size() == 1) {
        return PointSet;
    }
    //把 x y 均为最大的点作为起始点
    PointNode FirstPoint;
    for (int i = 0; i < PointSet.size(); i++)
    {
        if (i == 0)
        {
            FirstPoint.id = PointSet[i].id;
            FirstPoint.cpoint.setX(PointSet[i].cpoint.x());
            FirstPoint.cpoint.setY(PointSet[i].cpoint.y());
        }
        else
        {
            if (PointSet[i].cpoint.x() > FirstPoint.cpoint.x())
            {
                FirstPoint.id = PointSet[i].id;
                FirstPoint.cpoint.setX(PointSet[i].cpoint.x());
                FirstPoint.cpoint.setY(PointSet[i].cpoint.y());
            }
            else if (PointSet[i].cpoint.x() == FirstPoint.cpoint.x() && PointSet[i].cpoint.y() <= FirstPoint.cpoint.y())
            {
                FirstPoint.id = PointSet[i].id;
                FirstPoint.cpoint.setX(PointSet[i].cpoint.x());
                FirstPoint.cpoint.setY(PointSet[i].cpoint.y());
            }
        }
    }
    //cout << "FirstPoint: " << FirstPoint.id << " (" << FirstPoint.cpoint.x << " " << FirstPoint.cpoint.y << ")  " << endl;

    //排序后的点
    vector<PointNode> PointSetSorted;
    //把第一个的点放进去
    PointSetSorted.push_back(FirstPoint);

    // 随缘法 根据较小的x和最小距离来排序
    while (true) {
        //比前一个点的x小，而且也是最大的x
        double xmax = NULL;
        //和前一个的x比较大小，它可能有同样小的x 的坐标
        for (int i = 0; i < PointSet.size(); i++)
        {
            //已经添加了的就不用判断，跳过
            bool isRepeat = false;
            for (int j = 0; j < PointSetSorted.size(); j++)
            {
                if (PointSetSorted[j].cpoint.x() == PointSet[i].cpoint.x() && PointSetSorted[j].cpoint.y() == PointSet[i].cpoint.y())
                {
                    isRepeat = true;
                    break;
                }
            }
            if (isRepeat)
                continue;

            //比已添加的最后一个小，才需要判断
            if (PointSetSorted[PointSetSorted.size() - 1].cpoint.x() >= PointSet[i].cpoint.x())
            {
                if (xmax == NULL)
                    xmax = PointSet[i].cpoint.x();

                //较小之中 找最大
                if (PointSet[i].cpoint.x() >= xmax)
                {
                    xmax = PointSet[i].cpoint.x();
                }
            }
        }

        if (xmax == NULL)
            break;

        //把最大的一个或几个坐标存起来
        vector<PointNode> Pointxmax;
        for (int i = 0; i < PointSet.size(); i++)
        {
            //已经添加了的就不用判断，跳过
            bool isRepeat = false;
            for (int j = 0; j < PointSetSorted.size(); j++)
            {
                if (PointSetSorted[j].cpoint.x() == PointSet[i].cpoint.x() && PointSetSorted[j].cpoint.y() == PointSet[i].cpoint.y())
                {
                    isRepeat = true;
                    break;
                }
            }
            if (isRepeat)
                continue;

            if (PointSet[i].cpoint.x() == xmax)
            {
                Pointxmax.push_back(PointSet[i]);
            }
        }

        //如果只有一个，那就不需要判断距离，直接赋值即可
        //如果最大坐标有好几个点，那么就用距离最小的那个 ，最小的空运行距离
        double DisMin = NULL;
        PointNode nearPoint;
        for (int i = 0; i < Pointxmax.size(); i++)
        {
            double dis = sqrt(pow(Pointxmax[i].cpoint.x() - PointSetSorted[PointSetSorted.size() - 1].cpoint.x(), 2) + pow(Pointxmax[i].cpoint.y() - PointSetSorted[PointSetSorted.size() - 1].cpoint.y(), 2));
            if (DisMin == NULL)
            {
                DisMin = dis;
                nearPoint = Pointxmax[i];
            }
            else if (dis <= DisMin)
            {
                nearPoint = Pointxmax[i];
            }
        }
        PointSetSorted.push_back(nearPoint);
    }

    if (PointSetSorted.size() != PointSet.size())
        return PointSet;
    else
        return PointSetSorted;
}

//从上到下
vector<PointNode> SortPattern::UpToDown(vector<PointNode> PointSet)
{
    if (PointSet.size() < 1) {
        return vector<PointNode>();
    }
    if (PointSet.size() == 1) {
        return PointSet;
    }
    //把 x y 均为最大的点作为起始点
    PointNode FirstPoint;
    for (int i = 0; i < PointSet.size(); i++)
    {
        if (i == 0)
        {
            FirstPoint.id = PointSet[i].id;
            FirstPoint.cpoint.setX(PointSet[i].cpoint.x());
            FirstPoint.cpoint.setY(PointSet[i].cpoint.y());
        }
        else
        {
            if (PointSet[i].cpoint.y() > FirstPoint.cpoint.y())
            {
                FirstPoint.id = PointSet[i].id;
                FirstPoint.cpoint.setX(PointSet[i].cpoint.x());
                FirstPoint.cpoint.setY(PointSet[i].cpoint.y());
            }
            else if (PointSet[i].cpoint.x() <= FirstPoint.cpoint.x() && PointSet[i].cpoint.y() == FirstPoint.cpoint.y())
            {
                FirstPoint.id = PointSet[i].id;
                FirstPoint.cpoint.setX(PointSet[i].cpoint.x());
                FirstPoint.cpoint.setY(PointSet[i].cpoint.y());
            }
        }
    }
    //cout << "FirstPoint: " << FirstPoint.id << " (" << FirstPoint.cpoint.x << " " << FirstPoint.cpoint.y << ")  " << endl;

    //排序后的点
    vector<PointNode> PointSetSorted;
    //把第一个的点放进去
    PointSetSorted.push_back(FirstPoint);

    // 随缘法 根据较大的y和最小距离来排序
    while (true) {
        //比前一个点的y小，而且也是最大的y
        double Ymax = NULL;
        //和前一个的y比较大小，它可能有同样大的y 的坐标
        for (int i = 0; i < PointSet.size(); i++)
        {
            //已经添加了的就不用判断，跳过
            bool isRepeat = false;
            for (int j = 0; j < PointSetSorted.size(); j++)
            {
                if (PointSetSorted[j].cpoint.x() == PointSet[i].cpoint.x() && PointSetSorted[j].cpoint.y() == PointSet[i].cpoint.y())
                {
                    isRepeat = true;
                    break;
                }
            }
            if (isRepeat)
                continue;

            //比已添加的最后一个小，才需要判断
            if (PointSetSorted[PointSetSorted.size() - 1].cpoint.y() >= PointSet[i].cpoint.y())
            {
                if (Ymax == NULL)
                    Ymax = PointSet[i].cpoint.y();

                //较小之中 找最大
                if (PointSet[i].cpoint.y() >= Ymax)
                {
                    Ymax = PointSet[i].cpoint.y();
                }
            }
        }

        if (Ymax == NULL)
            break;

        //把最大的一个或几个坐标存起来 4号排序  3和4 都不行好
        vector<PointNode> PointYmax;
        for (int i = 0; i < PointSet.size(); i++)
        {
            //已经添加了的就不用判断，跳过
            bool isRepeat = false;
            for (int j = 0; j < PointSetSorted.size(); j++)
            {
                if (PointSetSorted[j].cpoint.x() == PointSet[i].cpoint.x() && PointSetSorted[j].cpoint.y() == PointSet[i].cpoint.y())
                {
                    isRepeat = true;
                    break;
                }
            }
            if (isRepeat)
                continue;

            if (PointSet[i].cpoint.y() == Ymax)
            {
                PointYmax.push_back(PointSet[i]);
            }
        }

        //如果只有一个，那就不需要判断距离，直接赋值即可
        //如果最大坐标有好几个点，那么就用距离最小的那个 ，最小的空运行距离
        double DisMin = NULL;
        PointNode nearPoint;
        for (int i = 0; i < PointYmax.size(); i++)
        {
            double dis = sqrt(pow(PointYmax[i].cpoint.x() - PointSetSorted[PointSetSorted.size() - 1].cpoint.x(), 2) + pow(PointYmax[i].cpoint.y() - PointSetSorted[PointSetSorted.size() - 1].cpoint.y(), 2));
            if (DisMin == NULL)
            {
                DisMin = dis;
                nearPoint = PointYmax[i];
            }
            else if (dis <= DisMin)
            {
                nearPoint = PointYmax[i];
            }
        }
        PointSetSorted.push_back(nearPoint);
    }

    if (PointSetSorted.size() != PointSet.size())
        return PointSet;
    else
        return PointSetSorted;
}

//从下到上
vector<PointNode> SortPattern::DownToUp(vector<PointNode> PointSet)
{
    if (PointSet.size() < 1) {
        return vector<PointNode>();
    }
    if (PointSet.size() == 1) {
        return PointSet;
    }
    //把 x y 均为最小的点作为起始点
    PointNode FirstPoint;
    for (int i = 0; i < PointSet.size(); i++)
    {
        if (i == 0)
        {
            FirstPoint.id = PointSet[i].id;
            FirstPoint.cpoint.setX(PointSet[i].cpoint.x());
            FirstPoint.cpoint.setY(PointSet[i].cpoint.y());
        }
        else
        {
            if (PointSet[i].cpoint.y() < FirstPoint.cpoint.y())
            {
                FirstPoint.id = PointSet[i].id;
                FirstPoint.cpoint.setX(PointSet[i].cpoint.x());
                FirstPoint.cpoint.setY(PointSet[i].cpoint.y());
            }
            else if (PointSet[i].cpoint.x() <= FirstPoint.cpoint.x() && PointSet[i].cpoint.y() == FirstPoint.cpoint.y())
            {
                FirstPoint.id = PointSet[i].id;
                FirstPoint.cpoint.setX(PointSet[i].cpoint.x());
                FirstPoint.cpoint.setY(PointSet[i].cpoint.y());
            }
        }
    }
    //cout << "FirstPoint: " << FirstPoint.id << " (" << FirstPoint.cpoint.x << " " << FirstPoint.cpoint.y << ")  " << endl;

    //排序后的点
    vector<PointNode> PointSetSorted;
    //把第一个的点放进去
    PointSetSorted.push_back(FirstPoint);

    // while死循环迭代排序法  可以用在那个左右分类排序  它自动的去排序  直到满足条件才跳出循环  用枚举来代替人脑判断
    //另外两个排序也要改 还没改是吗？那两个？ 从左到右 从右到左
    while (true) {
        //比前一个点的y大，而且也是最小的y
        double Ymin = NULL;
        //和前一个的y比较大小，它可能有同样小的y 的坐标
        for (int i = 0; i < PointSet.size(); i++)
        {
            //已经添加了的就不用判断，跳过
            bool isRepeat = false;
            for (int j = 0; j < PointSetSorted.size(); j++)
            {
                if (PointSetSorted[j].cpoint.x() == PointSet[i].cpoint.x() && PointSetSorted[j].cpoint.y() == PointSet[i].cpoint.y())
                {
                    isRepeat = true;
                    break;
                }
            }
            if (isRepeat)
                continue;

            //比已添加的最后一个大，才需要判断
            if (PointSetSorted[PointSetSorted.size() - 1].cpoint.y() <= PointSet[i].cpoint.y())
            {
                if (Ymin == NULL)
                    Ymin = PointSet[i].cpoint.y();

                //较大之中 找最小
                if (PointSet[i].cpoint.y() <= Ymin)
                {
                    Ymin = PointSet[i].cpoint.y();
                }
            }
        }

        if (Ymin == NULL)
            break;

        //把最小的一个或几个坐标存起来
        vector<PointNode> PointYmin;
        for (int i = 0; i < PointSet.size(); i++)
        {
            //已经添加了的就不用判断，跳过
            bool isRepeat = false;
            for (int j = 0; j < PointSetSorted.size(); j++)
            {
                if (PointSetSorted[j].cpoint.x() == PointSet[i].cpoint.x() && PointSetSorted[j].cpoint.y() == PointSet[i].cpoint.y())
                {
                    isRepeat = true;
                    break;
                }
            }
            if (isRepeat)
                continue;

            if (PointSet[i].cpoint.y() == Ymin)
            {
                PointYmin.push_back(PointSet[i]);
            }
        }

        //如果只有一个，那就不需要判断距离，直接赋值即可
        //如果最小坐标有好几个点，那么就用距离最小的那个 ，最小的空运行距离
        double DisMin = NULL;
        PointNode nearPoint;
        for (int i = 0; i < PointYmin.size(); i++)
        {
            double dis = sqrt(pow(PointYmin[i].cpoint.x() - PointSetSorted[PointSetSorted.size() - 1].cpoint.x(), 2) + pow(PointYmin[i].cpoint.y() - PointSetSorted[PointSetSorted.size() - 1].cpoint.y(), 2));
            if (DisMin == NULL)
            {
                DisMin = dis;
                nearPoint = PointYmin[i];
            }
            else if (dis <= DisMin)
            {
                nearPoint = PointYmin[i];
            }
        }
        PointSetSorted.push_back(nearPoint);
    }

    if (PointSetSorted.size() != PointSet.size())
        return PointSet;
    else
        return PointSetSorted;
}

void SortPattern::GridSort(vector<QPoint> pointSet)
{
    this->SuccessSort.clear();
    this->FailSort.clear();

    vector<bool> SortSts;
    for (int i = 0; i < pointSet.size(); i++)
    {
        SortSts.push_back(false);
    }

    double minDis = 0;
    int	fIndex = 0;

    for (int i = 0; i < pointSet.size(); i++)
    {
        double dis = qSqrt(pow(pointSet[i].x() - 0, 2) + qPow(pointSet[i].y() - 0, 2));
        if (i == 0)
        {
            minDis = dis;
            fIndex = i;
        }
        else if (dis <= minDis)
        {
            minDis = dis;
            fIndex = i;
        }
    }

    SuccessSort.push_back(fIndex);
    SortSts[fIndex] = true;

    //false向下 true向上
    bool Ori = false;

    for (int i = 0; i < pointSet.size(); i++)
    {
        int CurrentIndex = SuccessSort[SuccessSort.size() - 1];
        double CurrentX = pointSet[CurrentIndex].x();
        double CurrentY = pointSet[CurrentIndex].y();

        vector<int> FindIndexs;
        for (int j = 0; j < pointSet.size(); j++)
        {
            if (SortSts[j] == true)
            {
                continue;
            }

            //求角度
            //double tmp = (CurrentY - pointSet[j].y) / (CurrentX - pointSet[j].x);
            //double deg = atan(tmp);  //弧度
            //deg = deg * (double)180 / PI;

            double angle = 0;
            if (pointSet[j].y() != CurrentY)
                angle = -1 * atan2((pointSet[j].y() - CurrentY), (pointSet[j].x() - CurrentX)) * (double)180 / PI;  //atan 无方向,atan2 有方向 （矢量）
            else if (pointSet[j].x() >= CurrentX)
                angle = 0;
            else if (pointSet[j].x() < CurrentX)
                angle = 180;

            if (Ori == false)
            {
                if (angle<-45 && angle>-135 && pointSet[CurrentIndex].y() >= CurrentY)
                {
                    FindIndexs.push_back(j);
                }
            }
            else
            {
                if (angle > 45 && angle < 135 && pointSet[CurrentIndex].y() <= CurrentY)
                {
                    FindIndexs.push_back(j);
                }
            }
        }

        if (FindIndexs.size() == 0)
        {
            vector<int> NextIndexs;
            for (int j = 0; j < pointSet.size(); j++)
            {
                if (SortSts[j] == true)
                {
                    continue;
                }

                double angle = 0;
                if (pointSet[j].y() != CurrentY)
                    angle = -1 * atan2((pointSet[j].y() - CurrentY), (pointSet[j].x() - CurrentX)) * (double)180 / PI;  //atan 无方向,atan2 有方向 （矢量）
                else if (pointSet[j].x() >= CurrentX)
                    angle = 0;
                else if (pointSet[j].x() < CurrentX)
                    angle = 180;

                if (angle > -45 && angle < 45 && pointSet[j].x() > CurrentX)
                {
                    NextIndexs.push_back(j);
                }
            }
            //结束排序
            if (NextIndexs.size() == 0)
            {
                for (int i = 0; i < SuccessSort.size(); i++)
                {
                    SuccessSort[i] = SuccessSort[i];
                }

                for (int i = 0; i < SortSts.size(); i++)
                {
                    if (SortSts[i] == false)
                    {
                        FailSort.push_back(i);
                    }
                }

                return;
            }

            double minDis = 0;
            int fIndex = 0;

            for (int j = 0; j < NextIndexs.size(); j++)
            {
                double dis = sqrt(pow(pointSet[NextIndexs[j]].x() - CurrentX, 2) + pow(pointSet[NextIndexs[j]].y() - CurrentY, 2));

                if (j == 0)
                {
                    minDis = dis;
                    fIndex = NextIndexs[j];
                }
                else if (dis <= minDis)
                {
                    minDis = dis;
                    fIndex = NextIndexs[j];
                }
            }

            SuccessSort.push_back(fIndex);
            SortSts[fIndex] = true;

            if (Ori == false)
                Ori = true;
            else
                Ori = false;
        }
        else
        {
            double  minDis = 0;
            int fIndex = 0;
            for (int j = 0; j < FindIndexs.size(); j++)
            {
                double dis = sqrt(pow(pointSet[FindIndexs[j]].x() - CurrentX, 2) + pow(pointSet[FindIndexs[j]].y() - CurrentY, 2));

                if (j == 0)
                {
                    minDis = dis;
                    fIndex = FindIndexs[j];
                }
                else if (dis <= minDis)
                {
                    minDis = dis;
                    fIndex = FindIndexs[j];
                }
            }
            SuccessSort.push_back(fIndex);
            SortSts[fIndex] = true;
        }
    }
}

//  就是这个 就是用模板的宽度   把绘图板分成很多列  每列从上往下排序
//pointSet 模板的的中心点集合   PatternWidth模板宽度  绘图板所有样品最左面的坐标 DrawHeadX,绘图板的宽 DrawXWidth
//在吗  试试看 好
//之前在最短路径的  现在没有使用 稍等
vector<int> SortPattern::GridBlockSort(vector<QPoint> pointSet, double PatternWidth, double DrawHeadX, double DrawXWidth)
{
    vector<int> SortIndex;

    int BlockNum = round(DrawXWidth / PatternWidth);

    vector<bool> OriSts;
    vector<double> BlockHeadX;
    vector<double> BlockTailX;

    bool t_bCurrentOri = false;
    for (int i = 0; i < BlockNum; i++)
    {
        //每两个改一次方向  哪怕Ori的数量多了也无妨
        //if (i % 2 == 0)
        //{
        //	OriSts.push_back(t_bCurrentOri);
        //	OriSts.push_back(t_bCurrentOri);
        //	t_bCurrentOri = !t_bCurrentOri;
        //}

        OriSts.push_back(t_bCurrentOri);

        if (t_bCurrentOri == false)
        {
            t_bCurrentOri = true;
        }
        else
        {
            t_bCurrentOri = false;
        }
        //t_bCurrentOri = !t_bCurrentOri;

        BlockHeadX.push_back(DrawHeadX + i * PatternWidth);
        if (i != BlockNum - 1)
            BlockTailX.push_back(DrawHeadX + (i + 1) * PatternWidth);
        else
            BlockTailX.push_back(DrawHeadX + DrawXWidth);
    }

    vector<vector<PointNode>> BlockPoints;

    for (int i = 0; i < BlockNum; i++)
    {
        double	CurrentHeadX = BlockHeadX[i];
        double	CurrentTailX = BlockTailX[i];
        vector<PointNode> Points;
        for (int j = 0; j < pointSet.size(); j++)
        {
            if (pointSet[j].x() >= CurrentHeadX && pointSet[j].x() <= CurrentTailX)
            {
                Points.push_back({ { pointSet[j].x(),pointSet[j].y() },j });
            }
        }
        BlockPoints.push_back(Points);
    }

    for (int i = 0; i < BlockNum; i++)
    {
        bool CurrentOriSts = OriSts[i];
        vector<PointNode> CurrentPoints = BlockPoints[i];
        vector<PointNode> result;

        result = GridUpSideDown(CurrentPoints, CurrentOriSts);

        for (int j = 0; j < result.size(); j++)
        {
            SortIndex.push_back(result[j].id);
        }
    }

    if (SortIndex.size() != pointSet.size())
    {
        vector<int> temp;
        for (int i = 0; i < pointSet.size(); i++)
        {
            temp.push_back(i);
        }
        return temp;
    }
    else
        return SortIndex;
}

vector<PointNode> SortPattern::GridUpSideDown(vector<PointNode> PointSet, bool Ori)
{
    if (PointSet.size() < 1) {
        return vector<PointNode>();
    }
    if (PointSet.size() == 1) {
        return PointSet;
    }
    //排序后的点
    vector<PointNode> PointSetSorted;

    if (Ori == false)
    {
        //把 x y 均为最大的点作为起始点
        PointNode FirstPoint;
        for (int i = 0; i < PointSet.size(); i++)
        {
            if (i == 0)
            {
                FirstPoint.id = PointSet[i].id;
                FirstPoint.cpoint.setX(PointSet[i].cpoint.x());
                FirstPoint.cpoint.setY(PointSet[i].cpoint.y());
            }
            else
            {
                if (PointSet[i].cpoint.y() < FirstPoint.cpoint.y())
                {
                    FirstPoint.id = PointSet[i].id;
                    FirstPoint.cpoint.setX(PointSet[i].cpoint.x());
                    FirstPoint.cpoint.setY(PointSet[i].cpoint.y());
                }
                else if (PointSet[i].cpoint.y() == FirstPoint.cpoint.y() && PointSet[i].cpoint.x() <= FirstPoint.cpoint.x())
                {
                    FirstPoint.id = PointSet[i].id;
                    FirstPoint.cpoint.setX(PointSet[i].cpoint.x());
                    FirstPoint.cpoint.setY(PointSet[i].cpoint.y());
                }
            }
        }
        //cout << "FirstPoint: " << FirstPoint.id << " (" << FirstPoint.cpoint.x << " " << FirstPoint.cpoint.y << ")  " << endl;

        //把第一个的点放进去
        PointSetSorted.push_back(FirstPoint);

        // 随缘法 根据较大的y和最小距离来排序
        while (true) {
            //比前一个点的y小，而且也是最大的y
            double Ymax = NULL;
            //和前一个的y比较大小，它可能有同样大的y 的坐标
            for (int i = 0; i < PointSet.size(); i++)
            {
                //已经添加了的就不用判断，跳过
                bool isRepeat = false;
                for (int j = 0; j < PointSetSorted.size(); j++)
                {
                    if (PointSetSorted[j].cpoint.x() == PointSet[i].cpoint.x() && PointSetSorted[j].cpoint.y() == PointSet[i].cpoint.y())
                    {
                        isRepeat = true;
                        break;
                    }
                }
                if (isRepeat)
                    continue;

                //比已添加的最后一个小，才需要判断
                if (PointSet[i].cpoint.y() >= PointSetSorted[PointSetSorted.size() - 1].cpoint.y())
                {
                    if (Ymax == NULL)
                        Ymax = PointSet[i].cpoint.y();

                    //较大之中 找最小
                    if (PointSet[i].cpoint.y() <= Ymax)
                    {
                        Ymax = PointSet[i].cpoint.y();
                    }
                }
            }

            if (Ymax == NULL)
                break;

            //把最大的一个或几个坐标存起来
            vector<PointNode> PointYmin;
            for (int i = 0; i < PointSet.size(); i++)
            {
                //已经添加了的就不用判断，跳过
                bool isRepeat = false;
                for (int j = 0; j < PointSetSorted.size(); j++)
                {
                    if (PointSetSorted[j].cpoint.x() == PointSet[i].cpoint.x() && PointSetSorted[j].cpoint.y() == PointSet[i].cpoint.y())
                    {
                        isRepeat = true;
                        break;
                    }
                }
                if (isRepeat)
                    continue;

                if (PointSet[i].cpoint.y() == Ymax)
                {
                    PointYmin.push_back(PointSet[i]);
                }
            }

            //如果只有一个，那就不需要判断距离，直接赋值即可
            //如果最大坐标有好几个点，那么就用距离最小的那个 ，最小的空运行距离
            double DisMin = NULL;
            PointNode nearPoint;
            for (int i = 0; i < PointYmin.size(); i++)
            {
                double dis = sqrt(pow(PointYmin[i].cpoint.x() - PointSetSorted[PointSetSorted.size() - 1].cpoint.x(), 2) + pow(PointYmin[i].cpoint.y() - PointSetSorted[PointSetSorted.size() - 1].cpoint.y(), 2));
                if (DisMin == NULL)
                {
                    DisMin = dis;
                    nearPoint = PointYmin[i];
                }
                else if (dis <= DisMin)
                {
                    nearPoint = PointYmin[i];
                }
            }
            PointSetSorted.push_back(nearPoint);
        }
    }
    else
    {
        //把 x y 均为最小的点作为起始点
        PointNode FirstPoint;
        for (int i = 0; i < PointSet.size(); i++)
        {
            if (i == 0)
            {
                FirstPoint.id = PointSet[i].id;
                FirstPoint.cpoint.setX(PointSet[i].cpoint.x());
                FirstPoint.cpoint.setY(PointSet[i].cpoint.y());
            }
            else
            {
                if (PointSet[i].cpoint.y() > FirstPoint.cpoint.y())
                {
                    FirstPoint.id = PointSet[i].id;
                    FirstPoint.cpoint.setX(PointSet[i].cpoint.x());
                    FirstPoint.cpoint.setY(PointSet[i].cpoint.y());
                }
                else if (PointSet[i].cpoint.y() == FirstPoint.cpoint.y() && PointSet[i].cpoint.x() <= FirstPoint.cpoint.x())
                {
                    FirstPoint.id = PointSet[i].id;
                    FirstPoint.cpoint.setX(PointSet[i].cpoint.x());
                    FirstPoint.cpoint.setY(PointSet[i].cpoint.y());
                }
            }
        }
        //cout << "FirstPoint: " << FirstPoint.id << " (" << FirstPoint.cpoint.x << " " << FirstPoint.cpoint.y << ")  " << endl;

        //把第一个的点放进去
        PointSetSorted.push_back(FirstPoint);

        // 随缘法 根据较小的x和最小距离来排序
        while (true) {
            //比前一个点的y大，而且也是最小的y
            double Ymin = NULL;
            //和前一个的y比较大小，它可能有同样小的y 的坐标
            for (int i = 0; i < PointSet.size(); i++)
            {
                //已经添加了的就不用判断，跳过
                bool isRepeat = false;
                for (int j = 0; j < PointSetSorted.size(); j++)
                {
                    if (PointSetSorted[j].cpoint.x() == PointSet[i].cpoint.x() && PointSetSorted[j].cpoint.y() == PointSet[i].cpoint.y())
                    {
                        isRepeat = true;
                        break;
                    }
                }
                if (isRepeat)
                    continue;

                //比已添加的最后一个小，才需要判断
                if (PointSet[i].cpoint.y() <= PointSetSorted[PointSetSorted.size() - 1].cpoint.y())
                {
                    if (Ymin == NULL)
                        Ymin = PointSet[i].cpoint.y();

                    //较小之中 找最大
                    if (PointSet[i].cpoint.y() >= Ymin)
                    {
                        Ymin = PointSet[i].cpoint.y();
                    }
                }
            }

            if (Ymin == NULL)
                break;

            //把最小的一个或几个坐标存起来
            vector<PointNode> PointYmax;
            for (int i = 0; i < PointSet.size(); i++)
            {
                //已经添加了的就不用判断，跳过
                bool isRepeat = false;
                for (int j = 0; j < PointSetSorted.size(); j++)
                {
                    if (PointSetSorted[j].cpoint.x() == PointSet[i].cpoint.x() && PointSetSorted[j].cpoint.y() == PointSet[i].cpoint.y())
                    {
                        isRepeat = true;
                        break;
                    }
                }
                if (isRepeat)
                    continue;

                if (PointSet[i].cpoint.y() == Ymin)
                {
                    PointYmax.push_back(PointSet[i]);
                }
            }

            //如果只有一个，那就不需要判断距离，直接赋值即可
            //如果最小坐标有好几个点，那么就用距离最小的那个 ，最小的空运行距离
            double DisMin = NULL;
            PointNode nearPoint;
            for (int i = 0; i < PointYmax.size(); i++)
            {
                double dis = sqrt(pow(PointYmax[i].cpoint.x() - PointSetSorted[PointSetSorted.size() - 1].cpoint.x(), 2) + pow(PointYmax[i].cpoint.y() - PointSetSorted[PointSetSorted.size() - 1].cpoint.y(), 2));
                if (DisMin == NULL)
                {
                    DisMin = dis;
                    nearPoint = PointYmax[i];
                }
                else if (dis <= DisMin)
                {
                    nearPoint = PointYmax[i];
                }
            }
            PointSetSorted.push_back(nearPoint);
        }
    }

    return PointSetSorted;
}

bool SortPattern::isCollinear(QPoint CurrentPoint, QPoint point1, QPoint point2)
{
    double dis1 = qSqrt(pow(CurrentPoint.x() - point1.x(), 2) + qPow(CurrentPoint.y() - point1.y(), 2));
    double dis2 = qSqrt(pow(CurrentPoint.x() - point2.x(), 2) + qPow(CurrentPoint.y() - point2.y(), 2));
    double dis3 = qSqrt(pow(point1.x() - point2.x(), 2) + qPow(point1.y() - point2.y(), 2));

    //双精度浮点  两个相同的数 相减不一定是0   所以要小于0.1为界限
    if (qAbs(dis1 + dis2 - dis3) <= 0.1)
    {
        return true;
    }
    else
    {
        return false;
    }
}

//这个相连线排序可以不用了
vector<int> SortPattern::ContinuousSort(vector<PatternPoints> PatternSet)
{
    for (int i = 0; i < PatternSet.size(); i++)
    {
        PatternPoints CurrentPattern = PatternSet[i];

        for (int j = 0; j < PatternSet.size(); j++)
        {
            if (CurrentPattern.id == PatternSet[j].id)
                continue;

            for (int k = 0; k < PatternSet[j].patternPoints.size() - 1; k++)
            {
                if (isCollinear(CurrentPattern.headPoint, PatternSet[j].patternPoints[k], PatternSet[j].patternPoints[k + 1]))
                {
                    for (int x = 0; x < PatternSet.size(); x++)
                    {
                        if (PatternSet[x].lastid == PatternSet[j].id)
                        {
                            PatternSet[x].lastid = -1;
                        }
                        if (PatternSet[x].nextid == CurrentPattern.id)
                        {
                            PatternSet[x].nextid = -1;
                        }
                    }
                    PatternSet[i].lastid = PatternSet[j].id;

                    PatternSet[j].nextid = CurrentPattern.id;
                }

                if (isCollinear(CurrentPattern.tailPoint, PatternSet[j].patternPoints[k], PatternSet[j].patternPoints[k + 1]))
                {
                    for (int x = 0; x < PatternSet.size(); x++)
                    {
                        if (PatternSet[x].nextid == PatternSet[j].id)
                        {
                            PatternSet[x].nextid = -1;
                        }
                        if (PatternSet[x].lastid == CurrentPattern.id)
                        {
                            PatternSet[x].lastid = -1;
                        }
                    }
                    PatternSet[i].nextid = PatternSet[j].id;
                    PatternSet[j].lastid = CurrentPattern.id;
                }
            }
        }
    }

    vector<PointNode> PointSet;
    for (int i = 0; i < PatternSet.size(); i++)
    {
        if (PatternSet[i].lastid == -1)
        {
            PointSet.push_back({ PatternSet[i].headPoint,PatternSet[i].id });
        }
    }
    vector<PointNode> PN = DownToUp(PointSet);

    vector<int> SortIndex;
    for (int i = 0; i < PN.size(); i++)
    {
        SortIndex.push_back(PN[i].id);
        PatternPoints pt = PatternSet[PN[i].id];
        while (pt.nextid != -1)
        {
            SortIndex.push_back(pt.nextid);
            pt = PatternSet[pt.nextid];
        }
    }

    for (int i = 0; i < PatternSet.size(); i++)
    {
        bool isExist = false;
        for (int j = 0; j < SortIndex.size(); j++)
        {
            if (PatternSet[i].id == SortIndex[j])
            {
                isExist = true;
                break;
            }
        }

        if (isExist == false)
            SortIndex.push_back(PatternSet[i].id);
    }

    return SortIndex;
}

bool SortPattern::PartDistSort(int firstIndex, int firstFlag, vector<PatternInfo> PatternSet, vector<int>* SortIndex, vector<int>* CurveFlag)
{
    SortIndex->push_back(firstIndex);
    CurveFlag->push_back(firstFlag);

    while (true)
    {
        double minDist = 2000000000;

        vector<int>::iterator itIndex;
        itIndex = SortIndex->begin();
        uint indexEnd = itIndex[SortIndex->size() - 1];
        vector<int>::iterator itFlag;
        itFlag = CurveFlag->begin();
        int flagEnd = itFlag[CurveFlag->size() - 1];
        //头部开始 尾部查找

        if (indexEnd < 0) {
            indexEnd = 0;
        }
        else if (indexEnd >= PatternSet.size()) {
            indexEnd = PatternSet.size() - 1;
        }
        QPoint findPoint;
        if (flagEnd == 1) {
            findPoint = PatternSet[indexEnd].tailPoint;
        }
        else {
            findPoint = PatternSet[indexEnd].headPoint;
        }

        int minIndex = 0;
        int minflag = 0;
        for (uint i = 0; i < PatternSet.size(); i++)
        {
            PatternInfo CurrentPattern = PatternSet[i];

            bool isRepeat = false;

            for (uint j = 0; j < SortIndex->size(); j++)
            {
                if (itIndex[j] == CurrentPattern.id)
                {
                    isRepeat = true;
                    break;
                }
            }
            if (isRepeat == true)
                continue;

            double dishead = sqrt(pow(findPoint.x() - CurrentPattern.headPoint.x(), 2) + pow(findPoint.y() - CurrentPattern.headPoint.y(), 2));
            double distail = sqrt(pow(findPoint.x() - CurrentPattern.tailPoint.x(), 2) + pow(findPoint.y() - CurrentPattern.tailPoint.y(), 2));

            if (dishead <= distail && dishead < minDist)
            {
                minDist = dishead;
                minIndex = i;
                minflag = 1;
            }
            else if (distail < minDist)
            {
                minDist = distail;
                minIndex = i;
                minflag = 2;
            }
        }

        SortIndex->push_back(minIndex);
        CurveFlag->push_back(minflag);

        if (SortIndex->size() >= PatternSet.size())
        {
            break;
        }
    }

    if (SortIndex->size() == PatternSet.size())
    {
        return true;
    }
    else
    {
        SortIndex->clear();
        CurveFlag->clear();
        for (uint i = 0; i < PatternSet.size(); i++)
        {
            SortIndex->push_back(i);
            CurveFlag->push_back(1);
        }
        return false;
    }

    return false;
}

list<PointNode> SortPattern::ListSort(vector<PointNodeList> PatternSet, int nSortMethod)
{
    //在迭代开始前 先确定初始条件 把父id为-1 找出来排序 然后放进去List
    vector<PointNode> MainPointSet;
    for (int i = 0; i < PatternSet.size(); i++)
    {
        if (PatternSet[i].fatherid == -1)
        {
            PointNode pnTemp = { QPoint(PatternSet[i].Pattern[0].x(), PatternSet[i].Pattern[0].y()),PatternSet[i].id };
            MainPointSet.push_back(pnTemp);
        }
    }
    //这种效果一样的吧？
    vector<PointNode> MainPointSetSorted;
    if (nSortMethod == 0)
    {
        MainPointSetSorted = LeftToRight(MainPointSet);
    }
    else if (nSortMethod == 1)
    {
        MainPointSetSorted = RightToLeft(MainPointSet);
    }
    else if (nSortMethod == 2)
    {
        MainPointSetSorted = DownToUp(MainPointSet);
    }
    else if (nSortMethod == 3)
    {
        MainPointSetSorted = UpToDown(MainPointSet);
    }

    //使用List 因为需要随机插入功能
    list<PointNode> PointSetSorted;
    for (int i = 0; i < MainPointSetSorted.size(); i++)
    {
        //cout << MainPointSetSorted[i].id << " (" << MainPointSetSorted[i].cpoint.x << " " << MainPointSetSorted[i].cpoint.y << ")  " << endl;
        PointSetSorted.push_back(MainPointSetSorted[i]);
    }

    //二叉树遍历 将每个元素的左树不断的插入到list之中
    //直到所有元素都没有子图形(其子元素已添加到list排除) list的长度不变即可退出迭代
    int listsize = PointSetSorted.size();
    while (true)
    {
        for (list<PointNode>::iterator plist = PointSetSorted.begin(); plist != PointSetSorted.end(); plist++)
        {
            PointNode tempPoint = (PointNode)*plist;
            PointNodeList tempRectangle = getPointNodeList(PatternSet, tempPoint.id);

            //如果没有子集就跳过，如果全部都没有子集 说明他们都是在同一层
            if (tempRectangle.subsetid.size() == 0)
                continue;

            vector<PointNode> SubPointSet;
            for (int i = 0; i < tempRectangle.subsetid.size(); i++)
            {
                PointNodeList subRectangle = getPointNodeList(PatternSet, tempRectangle.subsetid[i]);
                PointNode pnSub = { QPoint(subRectangle.Pattern[0].x(), subRectangle.Pattern[0].y()),subRectangle.id };

                //如果它的子图形已经添加到list之中，便可跳过
                bool isRepeat = false;
                for (list<PointNode>::iterator tlist = PointSetSorted.begin(); tlist != PointSetSorted.end(); tlist++)
                {
                    PointNode tPoint = (PointNode)*tlist;
                    if (pnSub.id == tPoint.id)
                    {
                        isRepeat = true;
                        break;
                    }
                }
                if (isRepeat == false)
                    SubPointSet.push_back(pnSub);
            }

            //如果它的子图形已经添加到list之中，便可跳过
            if (SubPointSet.size() == 0)
                continue;

            vector<PointNode> SubPointSetSorted;
            if (nSortMethod == 0)
            {
                SubPointSetSorted = LeftToRight(SubPointSet);
            }
            else if (nSortMethod == 1)
            {
                SubPointSetSorted = RightToLeft(SubPointSet);
            }
            else if (nSortMethod == 2)
            {
                SubPointSetSorted = UpToDown(SubPointSet);
            }
            else if (nSortMethod == 3)
            {
                SubPointSetSorted = DownToUp(SubPointSet);
            }

            //从当前迭代器前(当前元素) 插入已排序的子图形
            for (int i = 0; i < SubPointSetSorted.size(); i++)
            {
                PointSetSorted.insert(plist, SubPointSetSorted[i]);
            }

            //添加完后，退出当前循环，重新开始迭代，先把所有左树找出来，这里画图演示
            break;
        }

        //每一次循环 判断一次list长度 长度不变便可退出迭代
        if (listsize == PointSetSorted.size())
            break;
        else
            listsize = PointSetSorted.size();
    }
    return PointSetSorted;
}
//使用遍历id来获取矩形点集
PointNode SortPattern::getPointNode(vector<PointNode> pNode, int id)
{
    for (int i = 0; i < pNode.size(); i++)
    {
        if (pNode[i].id == id)
        {
            return pNode[i];
        }
    }
    return PointNode();
}

PointNodeList SortPattern::getPointNodeList(vector<PointNodeList> pNodeList, int id)
{
    for (int i = 0; i < pNodeList.size(); i++)
    {
        if (pNodeList[i].id == id)
        {
            return pNodeList[i];
        }
    }
    return PointNodeList();
}

//求三点的角度 范围 0 - 180  前两个是端点  第三个是角点
double SortPattern::get_angle(QPoint point1, QPoint point2, QPoint pointCross)
{
    double theta = atan2(point1.x() - pointCross.x(), point1.y() - pointCross.y()) - atan2(point2.x() - pointCross.x(), point2.y() - pointCross.y());
    if (theta > PI)
        theta -= 2 * PI;
    if (theta < -PI)
        theta += 2 * PI;

    theta = abs(theta * 180.0 / PI);
    return theta;
}