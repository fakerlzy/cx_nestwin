//#include "pch.h"
//#include "optimize.h"
//
//
//struct SLine {
//	PointF	p1;
//	PointF	p2;
//	BOOL	bReversed;
//	BOOL	bValid;
//	SLine(PointF& pp1, PointF& pp2) :p1(pp1), p2(pp2), bReversed(FALSE), bValid(TRUE) {}
//};
//
//static BOOL HasReversedLine(std::vector<SLine>& lines, UINT nStartPos, UINT nEndPos) {
//	BOOL	bReversed = FALSE;
//	int		m = 0;
//
//	if (nEndPos - nStartPos < lines.size() / 2) {
//		for (m = nStartPos + 1; m < nEndPos; m++) {
//			if (lines[m].bReversed) {
//				//TRACE1("反向边1: %d\n", m);
//				bReversed = TRUE;
//				break;
//			}
//		}
//	}
//	else {
//		for (m = lines.size() - 1; m > nEndPos; m--) {
//			if (lines[m].bReversed) {
//				//TRACE1("反向边2: %d\n", m);
//				bReversed = TRUE;
//				break;
//			}
//		}
//		if (!bReversed) {
//			for (m = nStartPos - 1; m >= 0; m--) {
//				if (lines[m].bReversed) {
//					//TRACE1("反向边3: %d\n", m);
//					bReversed = TRUE;
//					break;
//				}
//			}
//		}
//	}
//
//	return bReversed;
//}
//
//
//void CGKOptimizateGraphic::SmoothGraphic(CGKShapeList& shapes, float fSmoothPre)//曲线平滑
//{
//	POSITION pos = shapes.GetHeadShapePos();
//	while (pos) {
//		CGKShape* pShape = shapes.GetNextShape(pos);
//		pShape->SmoothPath(fSmoothPre);
//	}
//}
//
//void CGKOptimizateGraphic::SortByLayer(CGKShapeList& shapes, LAYER_DATA_LIST& layerData) {
//	if (layerData.size() == 0) {
//		return;
//	}
//
//	CGKShapeList* layerList = new CGKShapeList[layerData.size()];
//	POSITION		pos = shapes.GetHeadShapePos();
//	while (pos) {
//		CGKShape* pShape = shapes.GetNextShape(pos);
//		int			nLayerIndex = pShape->m_nLayerIndex;
//		if (nLayerIndex >= 0 && nLayerIndex < layerData.size()) {
//			layerList[nLayerIndex].AddTail(pShape);
//		}
//	}
//
//	shapes.RemoveAll();
//	for (int i = 0; i < layerData.size(); i++) {
//		pos = layerList[i].GetHeadShapePos();
//		while (pos) {
//			CGKShape* pCurShape = layerList[i].GetNextShape(pos);
//			shapes.AddTail(pCurShape);
//		}
//		layerList[i].RemoveAll();
//	}
//
//	delete[]layerList;
//}
//
//void CGKOptimizateGraphic::RemoveInvalidNode(CGKShapeList& shapes, double dError) {
//	PathData		pd;
//	GraphicsPath* pGP = NULL;
//	CGKShape* pShape = NULL;
//	CGKShape* pShapeNew = NULL;
//	BOOL			bClose = FALSE;
//	POSITION		pos = NULL;
//
//	pos = shapes.GetHeadShapePos();
//	while (pos) {
//		pShape = shapes.GetNextShape(pos);
//		if (!CGKShapeOpt::IsPolygon(pShape)) {
//			continue;
//		}
//
//		pGP = pShape->m_pGP->Clone();
//		pGP->GetPathData(&pd);
//		bClose = (IsClose(pd) || Equal_Point(pd.Points[0], pd.Points[pd.Count - 1]));
//		CGKShapeOpt::RemoveSamePoint(pd, dError);
//		CGKShapeOpt::RemoveMidPoint(pd);
//		pShape->m_pGP->Reset();
//		pShape->m_pGP->AddLines(pd.Points, pd.Count);
//		if (bClose) {
//			pShape->CloseShape();
//		}
//		pShape->ResetBounds();
//
//		delete pGP;
//	}
//}
//
//BOOL CGKOptimizateGraphic::IsContainPolygon(CGKShapeList& shapes) {
//	BOOL	bEnable = FALSE;
//
//	POSITION		pos = shapes.GetHeadShapePos();
//	while (pos) {
//		CGKShape* pShape = shapes.GetNextShape(pos);
//		if (CGKShapeOpt::IsPolygon(pShape)) {
//			bEnable = TRUE;
//			break;
//		}
//	}
//	return bEnable;
//}
//
//void CGKOptimizateGraphic::ExpandAndShink(CGKShapeList& shapes, double dDistance, CGKShapeList& shapesOut) {
//	POSITION	pos = NULL;
//	CGKShape* pShape = NULL;
//	CGKShape* pClone = NULL;
//	BYTE		nType;
//	RectF		rect;
//
//	shapesOut.RemoveAll();
//	pos = shapes.GetHeadShapePos();
//	while (pos) {
//		pShape = shapes.GetNextShape(pos);
//		nType = pShape->GetShapeType();
//		if (nType == EShape_Image || nType == EShape_Text) {
//			continue;
//		}
//		pClone = pShape->Clone();
//
//		if (pClone->IsEllipse(0.01)) {
//			rect = pClone->GetBounds();
//			rect.X -= dDistance;
//			rect.Y -= dDistance;
//			rect.Width += dDistance * 2;
//			rect.Height += dDistance * 2;
//			pClone->SetShapeByEllipse(rect, EPOS4_LT);
//			pClone->ResetBounds();
//		}
//		else if (pClone->IsRect()) {
//			rect = pClone->GetBounds();
//			rect.X -= dDistance;
//			rect.Y -= dDistance;
//			rect.Width += dDistance * 2;
//			rect.Height += dDistance * 2;
//			pClone->SetShapeByRect(rect, EPOS4_LT);
//			pClone->ResetBounds();
//		}
//		else {
//			CGKShapeOpt::ExpandAndShink(pClone, dDistance);
//		}
//
//		shapesOut.AddTail(pClone);
//	}
//
//}
//
///*
//多边形内缩外扩算法
//输入:多边形顶点
//条件:1.输入的相邻顶点不能相同
//	 2.输入的相邻三点不能共线
//*/
//
//void CGKOptimizateGraphic::ExpandAndShink(PathData& pd, BOOL bClose, double dDistance, PathData& pdOut) {
//	if (Equal_Zero(dDistance)) {
//		return;
//	}
//
//	std::vector<PointF>	polygon;
//	std::vector<SLine>	lines1;
//	std::vector<SLine>	lines2;
//
//	BOOL	bClockwise = FALSE;
//	int		i = 0, j = 0, m = 0;
//
//	for (i = 0; i < pd.Count - 1; i++) {
//		SLine	line(pd.Points[i], pd.Points[i + 1]);
//		lines1.push_back(line);
//		polygon.push_back(pd.Points[i]);
//	}
//	polygon.push_back(pd.Points[pd.Count - 1]);
//
//	//图形封闭但开始点与结束点不同，需要增加一个点
//	if (NotEqual_Point(pd.Points[0], pd.Points[pd.Count - 1]) && bClose) {
//		TRACE0("首尾两点不同的闭合图形\n");
//		SLine	line(pd.Points[pd.Count - 1], pd.Points[0]);
//		lines1.push_back(line);
//		polygon.push_back(pd.Points[0]);
//	}
//
//	bClockwise = CGKMath::IsConterClock(pd.Points, pd.Count);
//
//	//求平行线
//	for (i = 0; i < lines1.size(); i++) {
//		PointF	p1(0, 0), p2(0, 0);
//		if (CGKMath::ParallelLine(lines1[i].p1, lines1[i].p2, dDistance, bClockwise, p1, p2)) {
//			SLine	line(p1, p2);
//			lines2.push_back(line);
//		}
//	}
//
//	//求相邻平行线交点
//	polygon.push_back(lines2[0].p1);
//	for (i = 0; i < lines2.size() - 1; i++) {
//		PointF	p(0, 0);
//		if (CGKMath::IntersectPoint(lines2[i].p1, lines2[i].p2, lines2[i + 1].p1, lines2[i + 1].p2, p)) {
//			lines2[i].p2 = p;
//			lines2[i + 1].p1 = p;
//		}
//		else {
//			lines2[i].p2 = lines2[i + 1].p1;
//		}
//	}
//	polygon.push_back(lines2[lines2.size() - 1].p2);
//
//	if (bClose) {
//		PointF	p(0, 0);
//		if (CGKMath::IntersectPoint(lines2[lines2.size() - 1].p1, lines2[lines2.size() - 1].p2, lines2[0].p1, lines2[0].p2, p)) {
//			lines2[0].p1 = p;
//			lines2[lines2.size() - 1].p2 = p;
//		}
//		else {
//			lines2[0].p2 = lines2[lines2.size() - 1].p1;
//		}
//	}
//
//	//计算边是中反向
//	for (i = 0; i < lines2.size(); i++) {
//		double	dx1 = lines1[i].p2.X - lines1[i].p1.X;
//		double	dy1 = lines1[i].p2.Y - lines1[i].p1.Y;
//		double	dx2 = lines2[i].p2.X - lines2[i].p1.X;
//		double	dy2 = lines2[i].p2.Y - lines2[i].p1.Y;
//		if (dx1 * dx2 < 0 || dy1 * dy2 < 0) {
//			lines2[i].bReversed = TRUE;
//		}
//	}
//
//#if 1
//	//去掉重叠无效线，找到有效线段内交点
//	for (i = 0; i < lines2.size(); i++) {
//		if (!lines2[i].bValid) {
//			continue;
//		}
//
//		for (j = i + 2; j < lines2.size(); j++) {
//			if (!lines2[j].bValid) {
//				continue;
//			}
//			if (i == 0 && j == lines2.size() - 1) {
//				continue;
//			}
//			//反向
//			if (lines2[i].bReversed || lines2[j].bReversed) {
//				continue;
//			}
//
//			//判断交点是否在两条边上
//			PointF	p2(0, 0);
//			if (!CGKMath::IntersectPoint_Segment(lines2[i].p1, lines2[i].p2, lines2[j].p1, lines2[j].p2, p2)) {
//				continue;
//			}
//			//交点在两条边上
//
//			//如果在这两边间没有反向边则不是要找的点
//			if (!HasReversedLine(lines2, i, j)) {
//				continue;
//			}
//
//			if (j - i < lines2.size() / 2) {
//				TRACE2("无效边1: %d->%d\n", i, j);
//				lines2[i].p2 = p2;
//				lines2[j].p1 = p2;
//				for (m = j - 1; m > i; m--) {
//					lines2[m].bValid = FALSE;
//				}
//			}
//			else {
//				TRACE2("无效边2: %d->%d\n", i, j);
//				lines2[i].p1 = p2;
//				lines2[j].p2 = p2;
//				for (m = lines2.size() - 1; m > j; m--) {
//					lines2[m].bValid = FALSE;
//				}
//				for (m = i - 1; m >= 0; m--) {
//					lines2[m].bValid = FALSE;
//				}
//			}
//
//			break;
//		}
//	}
//#endif
//	for (i = lines2.size() - 1; i >= 0; i--) {
//		if (lines2[i].bValid == FALSE) {
//			lines2.erase(lines2.begin() + i);
//			//TRACE1("无效边:%d\n", i);
//		}
//	}
//
//	polygon.clear();
//	polygon.push_back(lines2[0].p1);
//	for (i = 0; i < lines2.size() - 1; i++) {
//		if (Equal_Point(lines2[i].p2, lines2[i + 1].p1)) {
//			polygon.push_back(lines2[i].p2);
//		}
//		else {
//			polygon.push_back(lines2[i].p2);
//			polygon.push_back(lines2[i + 1].p1);
//		}
//	}
//	polygon.push_back(lines2[lines2.size() - 1].p2);
//
//	pdOut.Count = polygon.size();
//	pdOut.Points = new PointF[polygon.size()];
//	for (i = 0; i < polygon.size(); i++) {
//		pdOut.Points[i] = polygon[i];
//	}
//	polygon.clear();
//}
//
//
///*
//合并相连线
//该函数只对的两个非闭合图形处理，当两个图形的端点相连时，将两图形合并
//*/
//void CGKOptimizateGraphic::Merging(CGKShapeList& shapes, float fLinkLinePre, CGKShapeList& shapesNew, CGKShapeList& shapesOld) {
//	CGKShapeList	shapeList;
//	shapeList.AddTail(shapes);
//
//	while (shapeList.GetCount() > 1) {
//		CGKShape* pShape1 = shapeList.GetHeadShape();
//		CGKShape* pShapeHead = pShape1;
//		shapeList.Remove(pShape1);
//
//		POSITION	pos = shapeList.GetHeadShapePos();
//		while (pos) {
//			BOOL		bClosed = FALSE;
//			CGKShape* pShape2 = shapeList.GetNextShape(pos);
//			CGKShape* pShapeNew = Merging(pShape1, pShape2, fLinkLinePre, bClosed);
//			if (pShapeNew) {
//				pShapeNew->ResetBounds();
//				if (pShape1 == pShapeHead) {
//					shapesOld.AddTail(pShape1);
//				}
//				shapesOld.AddTail(pShape2);
//				shapeList.Remove(pShape2);
//				pShape1 = pShapeNew;
//
//				if (bClosed) {
//					break;
//				}
//				pos = shapeList.GetHeadShapePos();
//			}
//		}
//		if (pShape1 != pShapeHead) {
//			shapesNew.AddTail(pShape1);
//		}
//
//	}
//}
//void CGKOptimizateGraphic::MergingConnectedLines(CGKShapeList& shapes, float fLinkLinePre, CGKShapeList& shapesNew, CGKShapeList& shapesOld) {
//	CGKShapeList	shapeList;
//	POSITION		pos = shapes.GetHeadShapePos();
//	while (pos) {
//		CGKShape* pShape = shapes.GetNextShape(pos);
//		if (pShape->IsClosed()) {//闭合图形不参数计算
//			continue;
//		}
//		if (pShape->GetShapeType() == EShape_Image) {
//			continue;
//		}
//		if (pShape->GetShapeType() == EShape_Text) {
//			continue;
//		}
//		shapeList.AddTail(pShape);
//	}
//
//	if (shapeList.GetCount() < 2) {
//		return;
//	}
//
//	Merging(shapeList, fLinkLinePre, shapesNew, shapesOld);
//
//}
//
//
////pShape1,pShape2为非闭合图形
//CGKShape* CGKOptimizateGraphic::Merging(CGKShape* pShape1, CGKShape* pShape2, float fLinkLinePre, BOOL& bClosed) {
//	if (pShape1 == NULL || pShape2 == NULL || pShape2 == pShape1 || fLinkLinePre < 0) {
//		return NULL;
//	}
//	RectF	rect1 = pShape1->GetBounds();
//	RectF	rect2 = pShape2->GetBounds();
//
//	if (rect1.GetRight() + fLinkLinePre < rect2.GetLeft()
//		|| rect2.GetRight() + fLinkLinePre < rect1.GetLeft()
//		|| rect1.GetBottom() + fLinkLinePre < rect2.GetTop()
//		|| rect2.GetBottom() + fLinkLinePre < rect1.GetTop()) {
//		return NULL;
//	}
//
//	//按图层
//	if (pShape1->m_color != pShape2->m_color) {
//		return NULL;
//	}
//
//	PathData		pd1, pd2;
//	GraphicsPath* pGP1 = pShape1->m_pGP->Clone();
//	GraphicsPath* pGP2 = pShape2->m_pGP->Clone();
//	CGKShape* pShapeNew = NULL;
//
//	pGP1->GetPathData(&pd1);
//	pGP2->GetPathData(&pd2);
//
//	bClosed = FALSE;
//
//	if (pd1.Count < 2 || pd2.Count < 2) {
//		delete pGP1;
//		delete pGP2;
//		return NULL;
//	}
//
//	if (CGKMath::CalDistance(pd1.Points[0], pd2.Points[0]) <= fLinkLinePre) {			//两个头相连
//		pGP1->Reverse();					//pGP1反向	
//		pGP1->AddPath(pGP2, TRUE);			//pGP2加入pGP1中
//		if (CGKMath::CalDistance(pd1.Points[pd1.Count - 1], pd2.Points[pd2.Count - 1]) <= fLinkLinePre) {		//两尾相连
//			pGP1->CloseFigure();			//闭合
//			bClosed = TRUE;
//		}
//		pShapeNew = pShape1->Clone();
//		delete pShapeNew->m_pGP;
//		pShapeNew->m_pGP = pGP1;
//		delete pGP2;
//	}
//	else if (CGKMath::CalDistance(pd1.Points[pd1.Count - 1], pd2.Points[pd2.Count - 1]) <= fLinkLinePre) {		//两尾相连
//		pGP2->Reverse();						//pGP2反向	
//		pGP1->AddPath(pGP2, TRUE);				//pGP2加入pGP1中
//		pShapeNew = pShape1->Clone();
//		delete pShapeNew->m_pGP;
//		pShapeNew->m_pGP = pGP1;
//		delete pGP2;
//	}
//	else {
//		if (CGKMath::CalDistance(pd1.Points[0], pd2.Points[pd2.Count - 1]) <= fLinkLinePre) {				//头尾相连
//			pGP1->Reverse();						//pGP1反向
//			pGP2->Reverse();						//pGP2反向	
//			pGP1->AddPath(pGP2, TRUE);				//pGP1加入pGP2中
//			if (CGKMath::CalDistance(pd1.Points[pd1.Count - 1], pd2.Points[0]) <= fLinkLinePre) {			//尾头相连
//				pGP1->CloseFigure();				//闭合
//				bClosed = TRUE;
//			}
//			pShapeNew = pShape1->Clone();
//			delete pShapeNew->m_pGP;
//			pShapeNew->m_pGP = pGP1;
//			delete pGP2;
//		}
//		else if (CGKMath::CalDistance(pd1.Points[pd1.Count - 1], pd2.Points[0]) <= fLinkLinePre) {		//尾头相连
//			pGP1->AddPath(pGP2, TRUE);
//			pShapeNew = pShape1->Clone();
//			delete pShapeNew->m_pGP;
//			pShapeNew->m_pGP = pGP1;
//			delete pGP2;
//		}
//	}
//
//	return pShapeNew;
//}
//
//void CGKOptimizateGraphic::DeleteInvalidShape(CGKShapeList& shapesInOut, double dMinSize) {
//	CGKShapeList	shapesTmp;
//	RectF			rect;
//	CGKShape* pShape = NULL;
//	POSITION		pos = shapesInOut.GetHeadPosition();
//
//	rect = shapesInOut.GetBounds();
//	if (rect.IsEmptyArea()) {
//		ReleaseDataByThread(shapesInOut);
//		return;
//	}
//
//	while (pos) {
//		pShape = shapesInOut.GetNextShape(pos);
//		rect = pShape->GetBounds();
//		if (rect.Width <= dMinSize && rect.Height <= dMinSize) {
//			shapesTmp.AddTail(pShape);
//		}
//		else {
//			GraphicsPath* pGP = pShape->m_pGP->Clone();
//			PathData		pd;
//			pGP->GetPathData(&pd);
//			if (pd.Count < 2 || pd.Points == NULL) {
//				//				TRACE("无效的图形\n");
//				shapesTmp.AddTail(pShape);
//			}
//			delete pGP;
//		}
//	}
//	if (shapesTmp.GetCount() > 0) {
//		CGKShapeListOpt::RemoveShapeList(shapesInOut, shapesTmp);
//		ReleaseDataByThread(shapesTmp);
//	}
//}
//
//void CGKOptimizateGraphic::SameShapes(CGKShapeList& shapesSel, CGKShapeList& shapesAll, CGKShapeList& shapesSame, double dError) {
//	if (shapesSel.GetCount() == 0) {
//		return;
//	}
//
//	CGKShapeList	shapesNotSel;
//
//	shapesNotSel.AddTail(shapesAll);
//
//	CGKShapeListOpt::RemoveShapeList(shapesNotSel, shapesSel);
//
//	POSITION	posAll = shapesNotSel.GetHeadPosition();
//	while (posAll) {
//		CGKShape* pShapeSame = shapesNotSel.GetNextShape(posAll);
//		POSITION	posSel = shapesSel.GetHeadPosition();
//		while (posSel) {
//			CGKShape* pShapeSel = shapesSel.GetNextShape(posSel);
//			if (CGKShapeOpt::IsSame(pShapeSame, pShapeSel, dError)) {
//				shapesSame.AddTail(pShapeSame);
//			}
//		}
//	}
//}
//
//void CGKOptimizateGraphic::ChangeToDashed(CGKShapeList& shapesIn, SSolidDash sd, CGKShapeList& shapesChanged, CGKShapeList& shapesNew) {
//	POSITION	pos = shapesIn.GetHeadShapePos();
//	while (pos) {
//		CGKShape* pShape = shapesIn.GetNextShape(pos);
//		if (ChangeToDashed(pShape, sd, shapesNew)) {
//			shapesChanged.AddTail(pShape);
//		}
//	}
//}
//
//void AddLineShape(CGKShape* pShapeOld, std::vector<PointF>& pts, CGKShapeList& shapesNew) {
//	CGKShape* pShapeNew = NULL;
//	PointF* pPoints = NULL;
//	int			i;
//
//	if (pts.size() < 2) {
//		return;
//	}
//
//	pPoints = new PointF[pts.size()];
//	for (i = 0; i < pts.size(); i++) {
//		pPoints[i] = pts[i];
//	}
//
//	pShapeNew = pShapeOld->Clone();
//	pShapeNew->m_pGP->Reset();
//	pShapeNew->m_pGP->AddLines(pPoints, pts.size());
//	pShapeNew->ResetBounds();
//	shapesNew.AddTail(pShapeNew);
//}
//
//void AddCircleShape(CGKShape* pShapeOld, PointF ptCenter, double dRadio, CGKShapeList& shapesNew) {
//	CGKShape* pShapeNew = NULL;
//	RectF		rect(ptCenter.X - dRadio / 2, ptCenter.Y - dRadio / 2, dRadio, dRadio);
//
//	pShapeNew = pShapeOld->Clone();
//	pShapeNew->m_pGP->Reset();
//
//	pShapeNew->m_pGP->AddEllipse(rect);
//
//	pShapeNew->ResetBounds();
//	shapesNew.AddTail(pShapeNew);
//
//}
//
//
//BOOL CGKOptimizateGraphic::ChangeToDashed(CGKShape* pShape, SSolidDash sd, CGKShapeList& shapesNew) {
//	if (pShape == NULL) {
//		return FALSE;
//	}
//
//	GraphicsPath* pGP = pShape->m_pGP->Clone();
//	if (!pGP) {
//		return FALSE;
//	}
//
//	BOOL			bClosed = pShape->IsClosed();
//
//	PathData		pd;
//	pGP->Flatten(NULL, 0.1);
//	pGP->GetPathData(&pd);
//	if (pd.Count <= 1) {
//		delete pGP;
//		return FALSE;
//	}
//
//	std::vector<PointF>	pts;
//
//	BOOL	bAdjust = TRUE;	//自动调整
//	BOOL	bSolid = !sd.bDashStart;
//	PointF	ptLast = pd.Points[0];
//	double	dLastLen = 0;
//	int		i = 0;
//
//	if (bAdjust) {
//		//计算周长
//		double	dAllLen = CGKMath::CalDistance(pd.Points, pd.Count);
//		int		nSolidCount = 0;
//
//		if (bClosed) {
//			//闭合图形两种情况
//			//1 实线->虚线-> ... ->虚线
//			//2 虚线->实线-> ... ->实线			
//			nSolidCount = (int)(dAllLen / (sd.dDashLen + sd.dSolidLen) + 0.5);
//			sd.dDashLen = (dAllLen - nSolidCount * sd.dSolidLen) / nSolidCount;
//		}
//		else {
//			//闭合图形一种情况
//			//实线->虚线-> ... ->实线
//			bSolid = TRUE;
//
//			if (sd.nSolidType == 1) {
//				dAllLen += sd.dSolidLen;
//			}
//
//			nSolidCount = (int)((dAllLen + sd.dDashLen) / (sd.dDashLen + sd.dSolidLen) + 0.5);
//			sd.dDashLen = (dAllLen - nSolidCount * sd.dSolidLen) / (nSolidCount - 1);
//		}
//	}
//
//	pts.push_back(ptLast);
//
//	for (i = 1; i <= pd.Count; i++) {
//		PointF	pt;
//		if (i == pd.Count) {
//			if (!bClosed) {
//				break;
//			}
//			else {
//				if (!CGKMath::CalPoint(pd.Points[0], ptLast, sd.dDashLen, pt)) {
//					pt = pd.Points[0];
//				}
//			}
//		}
//		else {
//			pt = pd.Points[i];
//		}
//
//		double	dLen = CGKMath::CalDistance(ptLast, pt);
//		double	dLenMix = dLen + dLastLen;
//
//		if (dLen <= 0) {
//			continue;
//		}
//
//		if (bSolid) {//实线
//			if (Equal_Float(dLenMix, sd.dSolidLen)) {
//				if (sd.nSolidType == 0) {
//					AddLineShape(pShape, pts, shapesNew);
//				}
//				else {
//					AddCircleShape(pShape, pts[0], sd.dSolidLen, shapesNew);
//				}
//
//				bSolid = FALSE;
//				dLastLen = 0;
//				ptLast = pt;
//				pts.clear();
//			}
//			else if (dLenMix < sd.dSolidLen) {
//				dLastLen = dLenMix;
//				ptLast = pt;
//				pts.push_back(ptLast);
//			}
//			else {
//				double	dLenMin = sd.dSolidLen - dLastLen;
//				if (CGKMath::CalPoint(ptLast, pt, dLenMin, ptLast)) {
//					pts.push_back(ptLast);
//					if (sd.nSolidType == 0) {
//						AddLineShape(pShape, pts, shapesNew);
//					}
//					else {
//						AddCircleShape(pShape, pts[0], sd.dSolidLen, shapesNew);
//					}
//					bSolid = FALSE;
//					dLastLen = 0;
//					pts.clear();
//					i--;
//				}
//			}
//		}
//		else {//虚线
//			if (Equal_Float(dLenMix, sd.dDashLen)) {
//				bSolid = TRUE;
//				dLastLen = 0;
//				ptLast = pt;
//				pts.clear();
//				pts.push_back(ptLast);
//			}
//			else if (dLenMix < sd.dDashLen) {
//				dLastLen = dLenMix;
//				ptLast = pt;
//				pts.push_back(ptLast);
//			}
//			else {
//				double	dLenMin = sd.dDashLen - dLastLen;
//				if (CGKMath::CalPoint(ptLast, pt, dLenMin, ptLast)) {
//					bSolid = TRUE;
//					dLastLen = 0;
//					pts.clear();
//					pts.push_back(ptLast);
//					i--;
//				}
//			}
//		}
//	}
//	delete pGP;
//
//	if (pts.size() > 1) {
//		if (sd.nSolidType == 0) {
//			AddLineShape(pShape, pts, shapesNew);
//		}
//		else {
//			AddCircleShape(pShape, pts[pts.size() - 1], sd.dSolidLen, shapesNew);
//		}
//	}
//
//
//	return TRUE;
//}
//
//void CGKOptimizateGraphic::ChangeToEllipse(CGKShapeList& shapesIn, CGKShapeList& shapesOut) {
//	CGKShape* pShape = NULL;
//	CGKShape* pShapeNew = NULL;
//	RectF		rect;
//	POSITION	pos = shapesIn.GetHeadPosition();
//	long		nCount = shapesIn.GetCount();
//	long		nIndex = 0;
//
//	while (pos) {
//		CDlgProgress::SetProgress(nIndex * 100 / nCount);
//		nIndex++;
//
//		pShape = shapesIn.GetNextShape(pos);
//		if (!pShape->IsClosed()) {
//			continue;
//		}
//
//		pShapeNew = pShape->Clone();
//		rect = pShape->GetBounds();
//		pShapeNew->SetShapeByEllipse(rect, EPOS4_LT);
//		pShapeNew->ResetBounds();
//		shapesOut.AddTail(pShapeNew);
//	}
//
//	CDlgProgress::SetProgress(100);
//}
//
//void CGKOptimizateGraphic::OptimizePolygon(CGKShapeList& shapesInOut, double dRadio, BOOL bRemoveReversePoint) {
//	CGKShape* pShape = NULL;
//	POSITION	pos = shapesInOut.GetHeadPosition();
//
//	GKProgress_Init(shapesInOut.GetCount());
//
//	while (pos) {
//		GKProgress_Add();
//
//		pShape = shapesInOut.GetNextShape(pos);
//		if (!CGKShapeOpt::IsPolygon(pShape)) {
//			continue;
//		}
//		if (bRemoveReversePoint) {
//			CGKShapeOpt::RemoveReversePoint(pShape);
//		}
//
//		//		CGKArcFitting::ArcFitting(pShape, dRadio);
//		CGKArcFitting::SPLine(pShape, dRadio, 5, 0);
//	}
//
//	GKProgress_Finished();
//}
//
//CGKShape* _CreateEllipseRow(double x, double y, double dWidth, double dHeight, int nXCount) {
//	RectF		rect(x, y, dWidth, dHeight);
//	int			nFlag = 1;
//	CGKShape* pShape = NULL;
//	GraphicsPath* pGP = NULL;
//
//	pShape = new CGKShape;
//	pShape->m_pGP->Reset();
//	pGP = new GraphicsPath;
//
//	for (int i = 0; i < nXCount; i++) {
//		pGP->Reset();
//		pGP->AddArc(rect, 180, 180 * nFlag);
//		pShape->m_pGP->AddPath(pGP, TRUE);
//		rect.X = rect.GetRight();
//		rect.Width = dWidth;
//		nFlag *= -1;
//	}
//
//	nFlag *= -1;
//	rect.X -= dWidth;
//	rect.Width = dWidth;
//
//	for (int i = 0; i < nXCount; i++) {
//		pGP->Reset();
//		pGP->AddArc(rect, 0, 180 * nFlag);
//		pShape->m_pGP->AddPath(pGP, TRUE);
//		rect.X -= dWidth;
//		rect.Width = dWidth;
//		nFlag *= -1;
//	}
//
//	delete pGP;
//
//	pShape->m_pGP->CloseFigure();
//
//	return pShape;
//}
//
//
//void CGKOptimizateGraphic::CreateConnectedEllipse(CGKShapeList& shapesOut, SArrayEllipse ae, COLORREF clr) {
//	CGKShape* pShape = NULL;
//	BOOL		bL2R, bT2B;
//	double		x, y;
//
//	bL2R = TRUE;
//	bT2B = TRUE;
//
//	x = 0;
//	y = 0;
//	for (int i = 0; i < ae.nYCount; i++) {
//		pShape = _CreateEllipseRow(x, y, ae.dWidth, ae.dHeight, ae.nXCount);
//		pShape->m_color = clr;
//		if (!bL2R) {
//			CGKShapeOpt::MirrorHorizontal(pShape);
//		}
//
//		if (bT2B) {
//			pShape->ReverseDir();
//			shapesOut.AddTail(pShape);
//		}
//		else {
//			shapesOut.AddHead(pShape);
//		}
//
//		y += (ae.dHeight + ae.dYSpace);
//
//		if (ae.bDislocationX && i % 2 == 0) {
//			x = ae.dWidth / 2;
//		}
//		else {
//			x = 0;
//		}
//	}
//
//}
//
//void CGKOptimizateGraphic::TransferBezierLine(CGKShapeList& shapesOut) {
//	POSITION	pos = NULL;
//	CGKShape* pShape = NULL;
//
//	pos = shapesOut.GetHeadPosition();
//	while (pos) {
//		pShape = shapesOut.GetNextShape(pos);
//		TransferBezierLine(pShape);
//	}
//}
//
//void CGKOptimizateGraphic::TransferBezierLine(CGKShape* pShape) {
//	PathData		pd;
//	GraphicsPath* pGP = NULL;
//
//	pGP = pShape->m_pGP->Clone();
//	pGP->GetPathData(&pd);
//
//	if (pd.Count == 2) {
//		pShape->m_pGP->Reset();
//		pShape->m_pGP->AddLine(pd.Points[0], pd.Points[1]);
//	}
//	delete pGP;
//}
//
//void CGKOptimizateGraphic::CloseShapes(CGKShapeList& shapesOut, double dError) {
//	POSITION		pos = NULL;
//	CGKShape* pShape = NULL;
//	GraphicsPath* pGP = NULL;
//	PathData		pd;
//
//	pos = shapesOut.GetHeadShapePos();
//	while (pos) {
//		pShape = shapesOut.GetNextShape(pos);
//		if (!pShape->IsClosed()) {
//			pGP = pShape->m_pGP->Clone();
//
//			pGP->GetPathData(&pd);
//			if (pd.Count > 2) {
//				if (CGKMath::CalDistance(pd.Points[0], pd.Points[pd.Count - 1]) <= dError) {
//					pShape->CloseShape();
//				}
//			}
//			delete pGP;
//		}
//	}
//}
