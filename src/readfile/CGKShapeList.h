#pragma once
//#include "graphMath.h"
//class CGKShapeOpt;
//class CGKShapeList;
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
//class CGKShape
//{
//public:
//	CGKShape();
//	CGKShape(CGKShape*);
//	CGKShape(GraphicsPath*);
//	virtual ~CGKShape();
//	virtual CGKShape* Clone();
//	PointF	GetMmCenter();
//	RectF	GetBounds();
//	void	ResetBounds();
//	CGKShape* CreateLeadOut();
//	CGKShape* CreateLeadIn();
//	void	CloseShape();
//	BOOL	IsClosed();
//	void	Init();
//	EShapeType GetShapeType();
//
//	ULONG			m_nID;			//图形唯一id, 用于手动排序标识图形
//	DWORD			m_dwAddr;		//this,用于群组
//	GraphicsPath* m_pGP;			//路径MM
//
//	GraphicsPath* m_pGPTmp;		//临时路径
//	PathData		m_pdTmp;
//
//	RectF			m_rcBoundsMm;		//图形的外接矩形
//
//	UINT			m_nLayerIndex;		//图层号，对应不同的颜色 
//
//	int				m_nStartPosI;		//切割点索引
//	double			m_dStartPosR;		//0 ~1之间的值
//
//	//SBridge			m_bridge;			//桥位
//	//SShapeGuideLine	m_sgl;				//引线属性
//	EShapeType		m_shapeType;
//	BOOL			m_bLocked;
//	BOOL			m_bVisible;
//	BOOL			m_bSelected;	//是否选中(为了加快刷新速度)
//	BOOL				m_bResetMmBounds;		//如果为TRUE, 要重新计算外接矩形
//	COLORREF			m_color;		//图形颜色
//	LASER_WORK_METHOD	m_workMethod;	//生成图层信息时用到
//};
//typedef CGKShape* CGKShapeP;
//using POSITION = std::vector<CGKShape*>::iterator;
//
//
//class CGKShapeList
//{
//public:
//	CGKShapeList() {}
//
//
//public:
//	void		Clone(CGKShapeList& shapes);
//
//	BOOL		Swap(POSITION pos1, POSITION pos2);			//调用时保存pos1在前面pos2在后面
//	BOOL		Swap(CGKShape* pShape1, CGKShape* pShape2);	//调用时保存pShape1在前面pShape2在后面
//
//	void		RemoveAt(POSITION  index);
//	POSITION	Remove(CGKShape*);
//	POSITION	AddTail(CGKShape* newElement);
//	void		AddTail(CGKShapeList& newList);
//	void		RemoveAll();
//	void		SetAt(POSITION pos, CGKShape* newElement);
//	POSITION	InsertAfter(POSITION position, CGKShape* newElement);
//	POSITION	InsertBefore(POSITION position, CGKShape* newShape);
//
//	RectF		GetBounds();
//	Rect		GetUIBounds();
//	void		Move(float offsetx, float offsety);
//	void		ClearAndDelete();
//
//	POSITION	FindShape(CGKShape* pShape);
//	int			CountImageShape();
//
//	POSITION	GetHeadShapePos();
//	CGKShape* GetNextShape(POSITION& pos);
//	CGKShape* GetHeadShape();
//	CGKShape* GetTailShape();
//	POSITION	GetBy(long nIndex);
//	long		GetIndex(CGKShape* pShape);
//
//	void		SetSelectFlag(BOOL bSelected);
//
//private:
//	CGKShape* RemoveHead();
//	std::vector<CGKShape*> m_list;
//};