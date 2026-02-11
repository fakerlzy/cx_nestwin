#pragma once
#include "dxfBase.h"

class CMidDataOpt
{
public:
    static void			ZoomAndMoveGroup(SMidGroup* lpGroup, double duZoomValue, double duMoveX, double duMoveY);
    static void			ZoomAndMoveGroup(SMidGroup* lpGroup, double duZoomValueX, double duZoomValueY, double duMoveX, double duMoveY);

    static BOOL			GetMidGroupsRange(SMidGroup* pGroups, double& minx, double& miny, double& maxx, double& maxy);
    static BOOL			GetMidShapesRange(SMidShape* pShapes, double& minx, double& miny, double& maxx, double& maxy);
    static BOOL			GetMidLinesRange(SMidLine* pLines, double& minx, double& miny, double& maxx, double& maxy);

    static void			ExchangeXY(SMidGroup* pGroup);
    static void			MirrorMidGroups(SMidGroup* pGroupData, double duMirrorCenterx, double duMirrorCentery, BOOL bXMirror, BOOL bYMirror);

    static void			ReverseMidShape(SMidShape* pShape);
    static void			ReverseMidGroup(SMidGroup* pGroup);

    static void 		AddLineToHead(SMidLine** ppShapeChain, SMidLine* pShape);
    static void 		AddLinesToHead(SMidLine** ppShapeChain, SMidLine* pShapes);
    static void 		AddLineToTail(SMidLine** ppShapeChain, SMidLine* pShape);
    static void 		AddLinesToTail(SMidLine** ppShapeChain, SMidLine* pShapes);

    static void 		AddShapeToHead(SMidShape** ppShapeChain, SMidShape* pShape);
    static void 		AddShapesToHead(SMidShape** ppShapeChain, SMidShape* pShapes);
    static void 		AddShapeToTail(SMidShape** ppShapeChain, SMidShape* pShape);
    static void 		AddShapesToTail(SMidShape** ppShapeChain, SMidShape* pShapes);
    static BOOL			InsetShapesBeforeShape(SMidShape** pShapeHeader, SMidShape* pShapePos, SMidShape* pShapesInsert);
    static BOOL			InsetShapesAfterShape(SMidShape* pShapePos, SMidShape* pShapesInsert);

    static void 		AddGroupToHead(SMidGroup** ppShapeChain, SMidGroup* pShape);
    static void 		AddGroupsToHead(SMidGroup** ppShapeChain, SMidGroup* pShapes);
    static void 		AddGroupToTail(SMidGroup** ppShapeChain, SMidGroup* pShape);
    static void 		AddGroupsToTail(SMidGroup** ppShapeChain, SMidGroup* pShapes);

    static void			CopyMidGroups(SMidGroup* pInGroups, SMidGroup** ppOutGroups);
    static void			CopyMidGroup(SMidGroup* pInGroup, SMidGroup** ppOutGroup);
    static void			CopyMidShapes(SMidShape* pInShapes, SMidShape** ppOutShapes);
    static void			CopyMidShape(SMidShape* pInShape, SMidShape** ppOutShape);
    static void			CopyMidLines(SMidLine* pInLines, SMidLine** ppOutLines);
    static void			CopyMidLine(SMidLine* pInLine, SMidLine** ppOutLine);

    static SMidLine* NewMidLine();
    static void			DelMidLine(PSMidLine& pMidLine);
    static void			DelMidLines(PSMidLine& pMidLines);
    static SMidShape* NewMidShape();
    static void			DelMidShape(PSMidShape& pMidShape, BOOL bDelLines = TRUE);
    static void			DelMidShapes(PSMidShape& pMidShapes, BOOL bDelLines = TRUE);
    static SMidGroup* NewMidGroup();
    static void			DelMidGroup(PSMidGroup& pMidGroup, BOOL bDelShapes = TRUE, BOOL bDelLines = TRUE);
    static void			DelMidGroups(PSMidGroup& pMidGroups, BOOL bDelShapes = TRUE, BOOL bDelLines = TRUE);

    static void			RemoveMidGroup(PSMidGroup& pHeader, PSMidGroup pRemove);
    static void			RemoveMidShape(PSMidShape& pHeader, PSMidShape pRemove);
    static void			RemoveMidLine(PSMidLine& pHeader, PSMidLine pRemove);
    static UINT			CountMidGroups(PSMidGroup pHeader);
    static UINT			CountMidShapes(PSMidGroup pHeader);
    static UINT			CountMidShapes(PSMidShape pHeader);
    static UINT			CountMidLines(PSMidLine pHeader);
};
