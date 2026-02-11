//#include "pch.h"
//#include "textProcess.h"
//#include <gdiplusmatrix.h>
//#include <comdef.h>
//
//#define EmptyPointF  (PointF(-65535.0, -65535.0))
//#define EmptyPoint   (Point(-65535, -65535))
//
//std::string convert(const wchar_t* __wstr)
//{
//	std::string str;
//	_bstr_t wstr = __wstr;
//	const char* cstr = wstr;
//	str.append(cstr);
//	return str;
//}
//
//std::wstring convert(const char* __str)
//{
//	std::wstring wstr;
//	_bstr_t str = __str;
//	const wchar_t* cstr = str.GetBSTR();
//	wstr.append(cstr);
//	return wstr;
//}
//
//// GKShapeOpt.cpp: implementation of the CGKShapeOpt class.
////
////////////////////////////////////////////////////////////////////////
///*
//#ifdef _DEBUG
//#undef THIS_FILE
//static char THIS_FILE[]=__FILE__;
//#define new DEBUG_NEW
//#endif
//*/
//
//
////////////////////////////////////////////////////////////////////////
//// Construction/Destruction
////////////////////////////////////////////////////////////////////////
//
/////////////////////////////////////////////////
////drcPostion -- 拖拉的矩形
////DragHandle ---- 1：左上点，2-上中点， 3-右上点， 4-右中点， 5-右下点， 6-下中点， 7-左下点， 8-左中点， 9-中点
////dbMoveX, dbMoveY - 拖动的距离， 正负表示拖动的方向
////dptPoint - 拖动前的点
////dptGonPoint - 拖动后的点
/////////////////////////////////////////////////
//
//BOOL CGKShapeOpt::DragToChangeSize(RectF rcPostion, EPos11 hitPos
//	, double dbMoveX, double dbMoveY, PointF dptPoint, PointF& dptGonPoint
//	, RectF& rcPositionGon, int& DragHandleGon)
//{
//
//	double duOriWidth = rcPostion.Width;
//	double duOriHeight = rcPostion.Height;
//	double duCurWidth;
//	double duCurHeight;
//	RectF  rcCurPostion = rcPostion;
//	double rcCurPostion_left, rcCurPostion_top, rcCurPostion_right, rcCurPostion_bottom;
//	double rcPostion_left, rcPostion_top, rcPostion_right, rcPostion_bottom;
//
//	if (Equal_Zero(duOriWidth)) {
//		duOriWidth = 1;
//	}
//	if (Equal_Zero(duOriHeight)) {
//		duOriHeight = 1;
//	}
//
//	rcCurPostion_left = rcCurPostion.GetLeft();
//	rcCurPostion_top = rcCurPostion.GetTop();
//	rcCurPostion_right = rcCurPostion.GetRight();
//	rcCurPostion_bottom = rcCurPostion.GetBottom();
//
//	rcPostion_left = rcPostion.GetLeft();
//	rcPostion_top = rcPostion.GetTop();
//	rcPostion_right = rcPostion.GetRight();
//	rcPostion_bottom = rcPostion.GetBottom();
//
//
//	switch (hitPos)
//	{
//	case EPOS11_TL:
//	{
//		rcCurPostion_left += dbMoveX;
//		rcCurPostion_top += dbMoveY;
//
//		duCurWidth = rcCurPostion_right - rcCurPostion_left;
//		duCurHeight = rcCurPostion_bottom - rcCurPostion_top;
//		if (fabs(duCurHeight * duOriWidth) > fabs(duOriHeight * duCurWidth))
//		{
//			rcCurPostion_top = rcCurPostion_bottom - duOriHeight * (duCurWidth / duOriWidth);
//
//		}
//		else if (fabs(duCurHeight * duOriWidth) <= fabs(duOriHeight * duCurWidth))
//		{
//			rcCurPostion_left = rcCurPostion_right - duOriWidth * (duCurHeight / duOriHeight);
//		}
//
//	}
//	break;
//	case EPOS11_TM:
//		rcCurPostion_top += dbMoveY;
//		break;
//	case EPOS11_TR:
//	{
//		rcCurPostion_right += dbMoveX;
//		rcCurPostion_top += dbMoveY;
//
//		duCurWidth = rcCurPostion_right - rcCurPostion_left;
//		duCurHeight = rcCurPostion_bottom - rcCurPostion_top;
//		if (fabs(duCurHeight * duOriWidth) > fabs(duOriHeight * duCurWidth))
//		{
//			rcCurPostion_top = rcCurPostion_bottom - duOriHeight * (duCurWidth / duOriWidth);
//
//		}
//		else if (fabs(duCurHeight * duOriWidth) <= fabs(duOriHeight * duCurWidth))
//		{
//			rcCurPostion_right = rcCurPostion_left + duOriWidth * (duCurHeight / duOriHeight);
//		}
//	}
//	break;
//	case EPOS11_RM:
//		rcCurPostion_right += dbMoveX;
//		break;
//	case EPOS11_BR:
//	{
//		rcCurPostion_right += dbMoveX;
//		rcCurPostion_bottom += dbMoveY;
//
//		duCurWidth = rcCurPostion_right - rcCurPostion_left;
//		duCurHeight = rcCurPostion_bottom - rcCurPostion_top;
//		if (fabs(duCurHeight * duOriWidth) > fabs(duOriHeight * duCurWidth))
//		{
//			rcCurPostion_bottom = rcCurPostion_top + duOriHeight * (duCurWidth / duOriWidth);
//
//		}
//		else if (fabs(duCurHeight * duOriWidth) <= fabs(duOriHeight * duCurWidth))
//		{
//			rcCurPostion_right = rcCurPostion_left + duOriWidth * (duCurHeight / duOriHeight);
//		}
//	}
//	break;
//	case EPOS11_BM:
//		rcCurPostion_bottom += dbMoveY;
//		break;
//	case EPOS11_BL:
//	{
//		rcCurPostion_left += dbMoveX;
//		rcCurPostion_bottom += dbMoveY;
//
//		duCurWidth = rcCurPostion_right - rcCurPostion_left;
//		duCurHeight = rcCurPostion_bottom - rcCurPostion_top;
//		if (fabs(duCurHeight * duOriWidth) > fabs(duOriHeight * duCurWidth))
//		{
//			rcCurPostion_bottom = duOriHeight * (duCurWidth / duOriWidth) + rcCurPostion_top;
//
//		}
//		else if (fabs(duCurHeight * duOriWidth) <= fabs(duOriHeight * duCurWidth))
//		{
//			rcCurPostion_left = rcCurPostion_right - duOriWidth * (duCurHeight / duOriHeight);
//		}
//
//	}
//	break;
//	case EPOS11_LM:
//		rcCurPostion_left += dbMoveX;
//		break;
//	case EPOS11_MM:
//		dptGonPoint.X = dptPoint.X + dbMoveX;
//		dptGonPoint.Y = dptPoint.Y + dbMoveY;
//		return TRUE;
//	default:
//		return FALSE;
//	}
//
//	////////////////////////////////////////
//	rcPositionGon = rcPostion;
//	DragHandleGon = hitPos;
//	if (rcCurPostion_left > rcCurPostion_right || rcCurPostion_top > rcCurPostion_bottom)
//	{
//		if (DragHandleGon > 4)
//		{
//			DragHandleGon -= 4;
//		}
//		else
//		{
//			DragHandleGon += 4;
//		}
//	}
//
//	rcPositionGon.X = min(rcCurPostion_left, rcCurPostion_right);
//	rcPositionGon.Y = min(rcCurPostion_top, rcCurPostion_bottom);
//	rcPositionGon.Width = fabs(rcCurPostion_left - rcCurPostion_right);
//	rcPositionGon.Height = fabs(rcCurPostion_top - rcCurPostion_bottom);
//
//	//////////////////////////////////
//
//
//	double xStart, xEnd, x;
//	double yStart, yEnd, y;
//
//	if (rcCurPostion_left != rcPostion_left)
//	{
//		x = rcCurPostion_right;
//		xStart = rcPostion_left;
//		xEnd = rcCurPostion_left;
//	}
//	else
//	{
//		x = rcCurPostion_left;
//		xStart = rcPostion_right;
//		xEnd = rcCurPostion_right;
//	}
//
//	if (rcCurPostion_top != rcPostion_top)
//	{
//		y = rcCurPostion_bottom;
//		yStart = rcPostion_top;
//		yEnd = rcCurPostion_top;
//	}
//	else
//	{
//		y = rcCurPostion_top;
//		yStart = rcPostion_bottom;
//		yEnd = rcCurPostion_bottom;
//	}
//
//	dptGonPoint = dptPoint;
//
//	if (Equal_Float(xStart, xEnd) && Equal_Float(yStart, yEnd) || Equal_Float(xStart, x) && Equal_Float(yStart, y))//没有移动, 或者移动矩形的长宽都为0
//	{
//		return FALSE;
//	}
//
//	if (xStart != x)
//	{
//		dptGonPoint.X = (dptPoint.X - x) * (xEnd - x) / (xStart - x) + x;
//	}
//	if (yStart != y)
//	{
//		dptGonPoint.Y = (dptPoint.Y - y) * (yEnd - y) / (yStart - y) + y;
//	}
//
//	return TRUE;
//}
//
//BOOL CGKShapeOpt::DragToChangeSize(RectF rcPostion, EPos11 hitPos, double dbMoveX, double dbMoveY, PointF dptPoint, PointF& dptGonPoint)
//{
//	double duOriWidth = rcPostion.Width;
//	double duOriHeight = rcPostion.Height;
//	double duCurWidth;
//	double duCurHeight;
//	RectF  rcCurPostion = rcPostion;
//	double rcCurPostion_left, rcCurPostion_top, rcCurPostion_right, rcCurPostion_bottom;
//	double rcPostion_left, rcPostion_top, rcPostion_right, rcPostion_bottom;
//
//	if (Equal_Zero(duOriWidth)) {
//		duOriWidth = 1;
//	}
//	if (Equal_Zero(duOriHeight)) {
//		duOriHeight = 1;
//	}
//
//	rcCurPostion_left = rcCurPostion.GetLeft();
//	rcCurPostion_top = rcCurPostion.GetTop();
//	rcCurPostion_right = rcCurPostion.GetRight();
//	rcCurPostion_bottom = rcCurPostion.GetBottom();
//
//	rcPostion_left = rcPostion.GetLeft();
//	rcPostion_top = rcPostion.GetTop();
//	rcPostion_right = rcPostion.GetRight();
//	rcPostion_bottom = rcPostion.GetBottom();
//
//
//	switch (hitPos)
//	{
//	case EPOS11_TL:
//	{
//		rcCurPostion_left += dbMoveX;
//		rcCurPostion_top += dbMoveY;
//
//		duCurWidth = rcCurPostion_right - rcCurPostion_left;
//		duCurHeight = rcCurPostion_bottom - rcCurPostion_top;
//		if (fabs(duCurHeight * duOriWidth) > fabs(duOriHeight * duCurWidth))
//		{
//			rcCurPostion_top = rcCurPostion_bottom - duOriHeight * (duCurWidth / duOriWidth);
//
//		}
//		else if (fabs(duCurHeight * duOriWidth) <= fabs(duOriHeight * duCurWidth))
//		{
//			rcCurPostion_left = rcCurPostion_right - duOriWidth * (duCurHeight / duOriHeight);
//		}
//
//	}
//	break;
//	case EPOS11_TM:
//		rcCurPostion_top += dbMoveY;
//		break;
//	case EPOS11_TR:
//	{
//		rcCurPostion_right += dbMoveX;
//		rcCurPostion_top += dbMoveY;
//
//		duCurWidth = rcCurPostion_right - rcCurPostion_left;
//		duCurHeight = rcCurPostion_bottom - rcCurPostion_top;
//		if (fabs(duCurHeight * duOriWidth) > fabs(duOriHeight * duCurWidth))
//		{
//			rcCurPostion_top = rcCurPostion_bottom - duOriHeight * (duCurWidth / duOriWidth);
//
//		}
//		else if (fabs(duCurHeight * duOriWidth) <= fabs(duOriHeight * duCurWidth))
//		{
//			rcCurPostion_right = rcCurPostion_left + duOriWidth * (duCurHeight / duOriHeight);
//		}
//	}
//	break;
//	case EPOS11_RM:
//		rcCurPostion_right += dbMoveX;
//		break;
//	case EPOS11_BR:
//	{
//		rcCurPostion_right += dbMoveX;
//		rcCurPostion_bottom += dbMoveY;
//
//		duCurWidth = rcCurPostion_right - rcCurPostion_left;
//		duCurHeight = rcCurPostion_bottom - rcCurPostion_top;
//		if (fabs(duCurHeight * duOriWidth) > fabs(duOriHeight * duCurWidth))
//		{
//			rcCurPostion_bottom = rcCurPostion_top + duOriHeight * (duCurWidth / duOriWidth);
//
//		}
//		else if (fabs(duCurHeight * duOriWidth) <= fabs(duOriHeight * duCurWidth))
//		{
//			rcCurPostion_right = rcCurPostion_left + duOriWidth * (duCurHeight / duOriHeight);
//		}
//	}
//	break;
//	case EPOS11_BM:
//		rcCurPostion_bottom += dbMoveY;
//		break;
//	case EPOS11_BL:
//	{
//		rcCurPostion_left += dbMoveX;
//		rcCurPostion_bottom += dbMoveY;
//
//		duCurWidth = rcCurPostion_right - rcCurPostion_left;
//		duCurHeight = rcCurPostion_bottom - rcCurPostion_top;
//		if (fabs(duCurHeight * duOriWidth) > fabs(duOriHeight * duCurWidth))
//		{
//			rcCurPostion_bottom = duOriHeight * (duCurWidth / duOriWidth) + rcCurPostion_top;
//
//		}
//		else if (fabs(duCurHeight * duOriWidth) <= fabs(duOriHeight * duCurWidth))
//		{
//			rcCurPostion_left = rcCurPostion_right - duOriWidth * (duCurHeight / duOriHeight);
//		}
//
//	}
//	break;
//	case EPOS11_LM:
//		rcCurPostion_left += dbMoveX;
//		break;
//	case EPOS11_MM:
//		dptGonPoint.X = dptPoint.X + dbMoveX;
//		dptGonPoint.Y = dptPoint.Y + dbMoveY;
//		return TRUE;
//	default:
//		return FALSE;
//	}
//
//	//////////////////////////////////
//
//
//	double xStart, xEnd, x;
//	double yStart, yEnd, y;
//
//	if (rcCurPostion_left != rcPostion_left)
//	{
//		x = rcCurPostion_right;
//		xStart = rcPostion_left;
//		xEnd = rcCurPostion_left;
//	}
//	else
//	{
//		x = rcCurPostion_left;
//		xStart = rcPostion_right;
//		xEnd = rcCurPostion_right;
//	}
//
//	if (rcCurPostion_top != rcPostion_top)
//	{
//		y = rcCurPostion_bottom;
//		yStart = rcPostion_top;
//		yEnd = rcCurPostion_top;
//	}
//	else
//	{
//		y = rcCurPostion_top;
//		yStart = rcPostion_bottom;
//		yEnd = rcCurPostion_bottom;
//	}
//
//	dptGonPoint = dptPoint;
//
//	if (Equal_Float(xStart, xEnd) && Equal_Float(yStart, yEnd) || Equal_Float(xStart, x) && Equal_Float(yStart, y))//没有移动, 或者移动矩形的长宽都为0
//	{
//		return FALSE;
//	}
//
//	if (xStart != x)
//	{
//		dptGonPoint.X = (dptPoint.X - x) * (xEnd - x) / (xStart - x) + x;
//	}
//	if (yStart != y)
//	{
//		dptGonPoint.Y = (dptPoint.Y - y) * (yEnd - y) / (yStart - y) + y;
//	}
//
//	return TRUE;
//}
//void CGKShapeOpt::Translate(CGKShape* pShape, float offsetX, float offsetY)
//{
//	Matrix matrix;
//	matrix.Translate(offsetX, offsetY);
//	pShape->m_pGP->Transform(&matrix);
//
//	if (!pShape->m_bResetMmBounds)
//	{
//		pShape->m_rcBoundsMm.X += offsetX;
//		pShape->m_rcBoundsMm.Y += offsetY;
//	}
//}
//
//void CGKShapeOpt::DKScale(CGKShape* pShape, float scaleX, float scaleY, PointF point)
//{
//	if (point.Equals(EmptyPointF))
//		return;
//
//	if (scaleX <= 0.1 || scaleY <= 0.1)
//	{
//		return;
//	}
//
//	Matrix matrix;
//	matrix.Translate(-point.X, -point.Y, MatrixOrderAppend);
//	matrix.Scale(scaleX, scaleY, MatrixOrderAppend);
//	matrix.Translate(point.X, point.Y, MatrixOrderAppend);
//	pShape->m_pGP->Transform(&matrix);
//
//	if (!pShape->m_bResetMmBounds)
//	{
//		pShape->m_rcBoundsMm.X = (pShape->m_rcBoundsMm.X - point.X) * scaleX + point.X;
//		pShape->m_rcBoundsMm.Y = (pShape->m_rcBoundsMm.Y - point.Y) * scaleY + point.Y;
//		pShape->m_rcBoundsMm.Width = pShape->m_rcBoundsMm.Width * scaleX;
//		pShape->m_rcBoundsMm.Height = pShape->m_rcBoundsMm.Height * scaleY;
//	}
//
//}
//
//
//void CGKShapeOpt::Scale(CGKShape* pShape, float scaleX, float scaleY, PointF point)
//{
//	if (point.Equals(EmptyPointF))
//		return;
//
//	Matrix matrix;
//	matrix.Translate(-point.X, -point.Y, MatrixOrderAppend);
//	matrix.Scale(scaleX, scaleY, MatrixOrderAppend);
//	matrix.Translate(point.X, point.Y, MatrixOrderAppend);
//
//	pShape->m_pGP->Transform(&matrix);
//
//	if (!pShape->m_bResetMmBounds)
//	{
//		pShape->m_rcBoundsMm.X = (pShape->m_rcBoundsMm.X - point.X) * scaleX + point.X;
//		pShape->m_rcBoundsMm.Y = (pShape->m_rcBoundsMm.Y - point.Y) * scaleY + point.Y;
//		pShape->m_rcBoundsMm.Width = pShape->m_rcBoundsMm.Width * scaleX;
//		pShape->m_rcBoundsMm.Height = pShape->m_rcBoundsMm.Height * scaleY;
//	}
//}
//
//
//void Cal2LineAngle(double x1, double y1, double x2, double y2, double x3, double y3, double& oneLineAngle, double& Angle)
//{
//	double dx1, dx2, dy1, dy2;
//
//	//x2是顶点
//	dx1 = x2 - x1;
//	dy1 = y2 - y1;
//
//	dx2 = x3 - x2;
//	dy2 = y3 - y2;
//	double a1, a2;
//
//	//应该剔除相邻的相同的点，现人为赋一个微量值
//	if (Equal_Zero(dx1))
//	{
//		if (dx2 > 0)
//			dx1 = 0.000005;
//		else if (dx2 < 0)
//			dx1 = -0.000005;
//		else
//			dx1 = 0.000005;
//	}
//
//	if (Equal_Zero(dx2))
//	{
//		if (dx1 > 0)
//			dx2 = 0.000005;
//		else if (dx1 < 0)
//			dx2 = -0.000005;
//		else
//			dx2 = 0.000005;
//
//	}
//
//	///////////////////////////////////////////////////////
//	a1 = atan(dy1 / dx1);
//	a2 = atan(dy2 / dx2);
//
//	if ((a1 > 0) && (dy1 > 0) && (dx1 > 0)) a1 += 0;			//第1向限
//	if ((a1 >= 0) && (dy1 <= 0) && (dx1 < 0)) a1 += PI;		//注意0的问题，第三向限
//	if ((a1 < 0) && (dy1 > 0) && (dx1 < 0)) a1 += PI;			//第二
//	if ((a1 < 0) && (dy1 < 0) && (dx1 > 0)) a1 += 2 * PI;		//第四
//
//	if ((a2 > 0) && (dy2 > 0) && (dx2 > 0)) a2 += 0;			//第1向限
//	if ((a2 >= 0) && (dy2 <= 0) && (dx2 < 0)) a2 += PI;		//第三向限
//	if ((a2 < 0) && (dy2 > 0) && (dx2 < 0)) a2 += PI;			//第二
//	if ((a2 < 0) && (dy2 < 0) && (dx2 > 0)) a2 += 2 * PI;		//第四
//
//	// oneLineAngle = a2;
//	if ((a1 + PI) > a2)
//	{
//		oneLineAngle = a2 + PI;     ////用于计算xp,yp
//		Angle = a1 - a2 - PI;
//	}
//	else
//	{
//		oneLineAngle = a2 - PI;
//		if ((a1 + PI) < a2)
//		{
//			Angle = a1 - a2 + 3 * PI;
//		}
//		else
//		{
//			Angle = a1 - a2 + PI;
//		}
//	}
//}
//void CGKShapeOpt::Rotate(CGKShape* pShape, float degree)
//{
//	Rotate(pShape, degree, pShape->GetMmCenter());
//}
//
//void CGKShapeOpt::Rotate(CGKShape* pShape, float degree, PointF point)
//{
//	Matrix matrix;
//	matrix.RotateAt(degree, point);
//	pShape->m_pGP->Transform(&matrix);
//	pShape->m_bResetMmBounds = TRUE;
//}
//
//void CGKShapeOpt::MirrorHorizontal(CGKShape* pShape, float x)
//{
//	PathData pathdata;
//	pShape->m_pGP->GetPathData(&pathdata);
//	if (pathdata.Count == 0)
//	{
//		return;
//	}
//
//	int i;
//	for (i = 0; i < pathdata.Count; i++)
//	{
//		pathdata.Points[i].X = 2 * x - pathdata.Points[i].X;
//
//	}
//
//	GraphicsPath geometric(pathdata.Points, pathdata.Types, pathdata.Count);
//	pShape->m_pGP->Reset();
//	pShape->m_pGP->AddPath(&geometric, FALSE);
//
//
//	if (!pShape->m_bResetMmBounds)
//	{
//		float left = pShape->m_rcBoundsMm.X;
//		float right = left + pShape->m_rcBoundsMm.Width;
//
//		float left1, right1;
//
//		left1 = 2 * x - right;
//		right1 = 2 * x - left;
//
//		pShape->m_rcBoundsMm.X = left1;
//		pShape->m_rcBoundsMm.Width = right1 - left1;
//
//	}
//
//}
//void CGKShapeOpt::MirrorHorizontal(CGKShape* pShape)
//{
//	PointF center = pShape->GetMmCenter();
//	MirrorHorizontal(pShape, center.X);
//}
//void CGKShapeOpt::MirrorVertical(CGKShape* pShape, float y)
//{
//	PathData pathdata;
//	pShape->m_pGP->GetPathData(&pathdata);
//	if (pathdata.Count == 0)
//	{
//		return;
//	}
//
//	int i;
//	for (i = 0; i < pathdata.Count; i++)
//	{
//		PointF memory = pathdata.Points[i];
//
//		pathdata.Points[i].Y = 2 * y - pathdata.Points[i].Y;
//
//	}
//
//	GraphicsPath geometric(pathdata.Points, pathdata.Types, pathdata.Count);
//	pShape->m_pGP->Reset();
//	pShape->m_pGP->AddPath(&geometric, FALSE);
//
//	if (!pShape->m_bResetMmBounds)
//	{
//
//		float top = pShape->m_rcBoundsMm.Y;
//		float bottom = top + pShape->m_rcBoundsMm.Height;
//
//		float top1, bottom1;
//
//		top1 = 2 * y - bottom;
//		bottom1 = 2 * y - top;
//
//		pShape->m_rcBoundsMm.Y = top1;
//		pShape->m_rcBoundsMm.Height = bottom1 - top1;
//
//	}
//}
//
//void CGKShapeOpt::MirrorVertical(CGKShape* pShape)
//{
//	PointF center = pShape->GetMmCenter();
//	MirrorVertical(pShape, center.Y);
//}
//
//void CGKShapeOpt::ChangeSize1(CGKShape* pShape, RectF rcPostion, EPos11 hitPos, double dbMoveX, double dbMoveY
//	, RectF& rcPositionGon, int& DragHandleGon)
//{
//	if (Equal_Zero(dbMoveX) && Equal_Zero(dbMoveY)) {
//		return;
//	}
//
//	PathData pathdata;
//	pShape->m_pGP->GetPathData(&pathdata);
//	if (pathdata.Count == 0) {
//		return;
//	}
//
//	for (int i = 0; i < pathdata.Count; i++) {
//		PointF memory = pathdata.Points[i];
//		PointF pt;
//
//		if (DragToChangeSize(rcPostion, hitPos, dbMoveX, dbMoveY, memory, pt, rcPositionGon, DragHandleGon))
//		{
//			pathdata.Points[i] = pt;
//		}
//	}
//
//	GraphicsPath geometric(pathdata.Points, pathdata.Types, pathdata.Count);
//	pShape->m_pGP->Reset();
//	pShape->m_pGP->AddPath(&geometric, FALSE);
//
//	if (!pShape->m_bResetMmBounds)	//不用重新计算得到外接矩形
//	{
//		PointF LeftTop, RightBottom;
//		LeftTop.X = pShape->m_rcBoundsMm.X;
//		LeftTop.Y = pShape->m_rcBoundsMm.Y;
//		RightBottom.X = LeftTop.X + pShape->m_rcBoundsMm.Width;
//		RightBottom.Y = LeftTop.Y + pShape->m_rcBoundsMm.Height;
//
//		PointF pt;
//
//		if (DragToChangeSize(rcPostion, hitPos, dbMoveX, dbMoveY, LeftTop, pt, rcPositionGon, DragHandleGon))
//		{
//			LeftTop = pt;
//		}
//
//		if (DragToChangeSize(rcPostion, hitPos, dbMoveX, dbMoveY, RightBottom, pt, rcPositionGon, DragHandleGon))
//		{
//			RightBottom = pt;
//		}
//
//		pShape->m_rcBoundsMm.X = min(LeftTop.X, RightBottom.X);
//		pShape->m_rcBoundsMm.Y = min(LeftTop.Y, RightBottom.Y);
//		pShape->m_rcBoundsMm.Width = fabs(LeftTop.X - RightBottom.X);
//		pShape->m_rcBoundsMm.Height = fabs(LeftTop.Y - RightBottom.Y);
//	}
//
//}
//
//void CGKShapeOpt::ChangeSize(CGKShape* pShape, RectF rcPostion, EPos11 hitPos, double dbMoveX, double dbMoveY)
//{
//	if (Equal_Zero(dbMoveX) && Equal_Zero(dbMoveY)) {
//		return;
//	}
//
//	PathData pathdata;
//	pShape->m_pGP->GetPathData(&pathdata);
//	if (pathdata.Count == 0) {
//		return;
//	}
//
//	for (int i = 0; i < pathdata.Count; i++) {
//		PointF memory = pathdata.Points[i];
//		PointF pt;
//
//		if (DragToChangeSize(rcPostion, hitPos, dbMoveX, dbMoveY, memory, pt))
//		{
//			pathdata.Points[i] = pt;
//		}
//	}
//
//	GraphicsPath geometric(pathdata.Points, pathdata.Types, pathdata.Count);
//	pShape->m_pGP->Reset();
//	pShape->m_pGP->AddPath(&geometric, FALSE);
//
//	if (!pShape->m_bResetMmBounds)	//不用重新计算得到外接矩形
//	{
//		PointF LeftTop, RightBottom;
//		LeftTop.X = pShape->m_rcBoundsMm.X;
//		LeftTop.Y = pShape->m_rcBoundsMm.Y;
//		RightBottom.X = LeftTop.X + pShape->m_rcBoundsMm.Width;
//		RightBottom.Y = LeftTop.Y + pShape->m_rcBoundsMm.Height;
//
//		PointF pt;
//
//		if (DragToChangeSize(rcPostion, hitPos, dbMoveX, dbMoveY, LeftTop, pt))
//		{
//			LeftTop = pt;
//		}
//
//		if (DragToChangeSize(rcPostion, hitPos, dbMoveX, dbMoveY, RightBottom, pt))
//		{
//			RightBottom = pt;
//		}
//
//		pShape->m_rcBoundsMm.X = min(LeftTop.X, RightBottom.X);
//		pShape->m_rcBoundsMm.Y = min(LeftTop.Y, RightBottom.Y);
//		pShape->m_rcBoundsMm.Width = fabs(LeftTop.X - RightBottom.X);
//		pShape->m_rcBoundsMm.Height = fabs(LeftTop.Y - RightBottom.Y);
//	}
//
//}
//
//void CGKShapeOpt::MoveOffset(CGKShape* pShape, double dbMoveX, double dbMoveY)
//{
//	GraphicsPath* pGP = pShape->m_pGP;
//	PathData		pd;
//
//	pGP->GetPathData(&pd);
//
//	for (long i = 0; i < pd.Count; i++) {
//		pd.Points[i].X += dbMoveX;
//		pd.Points[i].Y += dbMoveY;
//	}
//
//	GraphicsPath	gp(pd.Points, pd.Types, pd.Count);
//	pGP->Reset();
//	pGP->AddPath(&gp, FALSE);
//
//	pShape->ResetBounds();
//}
//
//void CGKShapeOpt::VertDeform(CGKShape* pShape, float baseX, float referenceX, float offsetY)
//{
//	if (Equal_Float(referenceX, baseX)) {
//		return;
//	}
//
//	PathData pathdata;
//	pShape->m_pGP->GetPathData(&pathdata);
//	if (pathdata.Count == 0)
//	{
//		return;
//	}
//
//	int i;
//	for (i = 0; i < pathdata.Count; i++)
//	{
//		PointF memory = pathdata.Points[i];
//		memory.Y += (offsetY * (memory.X - baseX) / (referenceX - baseX));
//		pathdata.Points[i] = memory;
//	}
//
//	GraphicsPath geometric(pathdata.Points, pathdata.Types, pathdata.Count);
//	pShape->m_pGP->Reset();
//	pShape->m_pGP->AddPath(&geometric, FALSE);
//
//	pShape->m_bResetMmBounds = TRUE;
//
//}
//void CGKShapeOpt::HorzDeform(CGKShape* pShape, float baseY, float referenceY, float offsetX)
//{
//	if (Equal_Float(referenceY, baseY)) {
//		return;
//	}
//
//	PathData pathdata;
//	pShape->m_pGP->GetPathData(&pathdata);
//	if (pathdata.Count == 0)
//	{
//		return;
//	}
//
//	int i;
//	for (i = 0; i < pathdata.Count; i++)
//	{
//		PointF memory = pathdata.Points[i];
//		memory.X += (offsetX * (memory.Y - baseY) / (referenceY - baseY));
//		pathdata.Points[i] = memory;
//	}
//
//	GraphicsPath geometric(pathdata.Points, pathdata.Types, pathdata.Count);
//	pShape->m_pGP->Reset();
//	pShape->m_pGP->AddPath(&geometric, FALSE);
//
//	pShape->m_bResetMmBounds = TRUE;
//}
//void CGKShapeOpt::RemoveReversePoint(CGKShape* pShape) {
//	GraphicsPath* pGP = pShape->m_pGP->Clone();
//	PathData		pd;
//	BOOL			bClose = pShape->IsClosed();
//
//	pGP->GetPathData(&pd);
//	RemoveReversePoint(pd);
//
//	pShape->m_pGP->Reset();
//	pShape->m_pGP->AddLines(pd.Points, pd.Count);
//	if (bClose) {
//		pShape->CloseShape();
//	}
//	pShape->ResetBounds();
//
//	delete pGP;
//}
//void CGKShapeOpt::RemoveReversePoint(PathData& pd) {
//	UINT		uCount;
//	PointF* pPoints = NULL;
//
//	uCount = pd.Count;
//	pPoints = new PointF[uCount];
//
//	while (1) {
//		CGKMath::RemoveReversePoint(pd.Points, pd.Count, pPoints, uCount);
//		if (uCount == pd.Count) {
//			break;
//		}
//		memcpy(pd.Points, pPoints, uCount * sizeof(PointF));
//		pd.Count = uCount;
//	}
//
//	delete[]pPoints;
//
//}
//
//CGKShape* CGKShapeOpt::NewShape(BYTE nShapeType)
//{
//	CGKShape* pShape = NULL;
//
//	switch (nShapeType)
//	{
//	case EShape_Ellipse:
//		pShape = new CGKShape;
//		break;
//	case EShape_BezLine:
//		pShape = new CGKShape;
//		break;
//	case EShape_Line:
//		pShape = new CGKShape;
//		break;
//	case EShape_Image:
//		//pShape = new CGKShapeImage;
//		break;
//	case EShape_Text:
//		pShape = new CGKShapeText;
//		break;
//	default:
//		pShape = new CGKShape;
//		break;
//	}
//
//	return pShape;
//}
//
///*
//多边形内缩外扩算法
//输入:多边形顶点
//条件:1.输入的相邻顶点不能相同
//	 2.输入的相信三点不能共线
//*/
//
//void CGKShapeOpt::ExpandAndShink(CGKShape* pShape, double dDistance) {
//	if (!pShape || Equal_Zero(dDistance)) {
//		return;
//	}
//
//	GraphicsPath* pGP = pShape->m_pGP->Clone();
//	PathData		pd, pdOut;
//	BOOL			bClose = pShape->IsClosed();
//	float			flatness = /*GetFlatness()*/0.1;
//
//	pGP->Flatten(NULL, flatness);
//	pGP->GetPathData(&pd);
//	if (pd.Count < 3) {
//		delete pGP;
//		return;
//	}
//	//TRACE1("pd.Count=%d\n", pd.Count);
//
//	CGKOptimizateGraphic::ExpandAndShink(pd, bClose, dDistance, pdOut);
//
//	pShape->m_pGP->Reset();
//	pShape->m_pGP->AddLines(pdOut.Points, pdOut.Count);
//	if (bClose) {
//		pShape->m_pGP->CloseFigure();
//	}
//
//	pShape->ResetBounds();
//	delete pGP;
//}
//
//void CGKShapeOpt::SetPathData(PathData& pd, std::vector<PointF>& pts) {
//	pd.Count = pts.size();
//	if (pd.Points) {
//		delete[]pd.Points;
//	}
//	pd.Points = new PointF[pts.size()];
//	for (int i = 0; i < pts.size(); i++) {
//		pd.Points[i] = pts[i];
//	}
//}
//
//BOOL CGKShapeOpt::RemoveSamePoint(PathData& pd, double dError) {
//	std::vector<PointF>	points;
//	int					i = 0;
//	BOOL				bRet = FALSE;
//
//	if (pd.Count <= 1) {
//		return bRet;
//	}
//
//	//删除间隔的重叠点中间的点
//	points.clear();
//	points.push_back(pd.Points[0]);
//	for (i = 1; i < pd.Count; i++) {
//		if (points.size() == 1) {
//			points.push_back(pd.Points[i]);
//		}
//		else {
//			if (CGKMath::CalDistance(pd.Points[i], points[points.size() - 1]) <= dError) {
//
//			}
//			else if (CGKMath::CalDistance(pd.Points[i], points[points.size() - 2]) <= dError) {
//				points.pop_back();
//			}
//			else {
//				points.push_back(pd.Points[i]);
//			}
//		}
//	}
//
//	if (points.size() != pd.Count) {
//		SetPathData(pd, points);
//		bRet = TRUE;
//	}
//
//	points.clear();
//
//	return bRet;
//}
//BOOL CGKShapeOpt::RemoveMidPoint(PathData& pd) {
//	std::vector<PointF>	points;
//	int					i = 0;
//	BOOL				bRet = FALSE;
//	PointF				P1, P2, P3;
//
//	if (pd.Count <= 2) {
//		return bRet;
//	}
//
//	points.clear();
//	points.push_back(pd.Points[0]);
//	for (i = 1; i < pd.Count - 1; i++) {
//		P1 = points[points.size() - 1];
//		P2 = pd.Points[i];
//		P3 = pd.Points[i + 1];
//		if (!CGKMath::InSegment(P2, P1, P3)) {
//			points.push_back(P2);
//		}
//	}
//	points.push_back(pd.Points[pd.Count - 1]);
//	if (points.size() != pd.Count) {
//		SetPathData(pd, points);
//		bRet = TRUE;
//	}
//
//	points.clear();
//
//	return bRet;
//}
//
//BOOL CGKShapeOpt::IsSame(CGKShape* pShape1, CGKShape* pShape2, double dError) {
//	if (!pShape1 || !pShape2 || pShape1 == pShape2) {
//		return FALSE;
//	}
//
//	if (pShape2->GetShapeType() != pShape2->GetShapeType()) {
//		return FALSE;
//	}
//
//	GraphicsPath* pGp1 = pShape1->m_pGP->Clone();
//	GraphicsPath* pGp2 = pShape2->m_pGP->Clone();
//
//	PathData		pd1, pd2;
//	pGp1->GetPathData(&pd1);
//	pGp2->GetPathData(&pd2);
//
//	if (abs(pd1.Count - pd2.Count) > 1) {
//		delete pGp1;
//		delete pGp2;
//		return FALSE;
//	}
//
//	//比较周长
//	double	dLen1 = fabs(len_of_polygon(pd1.Count, pd1.Points));
//	double	dLen2 = fabs(len_of_polygon(pd2.Count, pd2.Points));
//	if (fabs(dLen1 - dLen2) > dError) {
//		delete pGp1;
//		delete pGp2;
//		return FALSE;
//	}
//
//	//比较面积
//	double	dArea1 = fabs(area_of_polygon(pd1.Count, pd1.Points));
//	double	dArea2 = fabs(area_of_polygon(pd2.Count, pd2.Points));
//	if (fabs(dArea1 - dArea2) > dError) {
//		delete pGp1;
//		delete pGp2;
//		return FALSE;
//	}
//
//	delete pGp1;
//	delete pGp2;
//	return TRUE;
//}
//
//BOOL CGKShapeOpt::IsPolygon(CGKShape* pShape) {
//	if (!pShape) {
//		return FALSE;
//	}
//
//	if (pShape->GetShapeType() == EShape_Image) {
//		return FALSE;
//	}
//
//	GraphicsPath* pGPTmp = pShape->m_pGP->Clone();
//	PathData		pd;
//	pGPTmp->GetPathData(&pd);
//
//	if (pd.Count <= 2) {
//		delete pGPTmp;
//		return FALSE;
//	}
//
//	//如果图形中有非点属性则不能处理
//	for (int i = 1; i < pd.Count - 1; i++) {
//		BYTE type = pd.Types[i] & PathPointTypeBezier;
//		if (type == PathPointTypeBezier) {
//			delete pGPTmp;
//			return FALSE;
//		}
//	}
//	delete pGPTmp;
//	return TRUE;
//}
//
//BOOL CGKShapeOpt::SetStartPoint(CGKShape* pShape, PointF point)
//{
//	GraphicsPath* pGP = NULL;
//	int				nIndex;
//	double			T;
//	PathData		pd;
//
//	pGP = pShape->m_pGP->Clone();
//	if (!pShape->IsClosed()) {
//		pGP->GetPathData(&pd);
//		if (pd.Count < 2) {
//			delete pGP;
//			return FALSE;
//		}
//
//		if (Equal_Point(point, pd.Points[pd.Count - 1])) {
//			CGraphicsPathOpt::ChangeStartPoint(pShape->m_pGP, pd.Count - 1, 0);
//			pShape->ReverseDir();//?
//
//		}
//		delete pGP;
//		return TRUE;
//	}
//
//	if (CGraphicsPathOpt::PointInPath(pGP, point, TRUE, nIndex, T)) {
//		CGraphicsPathOpt::ChangeStartPoint(pShape->m_pGP, nIndex, T);
//		delete pGP;
//		return TRUE;
//	}
//
//	delete pGP;
//	return FALSE;
//}
//
//double CGKShapeOpt::GetMinAngle(CGKShape* pShape) {
//	GraphicsPath* pGP = NULL;
//	PathData		pd;
//	int				i;
//	double			dAngle, dMinAngle = PI;
//	BOOL			bClose = FALSE;
//
//
//	pGP = pShape->m_pGP->Clone();
//	pGP->GetPathData(&pd);
//	bClose = IsClose(pd);
//
//	if (pd.Count <= 2) {
//		return PI;
//	}
//
//	for (i = 1; i < pd.Count - 1; i++) {
//		if (CGKMath::CalAngle(pd.Points[i - 1], pd.Points[i], pd.Points[i + 1], dAngle)) {
//			if (dAngle < dMinAngle) {
//				dMinAngle = dAngle;
//			}
//		}
//	}
//
//	if (bClose) {
//		if (CGKMath::CalAngle(pd.Points[pd.Count - 1], pd.Points[0], pd.Points[1], dAngle)) {
//			if (dAngle < dMinAngle) {
//				dMinAngle = dAngle;
//			}
//		}
//		if (CGKMath::CalAngle(pd.Points[pd.Count - 2], pd.Points[pd.Count - 1], pd.Points[0], dAngle)) {
//			if (dAngle < dMinAngle) {
//				dMinAngle = dAngle;
//			}
//		}
//	}
//
//	delete pGP;
//	return dMinAngle;
//}
//BOOL CGKShapeOpt::IsCross(PathData& pd, BOOL bClose, RectF rect, PointF pt1, PointF pt2) {
//	int		j;
//	BOOL	bRet = FALSE;
//	PointF	pt;
//	double	dL, dR, dT, dB;
//
//	if (!rect.Contains(pt1) && !rect.Contains(pt2)) {
//		return FALSE;
//	}
//
//	bClose = IsClose(pd);
//
//	dL = min(pt1.X, pt2.X);
//	dR = max(pt1.X, pt2.X);
//	dT = min(pt1.Y, pt2.Y);
//	dB = max(pt1.Y, pt2.Y);
//
//
//	for (j = 0; j < pd.Count - 1; j++) {
//		//-----------------------------------
//		//提高计算速度的比较
//		if (!IsCanCross(pd.Points[j], pd.Points[j + 1], dL, dR, dT, dB)) {
//			continue;
//		}
//		//提高计算速度的比较
//		//-----------------------------------
//		if (CGKMath::IntersectPoint_Segment(pt1, pt2, pd.Points[j], pd.Points[j + 1], pt)) {
//			bRet = TRUE;
//			break;
//		}
//	}
//
//	if (!bRet && bClose) {
//		if (IsCanCross(pd.Points[0], pd.Points[pd.Count - 1], dL, dR, dT, dB)) {
//			if (CGKMath::IntersectPoint_Segment(pt1, pt2, pd.Points[0], pd.Points[pd.Count - 1], pt)) {
//				bRet = TRUE;
//			}
//		}
//
//	}
//
//	return bRet;
//}
//BOOL CGKShapeOpt::IsCross(CGKShape* pShape1, CGKShape* pShape2) {	//判断图形是否自相交
//	GraphicsPath* pGP1 = NULL;
//	GraphicsPath* pGP2 = NULL;
//	PathData		pd1, pd2;
//	int				i;
//	BOOL			bRet = FALSE, bClose1 = FALSE, bClose2 = FALSE;
//	RectF			rect1, rect2;
//
//	if (pShape1 == pShape2) {
//		return FALSE;
//	}
//
//	rect1 = pShape1->GetBounds();
//	rect2 = pShape2->GetBounds();
//	if (rect1.GetLeft() >= rect2.GetRight()
//		|| rect1.GetRight() <= rect2.GetLeft()
//		|| rect1.GetTop() >= rect2.GetBottom()
//		|| rect1.GetBottom() <= rect2.GetTop()) {
//		return FALSE;
//	}
//
//	pGP1 = pShape1->m_pGP->Clone();
//	pGP2 = pShape2->m_pGP->Clone();
//	pGP1->Flatten(NULL, 0.1);
//	pGP2->Flatten(NULL, 0.1);
//	pGP1->GetPathData(&pd1);
//	pGP2->GetPathData(&pd2);
//	bClose1 = IsClose(pd1);
//	bClose2 = IsClose(pd2);
//
//	for (i = 0; i < pd1.Count - 1; i++) {
//		if (IsCross(pd2, bClose2, rect2, pd1.Points[i], pd1.Points[i + 1])) {
//			bRet = TRUE;
//			break;
//		}
//	}
//
//	if (!bRet && bClose1) {
//		if (IsCross(pd2, bClose2, rect2, pd1.Points[0], pd1.Points[pd1.Count - 1])) {
//			bRet = TRUE;
//		}
//	}
//
//	delete pGP1;
//	delete pGP2;
//	return bRet;
//}
//BOOL CGKShapeOpt::IsCrossSelf(CGKShape* pShape) {	//判断图形是否自相交
//	GraphicsPath* pGP = NULL;
//	PathData		pd;
//	int				i, j;
//	BOOL			bRet = FALSE;
//	PointF			p1, p2, p3, p4, pt;
//
//	if (!pShape) {
//		return FALSE;
//	}
//
//	pGP = pShape->m_pGP->Clone();
//	pGP->Flatten(NULL, 0.1);
//	pGP->GetPathData(&pd);
//
//	for (i = 0; i < pd.Count - 1; i++) {
//		p1 = pd.Points[i];
//		p2 = pd.Points[i + 1];
//		for (j = i + 2; j < pd.Count - 1; j++) {
//			p3 = pd.Points[j];
//			p4 = pd.Points[j + 1];
//			if (j == i + 2 && Equal_Point(p2, p3)) {
//				continue;
//			}
//			if (CGKMath::IntersectPoint_Segment(p1, p2, p3, p4, pt)) {
//				if (NotEqual_Point(p4, pt)) {
//					bRet = TRUE;
//					break;
//				}
//			}
//		}
//		if (bRet) {
//			break;
//		}
//	}
//
//	delete pGP;
//	return bRet;
//}
//
//int CGKShapeOpt::DeleteOverlap(CLineList& lines, double dError) {
//	CGKLine* pLine = NULL;
//	int			nDelCount = 0;
//	long		nCount = 0, i, j;
//
//	nCount = lines.size();
//
//	for (i = 0; i < nCount; i++) {
//		pLine = lines[i];
//		if (!pLine->m_pShape) {
//			continue;
//		}
//		for (j = i + 1; j < nCount; j++) {
//			if (pLine->Equal(lines[j], dError)) {
//				lines[j]->m_pShape = NULL;
//			}
//		}
//	}
//
//	for (i = nCount - 1; i >= 0; i--) {
//		pLine = lines[i];
//		if (!pLine->m_pShape) {
//			lines.erase(i);
//			delete pLine;
//			nDelCount++;
//		}
//	}
//
//	return nDelCount;
//}
//
//int CGKShapeOpt::DeleteOverlap(CLineList& lines1, CLineList& lines2, double dError) {
//	CGKLine* pLine = NULL;
//	int			nCount = 0, nDelCount = 0;
//	long		i, j;
//
//	for (i = 0; i < lines1.size(); i++) {
//		pLine = lines1[i];
//		if (!pLine->m_pShape) {
//			continue;
//		}
//		for (j = 0; j < lines2.size(); j++) {
//			if (pLine->Equal(lines2[j], dError)) {
//				lines2[j]->m_pShape = NULL;
//				break;
//			}
//		}
//	}
//
//	nCount = lines2.size();
//	for (i = nCount - 1; i >= 0; i--) {
//		pLine = lines2[i];
//		if (!pLine->m_pShape) {
//			lines2.erase(i);
//			delete pLine;
//			nDelCount++;
//		}
//	}
//	return nDelCount;
//}
//
//GraphicsPath* CGKShapeOpt::CreateGudieLineArc(PointF P1, PointF P2, BOOL bLeadIn, SGuideLine lla, BOOL bClockwise) {
//	GraphicsPath* pGP = NULL;
//	double			R = lla.dLen;
//	double			A;
//	PointF			P11, P21, P12, P22;
//
//	pGP = new GraphicsPath();
//
//	if (bLeadIn) {
//		if (Equal_Float(P1.X, P2.X)) {
//			//竖直
//			if (P1.Y < P2.Y) {
//				if (!bClockwise) {
//					pGP->AddArc(P1.X, (REAL)(P1.Y - R), R * 2, R * 2, 180, lla.dAngle);
//					pGP->Reverse();
//				}
//				else {
//					pGP->AddArc(P1.X - R * 2, (REAL)(P1.Y - R), R * 2, R * 2, 0, -lla.dAngle);
//					pGP->Reverse();
//				}
//			}
//			else {
//				if (bClockwise) {
//					pGP->AddArc(P1.X, (REAL)(P1.Y - R), R * 2, R * 2, 180, -lla.dAngle);
//					pGP->Reverse();
//				}
//				else {
//					pGP->AddArc(P1.X - R * 2, (REAL)(P1.Y - R), R * 2, R * 2, 0, lla.dAngle);
//					pGP->Reverse();
//				}
//			}
//
//		}
//		else if (Equal_Float(P1.Y, P2.Y)) {
//			//水平
//			if (P1.X < P2.X) {
//				if (bClockwise) {
//					pGP->AddArc((REAL)(P1.X - R), P1.Y, R * 2, R * 2, 270, -lla.dAngle);
//					pGP->Reverse();
//				}
//				else {
//					pGP->AddArc((REAL)(P1.X - R), P1.Y - R * 2, R * 2, R * 2, 90, lla.dAngle);
//					pGP->Reverse();
//				}
//			}
//			else {
//				if (!bClockwise) {
//					pGP->AddArc((REAL)(P1.X - R), P1.Y, R * 2, R * 2, 270, lla.dAngle);
//					pGP->Reverse();
//				}
//				else {
//					pGP->AddArc((REAL)(P1.X - R), P1.Y - R * 2, R * 2, R * 2, 90, -lla.dAngle);
//					pGP->Reverse();
//				}
//			}
//		}
//		else {
//			if (!CGKMath::ParallelLine(P1, P2, R, TRUE, P11, P21)) {
//				delete pGP;
//				return NULL;
//			}
//			if (!CGKMath::ParallelLine(P1, P2, R, FALSE, P12, P22)) {
//				delete pGP;
//				return NULL;
//			}
//
//			if (bClockwise) {
//				if (P1.X < P2.X) {
//					A = acos(fabs(P1.X - P12.X) / R) * 180 / PI;
//					if (P1.Y < P2.Y) {
//						pGP->AddArc((REAL)(P12.X - R), P12.Y - R, R * 2, R * 2, 360 - A, -lla.dAngle);
//						pGP->Reverse();
//					}
//					else {
//						pGP->AddArc((REAL)(P12.X - R), P12.Y - R, R * 2, R * 2, 180 + A, -lla.dAngle);
//						pGP->Reverse();
//					}
//				}
//				else {
//					A = acos(fabs(P12.X - P1.X) / R) * 180 / PI;
//					if (P1.Y > P2.Y) {
//						pGP->AddArc((REAL)(P12.X - R), P12.Y - R, R * 2, R * 2, 180 - A, -lla.dAngle);
//						pGP->Reverse();
//					}
//					else {
//						pGP->AddArc((REAL)(P12.X - R), P12.Y - R, R * 2, R * 2, A, -lla.dAngle);
//						pGP->Reverse();
//					}
//				}
//			}
//			else {
//				if (P1.X < P2.X) {
//					A = acos(fabs(P1.X - P12.X) / R) * 180 / PI;
//					if (P1.Y < P2.Y) {
//						pGP->AddArc((REAL)(P11.X - R), P11.Y - R, R * 2, R * 2, 180 - A, lla.dAngle);
//						pGP->Reverse();
//					}
//					else {
//						pGP->AddArc((REAL)(P11.X - R), P11.Y - R, R * 2, R * 2, 0 + A, lla.dAngle);
//						pGP->Reverse();
//					}
//				}
//				else {
//					A = acos(fabs(P12.X - P1.X) / R) * 180 / PI;
//					if (P1.Y > P2.Y) {
//						pGP->AddArc((REAL)(P11.X - R), P11.Y - R, R * 2, R * 2, 0 - A, lla.dAngle);
//						pGP->Reverse();
//					}
//					else {
//						pGP->AddArc((REAL)(P11.X - R), P11.Y - R, R * 2, R * 2, 180 + A, lla.dAngle);
//						pGP->Reverse();
//					}
//				}
//			}
//
//		}
//	}
//	else {
//		if (Equal_Float(P1.X, P2.X)) {
//			//竖直
//			if (P1.Y < P2.Y) {
//				if (!bClockwise) {
//					pGP->AddArc(P2.X, (REAL)(P2.Y - R), R * 2, R * 2, 180, -lla.dAngle);
//				}
//				else {
//					pGP->AddArc(P2.X - R * 2, (REAL)(P2.Y - R), R * 2, R * 2, 0, lla.dAngle);
//				}
//			}
//			else {
//				if (bClockwise) {
//					pGP->AddArc(P2.X, (REAL)(P2.Y - R), R * 2, R * 2, 180, lla.dAngle);
//				}
//				else {
//					pGP->AddArc(P2.X - R * 2, (REAL)(P2.Y - R), R * 2, R * 2, 0, -lla.dAngle);
//				}
//			}
//
//		}
//		else if (Equal_Float(P1.Y, P2.Y)) {
//			//水平
//			if (P1.X < P2.X) {
//				if (bClockwise) {
//					pGP->AddArc((REAL)(P2.X - R), P2.Y, R * 2, R * 2, 270, lla.dAngle);
//				}
//				else {
//					pGP->AddArc((REAL)(P2.X - R), P2.Y - R * 2, R * 2, R * 2, 90, -lla.dAngle);
//				}
//			}
//			else {
//				if (!bClockwise) {
//					pGP->AddArc((REAL)(P2.X - R), P2.Y, R * 2, R * 2, 270, -lla.dAngle);
//				}
//				else {
//					pGP->AddArc((REAL)(P2.X - R), P2.Y - R * 2, R * 2, R * 2, 90, lla.dAngle);
//				}
//			}
//		}
//		else {
//			if (!CGKMath::ParallelLine(P1, P2, R, TRUE, P11, P21)) {
//				delete pGP;
//				return NULL;
//			}
//			if (!CGKMath::ParallelLine(P1, P2, R, FALSE, P12, P22)) {
//				delete pGP;
//				return NULL;
//			}
//
//			if (bClockwise) {
//				if (P1.X < P2.X) {
//					A = acos(fabs(P1.X - P12.X) / R) * 180 / PI;
//					if (P1.Y < P2.Y) {
//						pGP->AddArc((REAL)(P22.X - R), P22.Y - R, R * 2, R * 2, 360 - A, lla.dAngle);
//					}
//					else {
//						pGP->AddArc((REAL)(P22.X - R), P22.Y - R, R * 2, R * 2, 180 + A, lla.dAngle);
//					}
//				}
//				else {
//					A = acos(fabs(P12.X - P1.X) / R) * 180 / PI;
//					if (P1.Y > P2.Y) {
//						pGP->AddArc((REAL)(P22.X - R), P22.Y - R, R * 2, R * 2, 180 - A, lla.dAngle);
//					}
//					else {
//						pGP->AddArc((REAL)(P22.X - R), P22.Y - R, R * 2, R * 2, A, lla.dAngle);
//					}
//				}
//			}
//			else {
//				if (P1.X < P2.X) {
//					A = acos(fabs(P1.X - P12.X) / R) * 180 / PI;
//					if (P1.Y < P2.Y) {
//						pGP->AddArc((REAL)(P21.X - R), P21.Y - R, R * 2, R * 2, 180 - A, -lla.dAngle);
//					}
//					else {
//						pGP->AddArc((REAL)(P21.X - R), P21.Y - R, R * 2, R * 2, 0 + A, -lla.dAngle);
//					}
//				}
//				else {
//					A = acos(fabs(P12.X - P1.X) / R) * 180 / PI;
//					if (P1.Y > P2.Y) {
//						pGP->AddArc((REAL)(P21.X - R), P21.Y - R, R * 2, R * 2, 0 - A, -lla.dAngle);
//					}
//					else {
//						pGP->AddArc((REAL)(P21.X - R), P21.Y - R, R * 2, R * 2, 180 + A, -lla.dAngle);
//					}
//				}
//			}
//
//		}
//	}
//
//	return pGP;
//}
//
//BOOL CGKShapeOpt::GetGuideLineArcCenterPoint(PointF P1, PointF P2, BOOL bLeadIn, SGuideLine lla, BOOL bClockwise, PointF& ptCenter) {
//	double	R = lla.dLen;
//	PointF	P11, P21, P12, P22;
//
//	if (bLeadIn) {
//		if (Equal_Float(P1.X, P2.X)) {
//			//竖直
//			if (P1.Y < P2.Y) {
//				if (!bClockwise) {
//					ptCenter.X = P1.X + R;
//					ptCenter.Y = P1.Y;
//				}
//				else {
//					ptCenter.X = P1.X - R;
//					ptCenter.Y = P1.Y;
//				}
//			}
//			else {
//				if (bClockwise) {
//					ptCenter.X = P1.X + R;
//					ptCenter.Y = P1.Y;
//				}
//				else {
//					ptCenter.X = P1.X - R;
//					ptCenter.Y = P1.Y;
//				}
//			}
//
//		}
//		else if (Equal_Float(P1.Y, P2.Y)) {
//			//水平
//			if (P1.X < P2.X) {
//				if (bClockwise) {
//					ptCenter.X = P1.X;
//					ptCenter.Y = P1.Y + R;
//				}
//				else {
//					ptCenter.X = P1.X;
//					ptCenter.Y = P1.Y - R;
//				}
//			}
//			else {
//				if (!bClockwise) {
//					ptCenter.X = P1.X;
//					ptCenter.Y = P1.Y + R;
//				}
//				else {
//					ptCenter.X = P1.X;
//					ptCenter.Y = P1.Y - R;
//				}
//			}
//		}
//		else {
//			if (!CGKMath::ParallelLine(P1, P2, R, TRUE, P11, P21)) {
//				return FALSE;
//			}
//			if (!CGKMath::ParallelLine(P1, P2, R, FALSE, P12, P22)) {
//				return FALSE;
//			}
//
//			if (bClockwise) {
//				ptCenter = P12;
//			}
//			else {
//				ptCenter = P11;
//			}
//		}
//	}
//	else {
//		if (Equal_Float(P1.X, P2.X)) {
//			//竖直
//			if (P1.Y < P2.Y) {
//				if (!bClockwise) {
//					ptCenter.X = P2.X + R;
//					ptCenter.Y = P2.Y;
//				}
//				else {
//					ptCenter.X = P2.X - R;
//					ptCenter.Y = P2.Y;
//				}
//			}
//			else {
//				if (bClockwise) {
//					ptCenter.X = P2.X + R;
//					ptCenter.Y = P2.Y;
//				}
//				else {
//					ptCenter.X = P2.X - R;
//					ptCenter.Y = P2.Y;
//				}
//			}
//
//		}
//		else if (Equal_Float(P1.Y, P2.Y)) {
//			//水平
//			if (P1.X < P2.X) {
//				if (bClockwise) {
//					ptCenter.X = P2.X;
//					ptCenter.Y = P2.Y + R;
//				}
//				else {
//					ptCenter.X = P2.X;
//					ptCenter.Y = P2.Y - R;
//				}
//			}
//			else {
//				if (!bClockwise) {
//					ptCenter.X = P2.X;
//					ptCenter.Y = P2.Y + R;
//				}
//				else {
//					ptCenter.X = P2.X;
//					ptCenter.Y = P2.Y - R;
//				}
//			}
//		}
//		else {
//			if (!CGKMath::ParallelLine(P1, P2, R, TRUE, P11, P21)) {
//				return FALSE;
//			}
//			if (!CGKMath::ParallelLine(P1, P2, R, FALSE, P12, P22)) {
//				return FALSE;
//			}
//
//			if (bClockwise) {
//				ptCenter = P22;
//			}
//			else {
//				ptCenter = P21;
//			}
//
//		}
//	}
//
//	return TRUE;
//}
//
//void CGKText::CreateText(SText& text, std::string szText, CGKShapeList& shapesOut) {
//	CStringArray	szRows;
//	UINT			nRows = 0;
//	CGKShapeList	shapesRows;
//	int				y = 0;
//	BOOL			bLeft2Right = TRUE;
//
//	Rows(szText, szRows);
//	nRows = szRows.size();
//
//	if (nRows == 0) {
//		return;
//	}
//
//	for (int i = 0; i < nRows; i++) {
//		CreateRow(text, szRows[i], shapesRows);
//		AdjustHeight(shapesRows, text.dHeight);
//		if (y > 0) {
//			CGKShapeListOpt::MoveOffset(shapesRows, 0, y);
//		}
//		y += (text.dHeight + text.dDisY);
//		if (!bLeft2Right) {
//			POSITION	pos = shapesRows.GetTailPosition();
//			while (pos) {
//				shapesOut.AddTail((CGKShape*)shapesRows.GetPrev(pos));
//			}
//			bLeft2Right = !bLeft2Right;
//		}
//		else {
//			shapesOut.AddTail(shapesRows);
//			bLeft2Right = !bLeft2Right;
//		}
//
//		shapesRows.RemoveAll();
//	}
//
//	if (text.bEndwise && !shapesOut.IsEmpty()) {
//		CGKShapeListOpt::Rotate(shapesOut, 90, PointF(0, 0));
//	}
//}
//void CGKText::AdjustHeight(CGKShapeList& shapes, double dHeight)
//{
//	RectF	rcBoundMm;
//	int		nDir = 1;
//
//	if (shapes.IsEmpty()) {
//		return;
//	}
//
//	rcBoundMm = shapes.GetBounds();
//	if (dHeight < rcBoundMm.Height) {
//		nDir = -1;
//	}
//
//	double	yMove = fabs(dHeight - rcBoundMm.Height);
//	double	xMove = 0;
//
//	if (rcBoundMm.Height <= 0.01) {
//		return;
//	}
//	if (rcBoundMm.Width >= 0.01) {
//		xMove = yMove * rcBoundMm.Width / rcBoundMm.Height;
//	}
//
//	xMove = nDir * xMove;
//	yMove = nDir * yMove;
//
//	if (NotEqual_Zero(yMove)) {
//		RectF	rcPositionGon;
//		int		DragHandleGon;
//
//		CGKShapeListOpt::ChangeSize(shapes, rcBoundMm, EPOS11_BR, xMove, yMove, rcPositionGon, DragHandleGon);
//	}
//}
//
//void CGKText::CreateRow(SText& text, std::string szText, CGKShapeList& shapesOut) {
//	CGKShapeText* pShape = NULL;
//	CString			szLine = szText;
//	UINT			nCharCount = szLine.GetLength();
//	StringFormat	strFormat(StringFormatFlagsNoWrap);
//	INT				style = FontStyleRegular;
//	LPWSTR			wszFaceName = new WCHAR[256];
//	UINT			nLen = 0;
//
//
//	if (text.bItalic) {
//		style |= FontStyleItalic;
//	}
//	if (text.bEndwise) {
//		strFormat.SetFormatFlags(StringFormatFlagsDirectionVertical | StringFormatFlagsNoWrap);
//	}
//
//	CGlobalFun::MChar2WideChar(text.szFaceName, wszFaceName, nLen);
//	Font font(wszFaceName, 12, style, UnitPoint, NULL);
//	delete[] wszFaceName;
//
//	if (nCharCount > 0) {
//		pShape = new CGKShapeText(szLine, font, strFormat, PointF(0, 0));
//		CGKShapeText::In2Out(pShape);
//
//		if (text.bEndwise) {
//			CGKShapeOpt::Rotate(pShape, -90);
//		}
//
//		CGKShapeList	shapes;
//		pShape->BreakUpToShapes(shapes);
//		shapesOut.AddTail(shapes);
//	}
//}
//void CGKText::Rows(std::string szText, CStringArray& szRows) {
//	CString		szLine;
//	int			i;
//
//	if (szText.GetLength() == 0) {
//		return;
//	}
//
//	//分行
//	szText.Replace("\r\n", "\n");
//	for (i = 0; i < szText.GetLength(); i++) {
//		if (szText.GetAt(i) == '\n') {
//			szRows.Add(szLine);
//			szLine = "";
//		}
//		else {
//			szLine += szText.GetAt(i);
//		}
//	}
//	if (szLine.GetLength() > 0) {
//		szRows.Add(szLine);
//	}
//}
//
//void CGKText::CreateSerial(STextSerial& ts, std::string& szTextOut) {
//	int		nRow, nCol, nSerial;
//	int		nStartSerial = ts.nSerial;
//	CString	szItem, szFormat;
//
//	szFormat.Format("%%s%%0%dd%%s ", ts.nSerialCount);
//
//	szTextOut = "";
//	if (ts.bHoziAdd) {
//		nSerial = ts.nSerial;
//		for (nRow = 0; nRow < ts.nCountY; nRow++) {
//			for (nCol = 0; nCol < ts.nCountX; nCol++) {
//				szItem.Format(szFormat, ts.szPrefix, nSerial, ts.szSuffix);
//				szTextOut += szItem;
//				nSerial += ts.nAdd;
//			}
//			szTextOut += "\r\n";
//		}
//	}
//	else {
//		nSerial = ts.nSerial;
//		for (nRow = 0; nRow < ts.nCountY; nRow++) {
//			nSerial = nStartSerial + ts.nAdd * nRow;
//			for (nCol = 0; nCol < ts.nCountX; nCol++) {
//				szItem.Format(szFormat, ts.szPrefix, nSerial, ts.szSuffix);
//				szTextOut += szItem;
//				nSerial += (ts.nAdd * ts.nCountY);
//			}
//			szTextOut += "\r\n";
//		}
//	}
//}
//
//static void FormateDate(ETextDateType type, CTime& tm, std::string& szItem) {
//	switch (type) {
//	case ETextDateYMD_C:
//		szItem.Format("%04d年%02d月%02d日 ", tm.GetYear(), tm.GetMonth(), tm.GetDay());
//		break;
//	case ETextDateYMD_E:
//		szItem.Format("%04d\/%02d\/%02d ", tm.GetYear(), tm.GetMonth(), tm.GetDay());
//		break;
//	case ETextDateYMD_D:
//		szItem.Format("%04d%02d%02d ", tm.GetYear(), tm.GetMonth(), tm.GetDay());
//		break;
//	case ETextDateDMY_E:
//		szItem.Format("%02d\/%02d\/%04d ", tm.GetDay(), tm.GetMonth(), tm.GetYear());
//		break;
//	default:
//		szItem.Format("%04d\/%02d\/%02d ", tm.GetYear(), tm.GetMonth(), tm.GetDay());
//		break;
//	}
//}
//
//void CGKText::CreateDay(STextDate& td, std::string& szTextOut) {
//	int			nRow, nCol;
//	CString		szItem;
//	CTime		tm(td.nYear, td.nMonth, td.nDay, 0, 0, 0);
//	CTime		tmStart = tm;
//	CTimeSpan	ts(td.nAdd, 0, 0, 0);
//
//	szTextOut = "";
//	if (td.bHoziAdd) {
//		for (nRow = 0; nRow < td.nCountY; nRow++) {
//			for (nCol = 0; nCol < td.nCountX; nCol++) {
//				FormateDate(td.type, tm, szItem);
//				szTextOut += szItem;
//				tm += ts;
//			}
//			szTextOut += "\r\n";
//		}
//	}
//	else {
//		for (nRow = 0; nRow < td.nCountY; nRow++) {
//			tm = tmStart + CTimeSpan(td.nAdd * nRow, 0, 0, 0);
//			for (nCol = 0; nCol < td.nCountX; nCol++) {
//				FormateDate(td.type, tm, szItem);
//				szTextOut += szItem;
//				tm += CTimeSpan(td.nAdd * td.nCountY, 0, 0, 0);
//			}
//			szTextOut += "\r\n";
//		}
//	}
//}
//
//CGKShapeText::CGKShapeText()
//{
//	m_text = TEXT("Text");
//	m_pFont = new Font(FontFamily::GenericSansSerif(), 24);
//	m_pStringFormat = new StringFormat(StringFormatFlagsNoWrap);
//
//	FontFamily family;
//	m_pFont->GetFamily(&family);
//	RectF bounds;
//	m_pGP->GetBounds(&bounds);
//
//	WCHAR* pWString = new WCHAR[m_text.size()];
//	for (size_t i = 0; i < m_text.size(); i++)
//	{
//		pWString[i] = m_text[i];
//	}
//	m_pGP->AddString(pWString, m_text.size(), &family, m_pFont->GetStyle(), m_pFont->GetSize(), bounds, m_pStringFormat);
//	delete[] pWString;
//
//	m_shapeType = EShape_Text;
//}
//
//
//CGKShapeText::CGKShapeText(CGKShapeText* pTextShape) :CGKShape(pTextShape)
//{
//	m_text = convert(pTextShape->GetText().c_str());
//
//	m_pFont = pTextShape->GetFont()->Clone();
//	m_pStringFormat = pTextShape->GetStringFormat()->Clone();
//
//	m_shapeType = EShape_Text;
//}
//
//CGKShapeText::CGKShapeText(CString text, Font& font, StringFormat& stringFormat)
//{
//	FontFamily	family;
//	RectF		bounds;
//
//	m_text = convert(text.c_str());
//	m_pFont = font.Clone();
//	m_pStringFormat = stringFormat.Clone();
//
//	m_pFont->GetFamily(&family);
//	m_pGP->GetBounds(&bounds);
//
//	LPWSTR	lpszW = new WCHAR[256];
//	UINT	nLen = 0;
//	CGlobalFun::MChar2WideChar(m_text, lpszW, nLen);
//	if (nLen > 0) {
//		m_pGP->AddString(lpszW, nLen, &family, m_pFont->GetStyle(), m_pFont->GetSize(), bounds, m_pStringFormat);
//	}
//	delete[] lpszW;
//
//	m_shapeType = EShape_Text;
//}
//
//
//CGKShapeText::CGKShapeText(CString text, Font& font, StringFormat& stringFormat, PointF pt)
//{
//	FontFamily* family = new FontFamily;
//	m_text = text;
//	m_pFont = font.Clone();
//	m_pStringFormat = stringFormat.Clone();
//
//	m_pFont->GetFamily(family);
//
//	LPWSTR	lpszW = new WCHAR[256];
//	UINT	nLen = 0;
//	CGlobalFun::MChar2WideChar(m_text, lpszW, nLen);
//	if (nLen > 0) {
//		m_pGP->AddString(lpszW, nLen, family, m_pFont->GetStyle(), m_pFont->GetSize(), pt, m_pStringFormat);
//	}
//	delete[] lpszW;
//
//	m_shapeType = EShape_Text;
//}
//
//CGKShapeText::~CGKShapeText()
//{
//	if (m_pFont)
//	{
//		delete m_pFont;
//	}
//	if (m_pStringFormat)
//	{
//		delete m_pStringFormat;
//	}
//}
