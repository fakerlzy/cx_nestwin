//#include "pch.h"
#include "../Include/CurveOptm/midDataOut.h"

// MidDataOpt.cpp: implementation of the CMidDataOpt class.
//

//先放大缩小后再平移
void CMidDataOpt::ZoomAndMoveGroup(SMidGroup* lpGroup, double duZoomValue, double duMoveX, double duMoveY) {
    if (lpGroup) {
        SMidGroup* group = lpGroup;
        do {
            SMidShape* lpShape = group->shape;
            do {
                SMidLine* lpLine = lpShape->line;

                lpShape->smallx = lpShape->smallx * duZoomValue + duMoveX;
                lpShape->smally = lpShape->smally * duZoomValue + duMoveY;
                lpShape->bigx = lpShape->bigx * duZoomValue + duMoveX;
                lpShape->bigy = lpShape->bigy * duZoomValue + duMoveY;

                do {
                    lpLine->x1 = lpLine->x1 * duZoomValue + duMoveX;
                    lpLine->x2 = lpLine->x2 * duZoomValue + duMoveX;
                    lpLine->y1 = lpLine->y1 * duZoomValue + duMoveY;
                    lpLine->y2 = lpLine->y2 * duZoomValue + duMoveY;

                    lpLine = lpLine->next;
                } while (lpLine != lpShape->line);

                lpShape = lpShape->next;
            } while (lpShape != group->shape);

            group = group->next;
        } while (group != lpGroup);
    }
}

//先放大缩小后再平移
void CMidDataOpt::ZoomAndMoveGroup(SMidGroup* lpGroup, double duZoomValueX, double duZoomValueY, double duMoveX, double duMoveY) {
    if (lpGroup) {
        SMidGroup* group = lpGroup;
        do {
            SMidShape* lpShape = group->shape;
            do {
                SMidLine* lpLine = lpShape->line;

                lpShape->smallx = lpShape->smallx * duZoomValueX + duMoveX;
                lpShape->smally = lpShape->smally * duZoomValueY + duMoveY;
                lpShape->bigx = lpShape->bigx * duZoomValueX + duMoveX;
                lpShape->bigy = lpShape->bigy * duZoomValueY + duMoveY;

                do {
                    lpLine->x1 = lpLine->x1 * duZoomValueX + duMoveX;
                    lpLine->x2 = lpLine->x2 * duZoomValueX + duMoveX;
                    lpLine->y1 = lpLine->y1 * duZoomValueY + duMoveY;
                    lpLine->y2 = lpLine->y2 * duZoomValueY + duMoveY;

                    lpLine = lpLine->next;
                } while (lpLine != lpShape->line);

                lpShape = lpShape->next;
            } while (lpShape != group->shape);

            group = group->next;
        } while (group != lpGroup);
    }
}

BOOL CMidDataOpt::GetMidGroupsRange(SMidGroup* pGroups, double& minx, double& miny, double& maxx, double& maxy) {
    SMidGroup* pg = pGroups;

    if (pg && pg->shape && pg->shape->line) {
        minx = pg->shape->line->x1;
        miny = pg->shape->line->y1;
        maxx = pg->shape->line->x1;
        maxy = pg->shape->line->y1;
    }
    else {
        return FALSE;
    }

    while (pg) {
        double minx1, miny1, maxx1, maxy1;
        if (GetMidShapesRange(pg->shape, minx1, miny1, maxx1, maxy1)) {
            if (minx1 < minx) minx = minx1;
            if (miny1 < miny) miny = miny1;
            if (maxx1 > maxx) maxx = maxx1;
            if (maxy1 > maxy) maxy = maxy1;
        }

        pg = pg->next;
        if (pg == pGroups) {
            break;
        }
    }

    return TRUE;
}

BOOL CMidDataOpt::GetMidShapesRange(SMidShape* pShapes, double& minx, double& miny, double& maxx, double& maxy) {
    SMidShape* ps = pShapes;

    if (ps && ps->line) {
        minx = ps->line->x1;
        miny = ps->line->y1;
        maxx = ps->line->x1;
        maxy = ps->line->y1;
    }
    else {
        return FALSE;
    }

    while (ps)
    {
        double minx1, miny1, maxx1, maxy1;
        if (GetMidLinesRange(ps->line, minx1, miny1, maxx1, maxy1)) {
            ps->smallx = minx1;
            ps->smally = miny1;
            ps->bigx = maxx1;
            ps->bigy = maxy1;

            if (minx1 < minx) minx = minx1;
            if (miny1 < miny) miny = miny1;
            if (maxx1 > maxx) maxx = maxx1;
            if (maxy1 > maxy) maxy = maxy1;
        }

        ps = ps->next;
        if (ps == pShapes) {
            break;
        }
    }

    return TRUE;
}

BOOL CMidDataOpt::GetMidLinesRange(SMidLine* pLines, double& minx, double& miny, double& maxx, double& maxy) {
    SMidLine* pl = pLines;
    if (pl) {
        minx = pl->x1;
        miny = pl->y1;
        maxx = pl->x1;
        maxy = pl->y1;
    }
    else {
        return FALSE;
    }

    while (pl) {
        if (pl->x1 < minx) minx = pl->x1;
        if (pl->x1 > maxx) maxx = pl->x1;
        if (pl->x2 < minx) minx = pl->x2;
        if (pl->x2 > maxx) maxx = pl->x2;

        if (pl->y1 < miny) miny = pl->y1;
        if (pl->y1 > maxy) maxy = pl->y1;
        if (pl->y2 < miny) miny = pl->y2;
        if (pl->y2 > maxy) maxy = pl->y2;

        pl = pl->next;
        if (pl == pLines) {
            break;
        }
    }

    return TRUE;
}

void CMidDataOpt::CopyMidGroups(SMidGroup* pInGroups, SMidGroup** ppOutGroups)
{
    SMidGroup* pOutGroupHead = NewMidGroup();
    pOutGroupHead->next = pOutGroupHead;
    pOutGroupHead->prev = pOutGroupHead;

    SMidGroup* pg = pInGroups;
    do
    {
        SMidGroup* pgTmp = NewMidGroup();
        *pgTmp = *pg;
        CopyMidShapes(pg->shape, &pgTmp->shape);

        pgTmp->prev = pOutGroupHead->prev;
        pgTmp->next = pOutGroupHead;
        pOutGroupHead->prev->next = pgTmp;
        pOutGroupHead->prev = pgTmp;

        pg = pg->next;
    } while (pg != pInGroups);

    if (pOutGroupHead->next != pOutGroupHead)
    {
        *ppOutGroups = pOutGroupHead->next;
        pOutGroupHead->next->prev = pOutGroupHead->prev;
        pOutGroupHead->prev->next = pOutGroupHead->next;
    }
    else
    {
        *ppOutGroups = NULL;
    }

    DelMidGroup(pOutGroupHead);
}

void CMidDataOpt::CopyMidShapes(SMidShape* pInShapes, SMidShape** ppOutShapes)
{
    SMidShape* pOutShapeHead = NewMidShape();
    pOutShapeHead->next = pOutShapeHead;
    pOutShapeHead->prev = pOutShapeHead;

    SMidShape* ps = pInShapes;
    do
    {
        SMidShape* psTmp = NewMidShape();
        *psTmp = *ps;

        CopyMidLines(ps->line, &psTmp->line);

        psTmp->next = pOutShapeHead;
        psTmp->prev = pOutShapeHead->prev;
        pOutShapeHead->prev->next = psTmp;
        pOutShapeHead->prev = psTmp;

        ps = ps->next;
    } while (ps != pInShapes);

    if (pOutShapeHead->next != pOutShapeHead)
    {
        *ppOutShapes = pOutShapeHead->next;
        pOutShapeHead->next->prev = pOutShapeHead->prev;
        pOutShapeHead->prev->next = pOutShapeHead->next;
    }
    else
    {
        *ppOutShapes = NULL;
    }

    DelMidShape(pOutShapeHead);
}
void CMidDataOpt::CopyMidLines(SMidLine* pInLines, SMidLine** ppOutLines)
{
    SMidLine* pOutLinesHead = NewMidLine();
    pOutLinesHead->next = pOutLinesHead;
    pOutLinesHead->prev = pOutLinesHead;

    if (pInLines)
    {
        SMidLine* pl = pInLines;
        do
        {
            SMidLine* plTmp = NewMidLine();
            *plTmp = *pl;

            //插入到pOutLinesHead
            plTmp->next = pOutLinesHead;
            plTmp->prev = pOutLinesHead->prev;
            pOutLinesHead->prev->next = plTmp;
            pOutLinesHead->prev = plTmp;

            pl = pl->next;
        } while (pl != pInLines);
    }

    if (pOutLinesHead->next != pOutLinesHead)
    {
        *ppOutLines = pOutLinesHead->next;
        pOutLinesHead->next->prev = pOutLinesHead->prev;
        pOutLinesHead->prev->next = pOutLinesHead->next;
    }
    else
    {
        *ppOutLines = NULL;
    }

    DelMidLine(pOutLinesHead);
}

void CMidDataOpt::CopyMidLine(SMidLine* pInLine, SMidLine** ppOutLine)
{
    SMidLine* pl = NewMidLine();
    *pl = *pInLine;
    pl->next = pl;
    pl->prev = pl;
    *ppOutLine = pl;
}
void CMidDataOpt::CopyMidShape(SMidShape* pInShape, SMidShape** ppOutShape)
{
    SMidShape* ps = NewMidShape();
    *ps = *pInShape;
    CopyMidLines(pInShape->line, &ps->line);
    ps->next = ps;
    ps->prev = ps;
    *ppOutShape = ps;
}
void CMidDataOpt::CopyMidGroup(SMidGroup* pInGroup, SMidGroup** ppOutGroup)
{
    SMidGroup* pg = NewMidGroup();
    *pg = *pInGroup;
    pg->next = pg;
    pg->prev = pg;
    CopyMidShapes(pInGroup->shape, &pg->shape);
    *ppOutGroup = pg;
}

///在链表的尾部增加一个节点
void CMidDataOpt::AddShapeToTail(SMidShape** ppShapeChain, SMidShape* pShape)
{
    SMidShape* pShapeHead = *ppShapeChain;
    if (pShapeHead)
    {
        pShape->next = pShapeHead;
        pShape->prev = pShapeHead->prev;
        pShapeHead->prev->next = pShape;
        pShapeHead->prev = pShape;
    }
    else
    {
        pShape->next = pShape;
        pShape->prev = pShape;
        *ppShapeChain = pShape;
    }
}

///链表pShapes插入到链表ppShapeChain的尾部
void CMidDataOpt::AddShapesToTail(SMidShape** ppShapeChain, SMidShape* pShapes)
{
    SMidShape* pShapeHead = *ppShapeChain;
    SMidShape* pShapeTail;
    if (pShapeHead)
    {
        pShapeTail = pShapeHead->prev;

        pShapes->prev->next = pShapeHead;
        pShapeHead->prev = pShapes->prev;

        pShapeTail->next = pShapes;
        pShapes->prev = pShapeTail;
    }
    else
    {
        *ppShapeChain = pShapes;
    }
}

///在链表的尾部增加一个节点
void CMidDataOpt::AddGroupToTail(SMidGroup** ppShapeChain, SMidGroup* pShape)
{
    SMidGroup* pShapeHead = *ppShapeChain;
    if (pShapeHead)
    {
        pShape->next = pShapeHead;
        pShape->prev = pShapeHead->prev;
        pShapeHead->prev->next = pShape;
        pShapeHead->prev = pShape;
    }
    else
    {
        pShape->next = pShape;
        pShape->prev = pShape;
        *ppShapeChain = pShape;
    }
}

///链表pShapes插入到链表ppShapeChain的尾部
void CMidDataOpt::AddGroupsToTail(SMidGroup** ppShapeChain, SMidGroup* pShapes)
{
    SMidGroup* pShapeHead = *ppShapeChain;
    SMidGroup* pShapeTail;
    if (pShapeHead)
    {
        pShapeTail = pShapeHead->prev;

        pShapes->prev->next = pShapeHead;
        pShapeHead->prev = pShapes->prev;

        pShapeTail->next = pShapes;
        pShapes->prev = pShapeTail;
    }
    else
    {
        *ppShapeChain = pShapes;
    }
}

///在链表的尾部增加一个节点
void CMidDataOpt::AddLineToTail(SMidLine** ppShapeChain, SMidLine* pShape)
{
    SMidLine* pShapeHead = *ppShapeChain;
    if (pShapeHead)
    {
        pShape->next = pShapeHead;
        pShape->prev = pShapeHead->prev;
        pShapeHead->prev->next = pShape;
        pShapeHead->prev = pShape;
    }
    else
    {
        pShape->next = pShape;
        pShape->prev = pShape;
        *ppShapeChain = pShape;
    }
}

///链表pShapes插入到链表ppShapeChain的尾部
void CMidDataOpt::AddLinesToTail(SMidLine** ppShapeChain, SMidLine* pShapes)
{
    SMidLine* pShapeHead = *ppShapeChain;
    SMidLine* pShapeTail;
    if (pShapeHead)
    {
        pShapeTail = pShapeHead->prev;

        pShapes->prev->next = pShapeHead;
        pShapeHead->prev = pShapes->prev;

        pShapeTail->next = pShapes;
        pShapes->prev = pShapeTail;
    }
    else
    {
        *ppShapeChain = pShapes;
    }
}

///在链表的头部增加一个节点
void CMidDataOpt::AddShapeToHead(SMidShape** ppShapeChain, SMidShape* pShape)
{
    SMidShape* pShapeHead = *ppShapeChain;
    if (pShapeHead)
    {
        pShape->next = pShapeHead;
        pShape->prev = pShapeHead->prev;
        pShapeHead->prev->next = pShape;
        pShapeHead->prev = pShape;
    }
    else
    {
        pShape->next = pShape;
        pShape->prev = pShape;
    }

    *ppShapeChain = pShape;
}

///链表pShapes插入到链表ppShapeChain的头部
void CMidDataOpt::AddShapesToHead(SMidShape** ppShapeChain, SMidShape* pShapes)
{
    SMidShape* pShapeHead = *ppShapeChain;
    SMidShape* pShapeTail;
    if (pShapeHead)
    {
        pShapeTail = pShapeHead->prev;

        pShapes->prev->next = pShapeHead;
        pShapeHead->prev = pShapes->prev;

        pShapeTail->next = pShapes;
        pShapes->prev = pShapeTail;
    }

    *ppShapeChain = pShapes;
}

///在链表的头部增加一个节点
void CMidDataOpt::AddGroupToHead(SMidGroup** ppShapeChain, SMidGroup* pShape)
{
    SMidGroup* pShapeHead = *ppShapeChain;
    if (pShapeHead)
    {
        pShape->next = pShapeHead;
        pShape->prev = pShapeHead->prev;
        pShapeHead->prev->next = pShape;
        pShapeHead->prev = pShape;
    }
    else
    {
        pShape->next = pShape;
        pShape->prev = pShape;
    }
    *ppShapeChain = pShape;
}

///链表pShapes插入到链表ppShapeChain的头部
void CMidDataOpt::AddGroupsToHead(SMidGroup** ppShapeChain, SMidGroup* pShapes)
{
    SMidGroup* pShapeHead = *ppShapeChain;
    SMidGroup* pShapeTail;
    if (pShapeHead)
    {
        pShapeTail = pShapeHead->prev;

        pShapes->prev->next = pShapeHead;
        pShapeHead->prev = pShapes->prev;

        pShapeTail->next = pShapes;
        pShapes->prev = pShapeTail;
    }

    *ppShapeChain = pShapes;
}

///在链表的头部增加一个节点
void CMidDataOpt::AddLineToHead(SMidLine** ppShapeChain, SMidLine* pShape)
{
    SMidLine* pShapeHead = *ppShapeChain;
    if (pShapeHead)
    {
        pShape->next = pShapeHead;
        pShape->prev = pShapeHead->prev;
        pShapeHead->prev->next = pShape;
        pShapeHead->prev = pShape;
    }
    else
    {
        pShape->next = pShape;
        pShape->prev = pShape;
    }

    *ppShapeChain = pShape;
}

///链表pShapes插入到链表ppShapeChain的头部
void CMidDataOpt::AddLinesToHead(SMidLine** ppShapeChain, SMidLine* pShapes)
{
    SMidLine* pShapeHead = *ppShapeChain;
    SMidLine* pShapeTail;
    if (pShapeHead)
    {
        pShapeTail = pShapeHead->prev;

        pShapes->prev->next = pShapeHead;
        pShapeHead->prev = pShapes->prev;

        pShapeTail->next = pShapes;
        pShapes->prev = pShapeTail;
    }

    *ppShapeChain = pShapes;
}

///pGroup中的xy坐标互换
void CMidDataOpt::ExchangeXY(SMidGroup* pGroup)
{
    SMidGroup* pg = pGroup;
    do
    {
        double duTmp;
        SMidShape* ps = pg->shape;

        do
        {
            duTmp = ps->bigx;
            ps->bigx = ps->bigy;
            ps->bigy = duTmp;
            duTmp = ps->smallx;
            ps->smallx = ps->smally;
            ps->smally = duTmp;

            SMidLine* pl = ps->line;
            do
            {
                duTmp = pl->x1;
                pl->x1 = pl->y1;
                pl->y1 = duTmp;
                duTmp = pl->x2;
                pl->x2 = pl->y2;
                pl->y2 = duTmp;

                pl = pl->next;
            } while (pl != ps->line);

            ps = ps->next;
        } while (ps != pg->shape);
        pg = pg->next;
    } while (pg != pGroup);
}

BOOL CMidDataOpt::InsetShapesBeforeShape(SMidShape** pShapeHeader, SMidShape* pShapePos, SMidShape* pShapesInsert)
{
    if (!pShapeHeader || !pShapesInsert || !pShapePos) {
        return FALSE;
    }

    SMidShape* psPrev = pShapePos->prev;

    pShapesInsert->prev->next = pShapePos;
    pShapePos->prev = pShapesInsert->prev;
    psPrev->next = pShapesInsert;
    pShapesInsert->prev = psPrev;

    if (*pShapeHeader == pShapePos) {
        *pShapeHeader = pShapesInsert;
    }

    return TRUE;
}

BOOL CMidDataOpt::InsetShapesAfterShape(SMidShape* pShapePos, SMidShape* pShapesInsert)
{
    if (!pShapesInsert || !pShapePos) {
        return FALSE;
    }

    pShapesInsert->prev->next = pShapePos->next;
    pShapePos->next->prev = pShapesInsert->prev;
    pShapePos->next = pShapesInsert;
    pShapesInsert->prev = pShapePos;

    return TRUE;
}

void CMidDataOpt::MirrorMidGroups(SMidGroup* pGroupData, double duMirrorCenterx, double duMirrorCentery, BOOL bXMirror, BOOL bYMirror)
{
    if (!bXMirror && !bYMirror) {
        return;
    }

    if (pGroupData) {
        SMidGroup* pg = pGroupData;
        do {
            SMidShape* ps = pg->shape;
            do {
                SMidLine* pl = ps->line;
                double x = 0, y = 0;
                if (bXMirror) {
                    x = 2 * duMirrorCenterx - pl->x1;
                }
                if (bYMirror) {
                    y = 2 * duMirrorCentery - pl->y1;
                }

                ps->bigx = x;
                ps->smallx = x;
                ps->smally = y;
                ps->bigy = y;

                do {
                    if (bXMirror) {
                        pl->x1 = 2 * duMirrorCenterx - pl->x1;
                        pl->x2 = 2 * duMirrorCenterx - pl->x2;
                    }

                    if (bYMirror) {
                        pl->y1 = 2 * duMirrorCentery - pl->y1;
                        pl->y2 = 2 * duMirrorCentery - pl->y2;
                    }

                    if (pl->x2 < ps->smallx) {
                        ps->smallx = pl->x2;
                    }
                    if (pl->x2 > ps->bigx) {
                        ps->bigx = pl->x2;
                    }
                    if (pl->y2 < ps->smally) {
                        ps->smally = pl->y2;
                    }
                    if (pl->y2 > ps->bigy) {
                        ps->bigy = pl->y2;
                    }

                    pl = pl->next;
                } while (pl != ps->line);

                ps = ps->next;
            } while (ps != pg->shape);

            pg = pg->next;
        } while (pg != pGroupData);
    }
}

//翻转shape, 坐标排列顺序相反
void CMidDataOpt::ReverseMidShape(SMidShape* pShape)
{
    if (pShape && pShape->line) {
        //为了方便,创建无效的头
        SMidLine* LineHead = NewMidLine();
        LineHead->next = LineHead;
        LineHead->prev = LineHead;

        double td;
        SMidLine* prev;

        SMidLine* pl = pShape->line->prev;//指向最后一个
        pShape->line->prev = NULL; //头的前一个为空
        do {
            prev = pl->prev;
            td = pl->x1;
            pl->x1 = pl->x2;
            pl->x2 = td;

            td = pl->y1;
            pl->y1 = pl->y2;
            pl->y2 = td;

            //pl插入倒LineHead末尾
            pl->next = LineHead;
            pl->prev = LineHead->prev;
            LineHead->prev->next = pl;
            LineHead->prev = pl;

            pl = prev;
        } while (pl);

        pShape->line = LineHead->next;
        LineHead->next->prev = LineHead->prev;
        LineHead->prev->next = LineHead->next;

        DelMidLine(LineHead);
    }
}

void CMidDataOpt::ReverseMidGroup(SMidGroup* pGroup) {
    SMidGroup* pMidGroup = pGroup;
    while (pMidGroup) {
        SMidShape* pShape = pMidGroup->shape;
        while (pShape) {
            ReverseMidShape(pShape);
            pShape = pShape->next;
            if (pShape == pMidGroup->shape) {
                break;
            }
        }
        pMidGroup = pMidGroup->next;
        if (pMidGroup == pGroup) {
            break;
        }
    }
}

SMidLine* CMidDataOpt::NewMidLine() {
    return SMidLine::Instance();
}

void  CMidDataOpt::DelMidLine(PSMidLine& pMidLine) {
    if (pMidLine) {
        SMidLine::Release(pMidLine);
        pMidLine = NULL;
    }
}

void CMidDataOpt::DelMidLines(PSMidLine& pMidLines) {
    PSMidLine	pl = pMidLines;
    PSMidLine	plNext = NULL;

    pMidLines = NULL;
    if (!pl) {
        return;
    }
    if (pl->prev) {
        pl->prev->next = NULL;
    }

    while (pl) {
        plNext = pl->next;
        DelMidLine(pl);
        pl = plNext;
    }
}

SMidShape* CMidDataOpt::NewMidShape() {
    return SMidShape::Instance();
}

void CMidDataOpt::DelMidShape(PSMidShape& pMidShape, BOOL bDelLines) {
    if (pMidShape) {
        if (bDelLines) {
            DelMidLines(pMidShape->line);
        }
        SMidShape::Release(pMidShape);
        pMidShape = NULL;
    }
}
void CMidDataOpt::DelMidShapes(PSMidShape& pMidShapes, BOOL bDelLines)
{
    SMidShape* ps = pMidShapes;
    pMidShapes = NULL;
    if (ps)
    {
        SMidShape* psNext;
        ps->prev->next = NULL;
        do
        {
            psNext = ps->next;
            DelMidShape(ps, bDelLines);
            ps = psNext;
        } while (ps);
    }
}

SMidGroup* CMidDataOpt::NewMidGroup() {
    return SMidGroup::Instance();
}

void  CMidDataOpt::DelMidGroup(PSMidGroup& pMidGroup, BOOL bDelShapes, BOOL bDelLines) {
    if (pMidGroup) {
        if (bDelShapes) {
            DelMidShapes(pMidGroup->shape, bDelLines);
        }
        SMidGroup::Release(pMidGroup);
        pMidGroup = NULL;
    }
}

void CMidDataOpt::DelMidGroups(PSMidGroup& pMidGroups, BOOL bDelShapes, BOOL bDelLines) {
    SMidGroup* pGroup = pMidGroups;
    if (!pGroup) {
        return;
    }
    pMidGroups = NULL;
    if (pGroup->prev) {//断开链表头尾
        pGroup->prev->next = NULL;
    }
    while (pGroup) {
        SMidGroup* pNextGroup = pGroup->next;
        DelMidGroup(pGroup, bDelShapes, bDelLines);
        pGroup = pNextGroup;
    }
}

void CMidDataOpt::RemoveMidGroup(PSMidGroup& pHeader, PSMidGroup pRemove) {
    if (!pHeader || !pRemove) {
        return;
    }

    PSMidGroup	pFind = NULL;
    PSMidGroup	pGroup = pHeader;
    while (pGroup) {
        if (pRemove == pGroup) {
            pFind = pRemove;
            break;
        }
        pGroup = pGroup->next;
        if (pGroup == pHeader) {
            break;
        }
    }
    if (pFind) {
        if (pFind == pFind->next) {
            pHeader = NULL;
        }
        else {
            if (pFind == pHeader) {
                pHeader = pHeader->next;
            }
            pFind->prev->next = pFind->next;
            pFind->next->prev = pFind->prev;
        }
        pFind->next = pFind;
        pFind->prev = pFind;
    }
}
void CMidDataOpt::RemoveMidShape(PSMidShape& pHeader, PSMidShape pRemove) {
    if (!pHeader || !pRemove) {
        return;
    }

    PSMidShape	pFind = NULL;
    PSMidShape	pShape = pHeader;
    while (pShape) {
        if (pRemove == pShape) {
            pFind = pRemove;
            break;
        }
        pShape = pShape->next;
        if (pShape == pHeader) {
            break;
        }
    }
    if (pFind) {
        if (pFind == pFind->next) {
            pHeader = NULL;
        }
        else {
            if (pFind == pHeader) {
                pHeader = pHeader->next;
            }
            pFind->prev->next = pFind->next;
            pFind->next->prev = pFind->prev;
        }
        pFind->next = pFind;
        pFind->prev = pFind;
    }
}
void CMidDataOpt::RemoveMidLine(PSMidLine& pHeader, PSMidLine  pRemove) {
    if (!pHeader || !pRemove) {
        return;
    }

    PSMidLine	pFind = NULL;
    PSMidLine	pLine = pHeader;
    while (pLine) {
        if (pRemove == pLine) {
            pFind = pRemove;
            break;
        }
        pLine = pLine->next;
        if (pLine == pHeader) {
            break;
        }
    }
    if (pFind) {
        if (pFind == pFind->next) {
            pHeader = NULL;
        }
        else {
            if (pFind == pHeader) {
                pHeader = pHeader->next;
            }
            pFind->prev->next = pFind->next;
            pFind->next->prev = pFind->prev;
        }
        pFind->next = pFind;
        pFind->prev = pFind;
    }
}

UINT CMidDataOpt::CountMidGroups(PSMidGroup pHeader) {
    UINT		nCount = 0;
    PSMidGroup	pNext = pHeader;
    while (pNext) {
        nCount++;
        pNext = pNext->next;
        if (pNext == pHeader) {
            break;
        }
    }
    return nCount;
}
UINT CMidDataOpt::CountMidShapes(PSMidGroup pHeader) {
    UINT		nCount = 0;
    PSMidGroup	pNext = pHeader;
    while (pNext) {
        nCount += CountMidShapes(pNext->shape);
        pNext = pNext->next;
        if (pNext == pHeader) {
            break;
        }
    }
    return nCount;
}
UINT CMidDataOpt::CountMidShapes(PSMidShape pHeader) {
    UINT		nCount = 0;
    PSMidShape	pNext = pHeader;
    while (pNext) {
        nCount++;
        pNext = pNext->next;
        if (pNext == pHeader) {
            break;
        }
    }
    return nCount;
}
UINT CMidDataOpt::CountMidLines(PSMidLine pHeader) {
    UINT		nCount = 0;
    PSMidLine	pNext = pHeader;
    while (pNext) {
        nCount++;
        pNext = pNext->next;
        if (pNext == pHeader) {
            break;
        }
    }
    return nCount;
}