#pragma once
//#include <string>
//#include <vector>
//#include <list>
//#include <algorithm>
//#include "CGKShapeList.h"
//
//#pragma warning(disable : 4996)
//using CStringArray = std::vector<std::string>;
//using CString = std::string;
//
//template<class T>
//class CGKList {
//public:
//	CGKList() {}
//	~CGKList() {
//		Destroy();
//	}
//	void push_back(T* pItem) {
//		if (pItem) {
//			list.push_back(pItem);
//		}
//	}
//	void push_back(T& item) {
//		T* pAdd = new T;
//		*pAdd = item;
//		list.push_back(pAdd);
//	}
//	void pop_back() {
//		list.pop_back();
//	}
//	void Destroy() {
//		T* pItem = NULL;
//		while (list.size() > 0) {
//			pItem = last();
//			list.pop_back();
//			delete pItem;
//		}
//	}
//	bool Delete(int nIndex) {
//		T* pItem = NULL;
//
//		if (nIndex < 0 || nIndex >= list.size()) {
//			return false;
//		}
//		pItem = list[nIndex];
//		list.erase(list.begin() + nIndex);
//		delete pItem;
//		return true;
//	}
//	bool erase(int nIndex) {
//		if (nIndex < 0 || nIndex >= list.size()) {
//			return false;
//		}
//		list.erase(list.begin() + nIndex);
//		return true;
//	}
//	void insert(int nIndex, T& item) {
//		T* pAdd = new T;
//		*pAdd = item;
//		if (nIndex < 0) {
//			list.insert(list.begin(), pAdd);
//			return;
//		}
//		if (nIndex >= list.size()) {
//			list.push_back(pAdd);
//			return;
//		}
//		list.insert(list.begin() + nIndex, pAdd);
//	}
//	void insert(int nIndex, T* item) {
//		T* pAdd = item;
//		if (nIndex < 0) {
//			list.insert(list.begin(), pAdd);
//			return;
//		}
//		if (nIndex >= list.size()) {
//			list.push_back(pAdd);
//			return;
//		}
//		list.insert(list.begin() + nIndex, pAdd);
//	}
//	void clear() {
//		list.clear();
//	}
//	long size() const {
//		return list.size();
//	}
//
//	T* operator [](long nIndex) {
//		return list[nIndex];
//	}
//
//	T* first() {
//		return list[0];
//	}
//	T* last() {
//		return list[list.size() - 1];
//	}
//private:
//	std::vector<T*>	list;
//};
//
//
//struct SText {
//	char	szFaceName[64];	//字体名
//	BOOL	bItalic;	//斜体
//	BOOL	bEndwise;	//纵向
//	double	dHeight;	//字高
//	double	dDisY;		//行距
//
//	SText() {
//		bEndwise = FALSE;
//		bItalic = FALSE;
//		dHeight = 10;
//		dDisY = 4;
//		memset(szFaceName, 0, sizeof(szFaceName));
//		strcpy(szFaceName, "Arial");
//	}
//};
//
//enum ETextDateType {
//	ETextDateYMD_C = 0,	//2015年06月17日
//	ETextDateYMD_E,		//2015/06/17
//	ETextDateYMD_D,		//20150617
//	ETextDateDMY_E,		//17/06/2015
//};
//
//struct STextTemplate {
//	UINT	nAdd;			//增量
//	UINT	nCountX;		//X方向个数
//	UINT	nCountY;		//Y方向个数
//	BOOL	bHoziAdd;		//增量在水平方向
//	STextTemplate() {
//		nAdd = 1;
//		nCountX = 1;
//		nCountY = 1;
//		bHoziAdd = TRUE;
//	}
//};
//
//struct STextDate : public STextTemplate {
//	UINT	nYear;
//	BYTE	nMonth;
//	BYTE	nDay;
//	ETextDateType	type;
//	STextDate() {
//		nYear = 2014;
//		nMonth = 3;
//		nDay = 15;
//		type = ETextDateYMD_E;
//	}
//};
//
//struct STextSerial : public STextTemplate {
//	char	szPrefix[12];	//前缀
//	char	szSuffix[12];	//后缀
//	UINT	nSerial;		//序号
//	UINT	nSerialCount;	//序号位数
//
//	STextSerial() {
//		nSerial = 0;
//		nSerialCount = 4;
//		memset(szPrefix, 0, sizeof(szPrefix));
//		memset(szSuffix, 0, sizeof(szSuffix));
//	}
//};
//
//enum EShapeType {
//	EShape_Shape = 1,
//	EShape_Rect,
//	EShape_Ellipse,
//	EShape_BezLine,
//	EShape_Line,
//	EShape_Image,
//	EShape_Text,
//	EShape_Set
//};
//
//class CGKShapeText : public CGKShape
//{
//public:
//	
//	CGKShapeText();
//	CGKShapeText(CGKShapeText* pFontShape);
//	CGKShapeText(CString text, Font& font, StringFormat& stringFormat);
//	CGKShapeText(CString text, Font& font, StringFormat& stringFormat, PointF pt);
//	virtual ~CGKShapeText();
//
//	//virtual BOOL SerializeEx(CFile* pFile, BOOL bIfRead, EPjtVersion ver);
//
//public:
//	void BreakUpToShapes(CGKShapeList& shapes);
//
//public:
//	static void Combine(CGKShapeText* pShape, CGKShapeList& shapes);
//	static void In2Out(CGKShapeText* pShape);
//	static void Create(CString szText, Font& font, StringFormat& stringFormat, PointF pt, CGKShapeList& shapesText);
//protected:
//	std::wstring  m_text; //必需是宽字符串
//	StringFormat* m_pStringFormat;
//	Font* m_pFont;
//
//public:
//	CString  GetText();
//	void SetText(CString text);
//	StringFormat* GetStringFormat();
//	void SetStringFormat(StringFormat stringformat);
//	Font* GetFont();
//	void SetFont(Font font);
//
//	virtual CGKShape* Clone()
//	{
//		return new CGKShapeText(this);
//	}
//
//	virtual void SmoothPath(float fSmoothPre)
//	{
//		return;
//	}
//
//	virtual void CloseShape(CGKShapeList* pShapeList)
//	{
//		return;
//	}
//
//	virtual void CombineLayerUiPath(GraphicsPath* CompositePath, double dMmPerPixel)
//	{
//		GraphicsPath* pUiPath = GetUIClonePath(dMmPerPixel);
//		CompositePath->AddPath(pUiPath, FALSE);
//		delete pUiPath;
//	}
//
//};
//
//class CGKText
//{
//public:
//	static void CreateSerial(STextSerial& ts, std::string& szTextOut);
//	static void CreateDay(STextDate& td, std::string& szTextOut);
//	static void	CreateText(SText& text, std::string szText, CGKShapeList& shapesOut);
//private:
//	static void	CreateRow(SText& text, std::string szText, CGKShapeList& shapesOut);
//	static void Rows(std::string szText, CStringArray& szRows);	//分行
//	static void AdjustHeight(CGKShapeList& shapes, double dHeight);
//
//};
//
//#define LINE_TYPE_NONE		1
//#define LINE_TYPE_SEGMENT	2
//#define LINE_TYPE_BEZIER	3
//
//class CGKLine
//{
//public:
//
//	CGKLine() {}
//	virtual ~CGKLine() {}
//
//	virtual int GetLineType()
//	{
//		return LINE_TYPE_NONE;
//	}
//
//	virtual BOOL Equal(CGKLine* line, float error_mm)
//	{
//		return FALSE;
//	}
//
//public:
//	CGKShape* m_pShape = nullptr;
//
//};
//
//typedef CGKLine* CGKLineP;
//
//class CGKSegment : public CGKLine
//{
//public:
//
//	CGKSegment()
//	{
//		m_p[0] = PointF(0, 0);
//		m_p[1] = PointF(0, 0);
//	}
//	CGKSegment(PointF p1, PointF p2)
//	{
//		m_p[0] = p1;
//		m_p[1] = p2;
//	}
//	virtual ~CGKSegment() {}
//
//	virtual int GetLineType()
//	{
//		return LINE_TYPE_SEGMENT;
//	}
//
//	virtual BOOL Equal(CGKLine* line, float error_mm)
//	{
//		if (line == this) {
//			return FALSE;
//		}
//		if (line->GetLineType() == LINE_TYPE_SEGMENT)
//		{
//			CGKSegment* TPLine = (CGKSegment*)line;
//			if (!(fabs(m_p[0].X - TPLine->m_p[0].X) > error_mm
//				|| fabs(m_p[0].Y - TPLine->m_p[0].Y) > error_mm
//				|| fabs(m_p[1].X - TPLine->m_p[1].X) > error_mm
//				|| fabs(m_p[1].Y - TPLine->m_p[1].Y) > error_mm))
//			{
//				return TRUE;
//			}
//
//			if (!(fabs(m_p[0].X - TPLine->m_p[1].X) > error_mm
//				|| fabs(m_p[0].Y - TPLine->m_p[1].Y) > error_mm
//				|| fabs(m_p[1].X - TPLine->m_p[0].X) > error_mm
//				|| fabs(m_p[1].Y - TPLine->m_p[0].Y) > error_mm))
//			{
//				return TRUE;
//			}
//		}
//
//		return FALSE;
//	}
//
//public:
//	PointF	m_p[2];
//
//};
//
//class CGKBezier : public CGKLine
//{
//public:
//
//	CGKBezier()
//	{
//		m_p[0] = PointF(0, 0);
//		m_p[1] = PointF(0, 0);
//		m_p[2] = PointF(0, 0);
//		m_p[3] = PointF(0, 0);
//	}
//	CGKBezier(PointF p1, PointF p2, PointF p3, PointF p4)
//	{
//		m_p[0] = p1;
//		m_p[1] = p2;
//		m_p[2] = p3;
//		m_p[3] = p4;
//	}
//	virtual ~CGKBezier() {}
//
//	virtual int GetLineType()
//	{
//		return LINE_TYPE_BEZIER;
//	}
//
//	virtual BOOL Equal(CGKLine* line, float error_mm) {
//		if (line == this) {
//			return FALSE;
//		}
//
//		if (line->GetLineType() == LINE_TYPE_BEZIER)
//		{
//			CGKBezier* TPLine = (CGKBezier*)line;
//			if (!(fabs(m_p[0].X - TPLine->m_p[0].X) > error_mm
//				|| fabs(m_p[0].Y - TPLine->m_p[0].Y) > error_mm
//				|| fabs(m_p[1].X - TPLine->m_p[1].X) > error_mm
//				|| fabs(m_p[1].Y - TPLine->m_p[1].Y) > error_mm
//				|| fabs(m_p[2].X - TPLine->m_p[2].X) > error_mm
//				|| fabs(m_p[2].Y - TPLine->m_p[2].Y) > error_mm
//				|| fabs(m_p[3].X - TPLine->m_p[3].X) > error_mm
//				|| fabs(m_p[3].Y - TPLine->m_p[3].Y) > error_mm))
//			{
//				return TRUE;
//			}
//
//			if (!(fabs(m_p[0].X - TPLine->m_p[3].X) > error_mm
//				|| fabs(m_p[0].Y - TPLine->m_p[3].Y) > error_mm
//				|| fabs(m_p[1].X - TPLine->m_p[2].X) > error_mm
//				|| fabs(m_p[1].Y - TPLine->m_p[2].Y) > error_mm
//				|| fabs(m_p[2].X - TPLine->m_p[1].X) > error_mm
//				|| fabs(m_p[2].Y - TPLine->m_p[1].Y) > error_mm
//				|| fabs(m_p[3].X - TPLine->m_p[0].X) > error_mm
//				|| fabs(m_p[3].Y - TPLine->m_p[0].Y) > error_mm))
//			{
//				return TRUE;
//			}
//
//			//add by xgm
//			//判断曲线是否在pShape上
//	//		if(IsCurveInShape(m_pShape, TPLine)){
//	//			return TRUE;
//	//		}
//		}
//
//		return FALSE;
//	}
//
//public:
//	PointF	m_p[4];
//};
//
//typedef CGKList<CGKLine>  CLineList;
//
//class CGKShapeOpt
//{
//public:
//	static CGKShape* NewShape(BYTE nShapeType);
//	static void Translate(CGKShape* pShape, float offsetX, float offsetY);
//	static void Scale(CGKShape* pShape, float scaleX, float scaleY, PointF point);
//	static void DKScale(CGKShape* pShape, float scaleX, float scaleY, PointF point);
//	static void Rotate(CGKShape* pShape, float degree, PointF point);
//	static void MirrorHorizontal(CGKShape* pShape, float x);
//	static void MirrorVertical(CGKShape* pShape, float y);
//	static void MirrorVertical(CGKShape* pShape);		//竖直镜像
//	static void MirrorHorizontal(CGKShape* pShape);		//水平镜像
//	static void Rotate(CGKShape* pShape, float degree);	//旋转
//	static void VertDeform(CGKShape* pShape, float baseX, float referenceX, float offsetY);
//	static void HorzDeform(CGKShape* pShape, float baseY, float referenceY, float offsetX);
//	static void ChangeSize1(CGKShape* pShape, RectF rcPostion, EPos11 hitPos, double dbMoveX, double dbMoveY, RectF& rcPositionGon, int& DragHandleGon);
//	static void ChangeSize(CGKShape* pShape, RectF rcPostion, EPos11 hitPos, double dbMoveX, double dbMoveY);
//	static void MoveOffset(CGKShape* pShape, double dbMoveX, double dbMoveY);
//	static void ExpandAndShink(CGKShape* pShape, double dDistance);
//	static void RemoveReversePoint(CGKShape* pShape);		//删除反向节点
//	static void RemoveReversePoint(PathData& pd);			//删除反向节点
//	static BOOL RemoveSamePoint(PathData& pd, double dError);
//	static BOOL RemoveMidPoint(PathData& pd);	//删除直线中间的节点
//	static BOOL IsSame(CGKShape* pShape1, CGKShape* pShape2, double dError);	//判断两个图形是否相同
//	static BOOL IsPolygon(CGKShape* pShape);
//	static BOOL SetStartPoint(CGKShape* pShape, PointF point);
//	static BOOL IsCrossSelf(CGKShape* pShape);	//判断图形是否自相交
//	static BOOL IsCross(CGKShape* pShape1, CGKShape* pShape2);
//	static BOOL IsCross(PathData& pd, BOOL bClose, RectF rect, PointF pt1, PointF pt2);
//	static void SetPathData(PathData& pd, std::vector<PointF>& pts);
//
//	static double GetMinAngle(CGKShape* pShape);
//
//	static int	DeleteOverlap(CLineList& lines, double dError);
//	static int	DeleteOverlap(CLineList& lines1, CLineList& lines2, double dError);
//
//	static GraphicsPath* CreateGudieLineArc(PointF P1, PointF P2, BOOL bLeadIn, SGuideLine lla, BOOL bClockwise);
//	static BOOL				GetGuideLineArcCenterPoint(PointF P1, PointF P2, BOOL bLeadIn, SGuideLine lla, BOOL bClockwise, PointF& ptCenter);
//private:
//	static BOOL DragToChangeSize(RectF rcPostion, EPos11 hitPos
//		, double dbMoveX, double dbMoveY, PointF dptPoint, PointF& dptGonPoint, RectF& rcPositionGon, int& DragHandleGon);
//	static BOOL DragToChangeSize(RectF rcPostion, EPos11 hitPos
//		, double dbMoveX, double dbMoveY, PointF dptPoint, PointF& dptGonPoint);
//
//
//};