//#include "pch.h"
//#include "CGKShapeList.h"
//
//
//CGKShape::CGKShape()
//{
//	Init();
//	m_pGP = new GraphicsPath();
//	//m_color = CGKLayerMgr::LMGetColor1();
//	m_bVisible = TRUE;
//	m_bLocked = FALSE;
//	m_bResetMmBounds = TRUE;
//
//	m_shapeType = EShape_Shape;
//}
//
//
//CGKShape::CGKShape(CGKShape* pShape)
//{
//	Init();
//
//	m_pGP = pShape->m_pGP->Clone();
//	m_bResetMmBounds = pShape->m_bResetMmBounds;
//	m_rcBoundsMm = pShape->m_rcBoundsMm;
//	m_color = pShape->m_color;
//
//	m_nStartPosI = pShape->m_nStartPosI;
//	m_dStartPosR = pShape->m_dStartPosR;
//
//	m_bVisible = TRUE;
//	m_bLocked = pShape->m_bLocked;
//	m_nLayerIndex = pShape->m_nLayerIndex;
//
//	m_shapeType = EShape_Shape;
//
//	//m_sgl = pShape->m_sgl;
//
//}
//
//CGKShape::CGKShape(GraphicsPath* pGeometric)
//{
//	Init();
//
//	m_pGP = pGeometric->Clone();
//	//m_color = CGKLayerMgr::LMGetColor1();
//
//	m_bVisible = TRUE;
//	m_bLocked = FALSE;
//	m_bResetMmBounds = TRUE;
//
//	m_shapeType = EShape_Shape;
//
//}
//
//CGKShape::~CGKShape()
//{
//	DEL_POINT(m_pGP);
//	//ReleaseGPTmp();
//}
//
//CGKShape* CGKShape::Clone()
//{
//	return new CGKShape(this);
//}
//
//PointF CGKShape::GetMmCenter()
//{
//	return PointF();
//}
//
//RectF CGKShape::GetBounds()
//{
//	return RectF();
//}
//
//void CGKShape::ResetBounds()
//{
//}
//
//CGKShape* CGKShape::CreateLeadOut()
//{
//	return nullptr;
//}
//
//CGKShape* CGKShape::CreateLeadIn()
//{
//	return nullptr;
//}
//
//void CGKShape::CloseShape()
//{
//}
//
//BOOL CGKShape::IsClosed()
//{
//	return 0;
//}
//
//void CGKShape::Init()
//{
//	m_dwAddr = (DWORD)this;
//	m_bSelected = FALSE;
//	m_workMethod = LASER_CUT;
//
//	m_nID = 1;
//
//	m_nStartPosI = 0;
//	m_dStartPosR = 0;
//
//	m_pGPTmp = NULL;
//}
//
//EShapeType CGKShape::GetShapeType()
//{
//	return m_shapeType;
//}
//
//// GKShapeList.cpp: implementation of the CGKShapeList class.
////
////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////
//// Construction/Destruction
////////////////////////////////////////////////////////////////////////
//
//
//void CGKShapeList::Clone(CGKShapeList& shapes) {
//	POSITION	pos = m_list.begin();
//	shapes.RemoveAll();
//	while (true) {
//		CGKShape* pShape = GetNextShape(pos)->Clone();
//		if (pShape)
//		{
//			shapes.AddTail(pShape);
//		}
//		else
//		{
//			break;
//		}
//	}
//}
//
//BOOL CGKShapeList::Swap(POSITION pos1, POSITION pos2) {
//	if (pos1 == m_list.end() || pos2 == m_list.end() || pos1 == pos2) {
//		return FALSE;
//	}
//
//	CGKShape* pShape1 = *(pos1);
//	CGKShape* pShape2 = *(pos2);
//
//	return Swap(pShape1, pShape2);
//}
//BOOL CGKShapeList::Swap(CGKShape* pShape1, CGKShape* pShape2) {
//	CGKShape* pShapeBefore = NULL;
//	CGKShape* pShapeAfter = NULL;
//	CGKShape* pShape = NULL;
//	POSITION	posBefore;
//	POSITION	posAfter;
//	POSITION	pos;
//	POSITION	posTmp;
//
//	if (!pShape1 || !pShape2 || pShape1 == pShape2) {
//		return FALSE;
//	}
//
//	pos = m_list.begin();
//	while (true) {
//		posTmp = pos;
//		pShape = GetNextShape(pos);
//		if (pShape == nullptr)
//		{
//			break;
//		}
//		if (pShape == pShape1 || pShape == pShape2) {
//			if (pShapeBefore == NULL) {
//				pShapeBefore = pShape;
//				posBefore = posTmp;
//			}
//			else {
//				pShapeAfter = pShape;
//				posAfter = posTmp;
//				break;
//			}
//		}
//	}
//
//	if (pShapeBefore == *(m_list.begin())) {
//		Remove(pShapeBefore);
//		InsertAfter(posAfter, pShapeBefore);
//		Remove(pShapeAfter);
//		m_list.insert(m_list.begin(), pShapeAfter);
//	}
//	else if (pShapeAfter == m_list.back()) {
//		Remove(pShapeAfter);
//		InsertAfter(posBefore, pShapeAfter);
//		Remove(pShapeBefore);
//		AddTail(pShapeBefore);
//	}
//	else {
//		pos = posBefore;
//		pos -= 1;
//		Remove(pShapeBefore);
//		InsertAfter(posAfter, pShapeBefore);
//		Remove(pShapeAfter);
//		InsertAfter(pos, pShapeAfter);
//	}
//
//	return TRUE;
//}
//
//
//POSITION CGKShapeList::InsertBefore(POSITION position, CGKShape* newShape)
//{
//	return m_list.insert(position, newShape);
//}
//void CGKShapeList::RemoveAt(POSITION  index)
//{
//	m_list.erase(index);
//}
//
//
//CGKShape* CGKShapeList::RemoveHead()
//{
//	if (!m_list.empty())
//	{
//		auto pShape = m_list[0];
//		m_list.erase(m_list.begin());
//		return pShape;
//	}
//	return nullptr;
//}
//
//POSITION CGKShapeList::AddTail(CGKShape* newElement)
//{
//	m_list.push_back(newElement);
//	return m_list.begin() + m_list.size() - 1;
//}
//
//void CGKShapeList::AddTail(CGKShapeList& newList)
//{
//	m_list.insert(m_list.end(), newList.m_list.begin(), newList.m_list.end());
//}
//void CGKShapeList::RemoveAll()
//{
//	m_list.clear();
//}
//void CGKShapeList::SetAt(POSITION pos, CGKShape* newElement)
//{
//	InsertBefore(pos, newElement);
//	RemoveAt(pos);
//}
//POSITION CGKShapeList::InsertAfter(POSITION position, CGKShape* newElement)
//{
//	return m_list.insert(position + 1, newElement);
//}
//
//
//POSITION CGKShapeList::Remove(CGKShape* item)
//{
//
//	for (size_t i = 0; i < m_list.size(); i++)
//	{
//		if (m_list[i] == item)
//		{
//			m_list.erase(m_list.begin() + i);
//			return m_list.begin() + i;
//		}
//	}
//	return m_list.end();
//}
//
//
//RectF CGKShapeList::GetBounds()
//{
//	RectF rect;
//
//	return rect;
//}
//
//
//Rect CGKShapeList::GetUIBounds()
//{
//	Rect		rect, rc;
//	/*CGKShape* pShape = NULL;
//	POSITION	pos = GetHeadPosition();
//	if (pos) {
//		CGKShape* pShape = (CGKShape*)GetNext(pos);
//		rect = pShape->GetUIBounds();
//	}
//
//	int left = rect.GetLeft();
//	int right = rect.GetRight();
//	int top = rect.GetTop();
//	int bottom = rect.GetBottom();
//
//	while (pos) {
//		pShape = (CGKShape*)GetNext(pos);
//		rc = pShape->GetUIBounds();
//
//		if (rc.GetLeft() < left) {
//			left = rc.GetLeft();
//		}
//		if (rc.GetTop() < top) {
//			top = rc.GetTop();
//		}
//
//		if (rc.GetRight() > right) {
//			right = rc.GetRight();
//		}
//		if (rc.GetBottom() > bottom) {
//			bottom = rc.GetBottom();
//		}
//
//	}
//
//	rect.X = left;
//	rect.Y = top;
//	rect.Width = right - left;
//	rect.Height = bottom - top;
//	if (rect.Width == 0) {
//		rect.Width = 1;
//	}
//	if (rect.Height == 0) {
//		rect.Height = 1;
//	}*/
//	return rect;
//}
//
//void CGKShapeList::Move(float offsetx, float offsety)
//{
//	for (auto& pShape : m_list)
//	{
//		CGKShapeOpt::Translate(pShape, offsetx, offsety);
//	}
//}
//
//void CGKShapeList::ClearAndDelete()
//{
//	while (!m_list.empty())
//	{
//		CGKShape* pShape = RemoveHead();
//		delete pShape;
//	}
//}
//
//POSITION CGKShapeList::FindShape(CGKShape* pShape) {
//	POSITION	posFind = m_list.begin();
//	
//	for (const auto& item : m_list)
//	{
//		if (item == pShape)
//		{
//			return posFind;
//		}
//		++posFind;
//	}
//	return m_list.end();
//}
//
//int CGKShapeList::CountImageShape()
//{
//	long ret = 0;
//	for (auto& pShape : m_list)
//	{
//		if (pShape->GetShapeType() == EShape_Image)
//		{
//			ret += 1;
//		}
//	}
//	return ret;
//}
//
//POSITION	CGKShapeList::GetHeadShapePos() {
//	return m_list.begin();
//}
//CGKShape* CGKShapeList::GetNextShape(POSITION& pos) {
//	CGKShape* pShape = NULL;
//	++pos;
//	if (pos == m_list.end())
//	{
//		return nullptr;
//	}
//	pShape = *pos;
//	return pShape;
//}
//
//CGKShape* CGKShapeList::GetHeadShape() {
//	if (m_list.empty()) {
//		return NULL;
//	}
//	return m_list[0];
//}
//
//CGKShape* CGKShapeList::GetTailShape() {
//	if (m_list.empty()) {
//		return NULL;
//	}
//	return m_list.back();
//}
//
//void CGKShapeList::SetSelectFlag(BOOL bSelected) {
//	/*POSITION	pos = GetHeadPosition();
//	while (pos) {
//		CGKShape* pShape = GetNextShape(pos);
//		pShape->Select(bSelected);
//	}*/
//}
//
//POSITION CGKShapeList::GetBy(long nIndex) {
//
//	if (nIndex < 0 || nIndex >= m_list.size()) {
//		return m_list.end();
//	}
//	return m_list.begin() + nIndex;
//}
//
//long CGKShapeList::GetIndex(CGKShape* pShape) {
//	long ret = -1;
//	for (const auto& item : m_list)
//	{
//		ret += 1;
//		if (item == pShape)
//		{
//			return ret;
//		}
//	}
//	return ret;
//}
