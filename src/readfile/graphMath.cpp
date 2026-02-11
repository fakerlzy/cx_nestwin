//#include "pch.h"
//#include "graphMath.h"
//
//// GKMath.cpp: implementation of the CGKMath class.
////
////////////////////////////////////////////////////////////////////////
//
//#define MYLOG	//
//
///*
//计算几何
//
//㈠ 点的基本运算
//1. 平面上两点之间距离 1
//2. 判断两点是否重合 1
//3. 矢量叉乘 1
//4. 矢量点乘 2
//5. 判断点是否在线段上 2
//6. 求一点饶某点旋转后的坐标 2
//7. 求矢量夹角 2
//
//㈡ 线段及直线的基本运算
//1. 点与线段的关系 3
//2. 求点到线段所在直线垂线的垂足 4
//3. 点到线段的最近点 4
//4. 点到线段所在直线的距离 4
//5. 点到折线集的最近距离 4
//6. 判断圆是否在多边形内 5
//7. 求矢量夹角余弦 5
//8. 求线段之间的夹角 5
//9. 判断线段是否相交 6
//10.判断线段是否相交但不交在端点处 6
//11.求线段所在直线的方程 6
//12.求直线的斜率 7
//13.求直线的倾斜角 7
//14.求点关于某直线的对称点 7
//15.判断两条直线是否相交及求直线交点 7
//16.判断线段是否相交，如果相交返回交点 7
//
//㈢ 多边形常用算法模块
//1. 判断多边形是否简单多边形 8
//2. 检查多边形顶点的凸凹性 9
//3. 判断多边形是否凸多边形 9
//4. 求多边形面积 9
//5. 判断多边形顶点的排列方向，方法一 10
//6. 判断多边形顶点的排列方向，方法二 10
//7. 射线法判断点是否在多边形内 10
//8. 判断点是否在凸多边形内 11
//9. 寻找点集的graham算法 12
//10.寻找点集凸包的卷包裹法 13
//11.判断线段是否在多边形内 14
//12.求简单多边形的重心 15
//13.求凸多边形的重心 17
//14.求肯定在给定多边形内的一个点 17
//15.求从多边形外一点出发到该多边形的切线 18
//16.判断多边形的核是否存在 19
//
//㈣ 圆的基本运算
//1 .点是否在圆内 20
//2 .求不共线的三点所确定的圆 21
//
//㈤ 矩形的基本运算
//1.已知矩形三点坐标，求第4点坐标 22
//
//㈥ 常用算法的描述 22
//
//㈦ 补充
//1．两圆关系： 24
//2．判断圆是否在矩形内： 24
//3．点到平面的距离： 25
//4．点是否在直线同侧： 25
//5．镜面反射线： 25
//6．矩形包含： 26
//7．两圆交点： 27
//8．两圆公共面积： 28
//9. 圆和直线关系： 29
//10. 内切圆： 30
//11. 求切点： 31
//12. 线段的左右旋： 31
//13．公式： 32
//*/
///* 需要包含的头文件 */
//
//
///* 常用的常量定义 */
//const double	INF = 1E200;
//const double	EP = 1E-6;
//const int		MAXV = 1200;
//const double	GPI = 3.14159265;
//
///**********************
// *                    *
// *   点的基本运算     *
// *                    *
// **********************/
//
//double dist(PointF p1, PointF p2)                // 返回两点之间欧氏距离 
//{
//	return(sqrt((p1.X - p2.X) * (p1.X - p2.X) + (p1.Y - p2.Y) * (p1.Y - p2.Y)));
//}
//
///******************************************************************************
//r=multiply(sp,ep,op),得到(sp-op)和(ep-op)的叉积
//r>0：ep在矢量opsp的逆时针方向；
//r=0：opspep三点共线；
//r<0：ep在矢量opsp的顺时针方向
//*******************************************************************************/
//double multiply(PointF sp, PointF ep, PointF op)
//{
//	return((sp.X - op.X) * (ep.Y - op.Y) - (ep.X - op.X) * (sp.Y - op.Y));
//}
///*
//r=dotmultiply(p1,p2,op),得到矢量(p1-op)和(p2-op)的点积，如果两个矢量都非零矢量
//r<0：两矢量夹角为锐角；
//r=0：两矢量夹角为直角；
//r>0：两矢量夹角为钝角
//*******************************************************************************/
//double dotmultiply(PointF p1, PointF p2, PointF p0)
//{
//	return ((p1.X - p0.X) * (p2.X - p0.X) + (p1.Y - p0.Y) * (p2.Y - p0.Y));
//}
///******************************************************************************
//判断点p是否在线段l上
//条件：(p在线段l所在的直线上) && (点p在以线段l为对角线的矩形内)
//*******************************************************************************/
//bool PointOnSegment(Segment l, PointF p)
//{
//	return((Equal_Zero(multiply(l.e, p, l.s))) && (((p.X - l.s.X) * (p.X - l.e.X) <= 0) && ((p.Y - l.s.Y) * (p.Y - l.e.Y) <= 0)));
//}
//
//// 返回点p以点o为圆心逆时针旋转alpha(单位：弧度)后所在的位置 
//PointF rotate(PointF o, double alpha, PointF p)
//{
//	PointF tp;
//	p.X -= o.X;
//	p.Y -= o.Y;
//	tp.X = p.X * cos(alpha) - p.Y * sin(alpha) + o.X;
//	tp.Y = p.Y * cos(alpha) + p.X * sin(alpha) + o.Y;
//	return tp;
//}
//
///* 返回顶角在o点，起始边为os，终止边为oe的夹角(单位：弧度)
//	角度小于GPI，返回正值
//	角度大于GPI，返回负值
//	可以用于求线段之间的夹角
//原理：
//	r = dotmultiply(s,e,o) / (dist(o,s)*dist(o,e))
//	r'= multiply(s,e,o)
//
//	r >= 1	angle = 0;
//	r <= -1	angle = -GPI
//	-1<r<1 && r'>0	angle = arccos(r)
//	-1<r<1 && r'<=0	angle = -arccos(r)
//*/
//double angle(PointF o, PointF s, PointF e)
//{
//	double cosfi, fi, norm;
//	double dsx = s.X - o.X;
//	double dsy = s.Y - o.Y;
//	double dex = e.X - o.X;
//	double dey = e.Y - o.Y;
//
//	cosfi = dsx * dex + dsy * dey;
//	norm = (dsx * dsx + dsy * dsy) * (dex * dex + dey * dey);
//	cosfi /= sqrt(norm);
//
//	if (cosfi >= 1.0) return 0;
//	if (cosfi <= -1.0) return -GPI;
//
//	fi = acos(cosfi);
//	if (dsx * dey - dsy * dex > 0) return fi;      // 说明矢量os 在矢量 oe的顺时针方向 
//	return -fi;
//}
//
///*****************************\
//*                             *
//*      线段及直线的基本运算   *
//*                             *
//\*****************************/
//
///* 判断点与线段的关系,用途很广泛
//本函数是根据下面的公式写的，P是点C到线段AB所在直线的垂足
//
//				AC dot AB
//		r =     ---------
//				 ||AB||^2
//			 (Cx-Ax)(Bx-Ax) + (Cy-Ay)(By-Ay)
//		  = -------------------------------
//						  L^2
//
//	r has the following meaning:
//
//		r=0      P = A
//		r=1      P = B
//		r<0		 P is on the backward extension of AB
//		r>1      P is on the forward extension of AB
//		0<r<1	 P is interior to AB
//*/
//double relation(PointF p, Segment l)
//{
//	Segment tl;
//	tl.s = l.s;
//	tl.e = p;
//	return dotmultiply(tl.e, l.e, l.s) / (dist(l.s, l.e) * dist(l.s, l.e));
//}
//
//// 求点C到线段AB所在直线的垂足 P 
//PointF perpendicular(PointF p, Segment l)
//{
//	double r = relation(p, l);
//	PointF tp;
//	tp.X = l.s.X + r * (l.e.X - l.s.X);
//	tp.Y = l.s.Y + r * (l.e.Y - l.s.Y);
//	return tp;
//}
//
///* 求点p到线段l的最短距离,并返回线段上距该点最近的点np
//注意：np是线段l上到点p最近的点，不一定是垂足 */
//double ptolinesegdist(PointF p, Segment l, PointF& np)
//{
//	double r = relation(p, l);
//	if (r < 0)
//	{
//		np = l.s;
//		return dist(p, l.s);
//	}
//	if (r > 1)
//	{
//		np = l.e;
//		return dist(p, l.e);
//	}
//	np = perpendicular(p, l);
//	return dist(p, np);
//}
//
//// 求点p到线段l所在直线的距离,请注意本函数与上个函数的区别  
//double ptoldist(PointF p, Segment l)
//{
//	return fabs(multiply(p, l.e, l.s)) / dist(l.s, l.e);
//}
//
///* 计算点到折线集的最近距离,并返回最近点.
//注意：调用的是ptolineseg()函数 */
//double ptopointset(int vcount, PointF pointset[], PointF p, PointF& q)
//{
//	int i;
//	double cd = double(INF), td;
//	Segment l;
//	PointF tq, cq;
//
//	for (i = 0; i < vcount - 1; i++)
//	{
//		l.s = pointset[i];
//
//		l.e = pointset[i + 1];
//		td = ptolinesegdist(p, l, tq);
//
//		if (td < cd)
//		{
//			cd = td;
//			cq = tq;
//		}
//	}
//	q = cq;
//	return cd;
//}
//
///* 判断圆是否在多边形内.ptolineseg()函数的应用2 */
//bool CircleInsidePolygon(int vcount, PointF center, double radius, PointF polygon[])
//{
//	PointF q;
//	double d;
//	q.X = 0;
//	q.Y = 0;
//	d = ptopointset(vcount, polygon, center, q);
//	if (d < radius || fabs(d - radius) < EP)
//		return true;
//	else
//		return false;
//}
//
///* 返回两个矢量l1和l2的夹角的余弦(-1 --- 1)注意：如果想从余弦求夹角的话，注意反余弦函数的定义域是从 0到GPI */
//double cosine(Segment l1, Segment l2)
//{
//	return (((l1.e.X - l1.s.X) * (l2.e.X - l2.s.X) +
//		(l1.e.Y - l1.s.Y) * (l2.e.Y - l2.s.Y)) / (dist(l1.e, l1.s) * dist(l2.e, l2.s)));
//}
//
//
//// 返回线段l1与l2之间的夹角 单位：弧度 范围(-GPI，GPI) 
//double lsangle(Segment l1, Segment l2)
//{
//	PointF o, s, e;
//	o.X = o.Y = 0;
//
//	s.X = l1.e.X - l1.s.X;
//	s.Y = l1.e.Y - l1.s.Y;
//	e.X = l2.e.X - l2.s.X;
//	e.Y = l2.e.Y - l2.s.Y;
//	return angle(o, s, e);
//}
//
//
//// 如果线段u和v相交(包括相交在端点处)时，返回true 
////
////判断P1P2跨立Q1Q2的依据是：( P1 - Q1 ) × ( Q2 - Q1 ) * ( Q2 - Q1 ) × ( P2 - Q1 ) >= 0。
////判断Q1Q2跨立P1P2的依据是：( Q1 - P1 ) × ( P2 - P1 ) * ( P2 - P1 ) × ( Q2 - P1 ) >= 0。
//bool intersect(Segment u, Segment v)
//{
//	return((max(u.s.X, u.e.X) >= min(v.s.X, v.e.X)) &&                     //排斥实验 
//		(max(v.s.X, v.e.X) >= min(u.s.X, u.e.X)) &&
//		(max(u.s.Y, u.e.Y) >= min(v.s.Y, v.e.Y)) &&
//		(max(v.s.Y, v.e.Y) >= min(u.s.Y, u.e.Y)) &&
//		(multiply(v.s, u.e, u.s) * multiply(u.e, v.e, u.s) >= 0) &&         //跨立实验 
//		(multiply(u.s, v.e, v.s) * multiply(v.e, u.e, v.s) >= 0));
//	return true;
//}
//
//
//// (线段u和v相交)&&(交点不是双方的端点) 时返回true    
//bool intersect_A(Segment u, Segment v)
//{
//	return	((intersect(u, v)) &&
//		(!PointOnSegment(u, v.s)) &&
//		(!PointOnSegment(u, v.e)) &&
//		(!PointOnSegment(v, u.e)) &&
//		(!PointOnSegment(v, u.s)));
//}
//
//// 线段v所在直线与线段u相交时返回true；方法：判断线段u是否跨立线段v  
//bool intersect_l(Segment u, Segment v)
//{
//	return multiply(u.s, v.e, v.s) * multiply(v.e, u.e, v.s) >= 0;
//}
//
//// 根据已知两点坐标，求过这两点的直线解析方程： a*x+b*y+c = 0  (a >= 0)  
//LineParam makeline(PointF p1, PointF p2)
//{
//	LineParam tl;
//	int sign = 1;
//
//	tl.a = p2.Y - p1.Y;
//
//	if (tl.a < 0)
//	{
//		sign = -1;
//		tl.a = sign * tl.a;
//	}
//
//	tl.b = sign * (p1.X - p2.X);
//	tl.c = sign * (p1.Y * p2.X - p1.X * p2.Y);
//	return tl;
//}
//
//
//// 根据直线解析方程返回直线的斜率k,水平线返回 0,竖直线返回 1e200 
//double slope(LineParam l)
//{
//	if (fabs(l.a) < 1e-20)
//		return 0;
//	if (fabs(l.b) < 1e-20)
//		return INF;
//	return -(l.a / l.b);
//}
//
//// 返回直线的倾斜角alpha ( 0 - GPI) 
//double alpha(LineParam l)
//{
//	if (fabs(l.a) < EP)
//		return 0;
//	if (fabs(l.b) < EP)
//		return GPI / 2;
//	double k = slope(l);
//	if (k > 0)
//		return atan(k);
//	else
//		return GPI + atan(k);
//}
//
//// 求点p关于直线l的对称点  
//PointF symmetry(LineParam l, PointF p)
//{
//	PointF tp;
//	tp.X = ((l.b * l.b - l.a * l.a) * p.X - 2 * l.a * l.b * p.Y - 2 * l.a * l.c) / (l.a * l.a + l.b * l.b);
//	tp.Y = ((l.a * l.a - l.b * l.b) * p.Y - 2 * l.a * l.b * p.X - 2 * l.b * l.c) / (l.a * l.a + l.b * l.b);
//	return tp;
//}
//
//// 如果两条直线 l1(a1*x+b1*y+c1 = 0), l2(a2*x+b2*y+c2 = 0)相交，返回true，且返回交点p  
//bool lineintersect(LineParam l1, LineParam l2, PointF& p) // 是 L1，L2 
//{
//	double d = l1.a * l2.b - l2.a * l1.b;
//	if (fabs(d) < EP) // 不相交 
//		return false;
//
//	p.X = (l2.c * l1.b - l1.c * l2.b) / d;
//	p.Y = (l2.a * l1.c - l1.a * l2.c) / d;
//	return true;
//}
//
//// 如果线段l1和l2相交，返回true且交点由(inter)返回，否则返回false 
//bool intersection(Segment l1, Segment l2, PointF& inter)
//{
//	LineParam ll1, ll2;
//	ll1 = makeline(l1.s, l1.e);
//	ll2 = makeline(l2.s, l2.e);
//	if (lineintersect(ll1, ll2, inter))
//		return PointOnSegment(l1, inter);
//	else
//		return false;
//}
//
///******************************\
//*							  *
//* 多边形常用算法模块		  *
//*							  *
//\******************************/
//
//// 如果无特别说明，输入多边形顶点要求按逆时针排列 
//
///*
//返回值：输入的多边形是简单多边形，返回true
//要 求：输入顶点序列按逆时针排序
//说 明：简单多边形定义：
//1：循环排序中相邻线段对的交是他们之间共有的单个点
//2：不相邻的线段不相交
//本程序默认第一个条件已经满足
//*/
//bool issimple(int vcount, PointF polygon[])
//{
//	int i, cn;
//	Segment l1, l2;
//
//	for (i = 0; i < vcount; i++)
//	{
//		l1.s = polygon[i];
//		l1.e = polygon[(i + 1) % vcount];
//		cn = vcount - 3;
//		while (cn)
//		{
//			l2.s = polygon[(i + 2) % vcount];
//			l2.e = polygon[(i + 3) % vcount];
//			if (intersect(l1, l2))
//				break;
//			cn--;
//		}
//
//		if (cn)
//			return false;
//	}
//	return true;
//}
//
//// 返回值：按输入顺序返回多边形顶点的凸凹性判断，bc[i]=1,iff:第i个顶点是凸顶点 
//void checkconvex(int vcount, PointF polygon[], bool bc[])
//{
//	int i, index = 0;
//	PointF tp = polygon[0];
//	for (i = 1; i < vcount; i++) // 寻找第一个凸顶点 
//	{
//		if (polygon[i].Y < tp.Y || (Equal_Float(polygon[i].Y, tp.Y) && polygon[i].X < tp.X))
//		{
//			tp = polygon[i];
//			index = i;
//		}
//	}
//
//	int count = vcount - 1;
//	bc[index] = 1;
//
//	while (count) // 判断凸凹性 
//	{
//		if (multiply(polygon[(index + 1) % vcount], polygon[(index + 2) % vcount], polygon[index]) >= 0)
//			bc[(index + 1) % vcount] = 1;
//		else
//			bc[(index + 1) % vcount] = 0;
//
//		index++;
//		count--;
//	}
//}
//
//// 返回值：多边形polygon是凸多边形时，返回true  
//bool isconvex(int vcount, PointF polygon[])
//{
//	bool bc[MAXV];
//	checkconvex(vcount, polygon, bc);
//	for (int i = 0; i < vcount; i++) // 逐一检查顶点，是否全部是凸顶点 
//		if (!bc[i])
//			return false;
//	return true;
//}
//
//double len_of_polygon(int vcount, PointF polygon[]) {
//	double	dLen = 0;
//	if (vcount <= 1) {
//		return dLen;
//	}
//
//	for (int i = 0; i < vcount - 1; i++) {
//		dLen += dist(polygon[i], polygon[i + 1]);
//	}
//	dLen += dist(polygon[0], polygon[vcount - 1]);
//
//	return dLen;
//}
//
//// 返回多边形面积(signed)；输入顶点按逆时针排列时，返回正值；否则返回负值 
//double area_of_polygon(int vcount, PointF polygon[])
//{
//	int i;
//	double s;
//	if (vcount < 3)
//		return 0;
//	s = polygon[0].Y * (polygon[vcount - 1].X - polygon[1].X);
//	for (i = 1; i < vcount; i++)
//		s += polygon[i].Y * (polygon[(i - 1)].X - polygon[(i + 1) % vcount].X);
//	return s / 2;
//}
//
//// 如果输入顶点按逆时针排列，返回true 
//bool isconterclock(int vcount, PointF polygon[])
//{
//	return area_of_polygon(vcount, polygon) > 0;
//}
//
//// 另一种判断多边形顶点排列方向的方法  
//bool isccwize(int vcount, PointF polygon[])
//{
//	int i, index;
//	PointF a, b, v;
//	v = polygon[0];
//	index = 0;
//	for (i = 1; i < vcount; i++) // 找到最低且最左顶点，肯定是凸顶点 
//	{
//		if (polygon[i].Y < v.Y || Equal_Float(polygon[i].Y, v.Y) && polygon[i].X < v.X)
//		{
//			index = i;
//		}
//	}
//
//	a = polygon[(index - 1 + vcount) % vcount]; // 顶点v的前一顶点 
//	b = polygon[(index + 1) % vcount]; // 顶点v的后一顶点 
//	return multiply(v, b, a) > 0;
//}
//
///********************************************************************************************
//射线法判断点q与多边形polygon的位置关系，要求polygon为简单多边形，顶点逆时针排列
//   如果点在多边形内：   返回0
//   如果点在多边形边上： 返回1
//   如果点在多边形外：	返回2
//*********************************************************************************************/
//int PointInsidePolygon(int vcount, PointF Polygon[], PointF q)
//{
//	int		count = 0, i, n;
//	Segment l1, l2;
//	bool	bintersect_a, bonline1, bonline2, bonline3;
//	double	r1, r2;
//
//	l1.s = q;
//	l1.e = q;
//	l1.e.X = double(INF);
//	n = vcount;
//
//	for (i = 0; i < vcount; i++) {
//		l2.s = Polygon[i];
//		l2.e = Polygon[(i + 1) % n];
//
//		if (PointOnSegment(l2, q)) {
//			return 1; // 如果点在边上，返回1 
//		}
//
//		if ((bintersect_a = intersect_A(l1, l2)) || // 相交且不在端点 
//			((bonline1 = PointOnSegment(l1, Polygon[(i + 1) % n])) && // 第二个端点在射线上 
//				((!(bonline2 = PointOnSegment(l1, Polygon[(i + 2) % n]))) && /* 前一个端点和后一个端点在射线两侧 */
//					((r1 = multiply(Polygon[i], Polygon[(i + 1) % n], l1.s) * multiply(Polygon[(i + 1) % n], Polygon[(i + 2) % n], l1.s)) > 0) ||
//					(bonline3 = PointOnSegment(l1, Polygon[(i + 2) % n])) &&     /* 下一条边是水平线，前一个端点和后一个端点在射线两侧  */
//					((r2 = multiply(Polygon[i], Polygon[(i + 2) % n], l1.s) * multiply(Polygon[(i + 2) % n],
//						Polygon[(i + 3) % n], l1.s)) > 0)
//					)
//				)) {
//			count++;
//		}
//
//	}
//
//	if (count % 2 == 1)
//		return 0;
//
//	return 2;
//}
//BOOL PointInPolygon(PointF* pPolygon, long nCount, RectF rect, PointF P)
//{
//	BOOL bRet = FALSE;
//
//	if (!rect.Contains(P)) {
//		return FALSE;
//	}
//	for (int i = 0, j = nCount - 1; i < nCount; j = i++) {
//		if (((pPolygon[i].Y > P.Y) != (pPolygon[j].Y > P.Y)) &&
//			(P.X < (pPolygon[j].X - pPolygon[i].X) * (P.Y - pPolygon[i].Y) / (pPolygon[j].Y - pPolygon[i].Y) + pPolygon[i].X)) {
//			bRet = !bRet;
//		}
//	}
//	return bRet;
//}
//
////点q是凸多边形polygon内时，返回true；注意：多边形polygon一定要是凸多边形  
//bool InsideConvexPolygon(int vcount, PointF polygon[], PointF q) // 可用于三角形！ 
//{
//	PointF p;
//	Segment l;
//	int i;
//	p.X = 0; p.Y = 0;
//	for (i = 0; i < vcount; i++) // 寻找一个肯定在多边形polygon内的点p：多边形顶点平均值 
//	{
//		p.X += polygon[i].X;
//		p.Y += polygon[i].Y;
//	}
//	p.X /= vcount;
//	p.Y /= vcount;
//
//	for (i = 0; i < vcount; i++)
//	{
//		l.s = polygon[i]; l.e = polygon[(i + 1) % vcount];
//		if (multiply(p, l.e, l.s) * multiply(q, l.e, l.s) < 0) /* 点p和点q在边l的两侧，说明点q肯定在多边形外 */
//			break;
//	}
//	return (i == vcount);
//}
//
///**********************************************
//寻找凸包的graham 扫描法
//PointSet为输入的点集；
//ch为输出的凸包上的点集，按照逆时针方向排列;
//n为PointSet中的点的数目
//len为输出的凸包上的点的个数
//**********************************************/
//void Graham_scan(PointF PointSet[], PointF ch[], int n, int& len)
//{
//	int i, j, k = 0, top = 2;
//	PointF tmp;
//	// 选取PointSet中y坐标最小的点PointSet[k]，如果这样的点有多个，则取最左边的一个 
//	for (i = 1; i < n; i++)
//		if (PointSet[i].Y < PointSet[k].Y || (Equal_Float(PointSet[i].Y, PointSet[k].Y)) && (PointSet[i].X < PointSet[k].X))
//			k = i;
//	tmp = PointSet[0];
//	PointSet[0] = PointSet[k];
//	PointSet[k] = tmp; // 现在PointSet中y坐标最小的点在PointSet[0] 
//	for (i = 1; i < n - 1; i++) /* 对顶点按照相对PointSet[0]的极角从小到大进行排序，极角相同的按照距离PointSet[0]从近到远进行排序 */
//	{
//		k = i;
//		for (j = i + 1; j < n; j++)
//			if (multiply(PointSet[j], PointSet[k], PointSet[0]) > 0 ||  // 极角更小    
//				(Equal_Zero(multiply(PointSet[j], PointSet[k], PointSet[0]))) && /* 极角相等，距离更短 */
//				dist(PointSet[0], PointSet[j]) < dist(PointSet[0], PointSet[k])
//				)
//				k = j;
//		tmp = PointSet[i];
//		PointSet[i] = PointSet[k];
//		PointSet[k] = tmp;
//	}
//	ch[0] = PointSet[0];
//	ch[1] = PointSet[1];
//	ch[2] = PointSet[2];
//	for (i = 3; i < n; i++)
//	{
//		while (multiply(PointSet[i], ch[top], ch[top - 1]) >= 0)
//			top--;
//		ch[++top] = PointSet[i];
//	}
//	len = top + 1;
//}
//// 卷包裹法求点集凸壳，参数说明同graham算法    
//void ConvexClosure(PointF PointSet[], PointF ch[], int n, int& len)
//{
//	int top = 0, i, index, first;
//	double curmax, curcos, curdis;
//	PointF tmp;
//	Segment l1, l2;
//	bool use[MAXV];
//	tmp = PointSet[0];
//	index = 0;
//	// 选取y最小点，如果多于一个，则选取最左点 
//	for (i = 1; i < n; i++)
//	{
//		if (PointSet[i].Y < Equal_Float(tmp.Y || PointSet[i].Y, tmp.Y) && PointSet[i].X < tmp.X)
//		{
//			index = i;
//		}
//		use[i] = false;
//	}
//	tmp = PointSet[index];
//	first = index;
//	use[index] = true;
//
//	index = -1;
//	ch[top++] = tmp;
//	tmp.X -= 100;
//	l1.s = tmp;
//	l1.e = ch[0];
//	l2.s = ch[0];
//
//	while (index != first)
//	{
//		curmax = -100;
//		curdis = 0;
//		// 选取与最后一条确定边夹角最小的点，即余弦值最大者 
//		for (i = 0; i < n; i++)
//		{
//			if (use[i])continue;
//			l2.e = PointSet[i];
//			curcos = cosine(l1, l2); // 根据cos值求夹角余弦，范围在 （-1 -- 1 ） 
//			if (curcos > curmax || fabs(curcos - curmax) < 1e-6 && dist(l2.s, l2.e) > curdis)
//			{
//				curmax = curcos;
//				index = i;
//				curdis = dist(l2.s, l2.e);
//			}
//		}
//		use[first] = false;            //清空第first个顶点标志，使最后能形成封闭的hull 
//		use[index] = true;
//		ch[top++] = PointSet[index];
//		l1.s = ch[top - 2];
//		l1.e = ch[top - 1];
//		l2.s = ch[top - 1];
//	}
//	len = top - 1;
//}
//BOOL IsCanCross(PointF& P1, PointF& P2, double dL, double dR, double dT, double dB) {
//	if (P1.X < P2.X) {
//		if (P2.X < dL || P1.X > dR) {
//			return FALSE;
//		}
//	}
//	else {
//		if (P1.X < dL || P2.X > dR) {
//			return FALSE;
//		}
//	}
//	if (P1.Y < P2.Y) {
//		if (P2.Y < dT || P1.Y > dB) {
//			return FALSE;
//		}
//	}
//	else {
//		if (P1.Y < dT || P2.Y > dB) {
//			return FALSE;
//		}
//	}
//	return TRUE;
//}
//
//BOOL IsCross(RectF& rect1, RectF& rect2) {
//	if (rect2.GetLeft() > rect1.GetRight() ||
//		rect2.GetRight() < rect1.GetLeft() ||
//		rect2.GetTop() > rect1.GetBottom() ||
//		rect2.GetBottom() < rect1.GetTop()) {
//		return FALSE;
//	}
//	return TRUE;
//}
///*********************************************************************************************
//	判断线段是否在简单多边形内(注意：如果多边形是凸多边形，下面的算法可以化简)
//	必要条件一：线段的两个端点都在多边形内；
//	必要条件二：线段和多边形的所有边都不内交；
//	用途：	1. 判断折线是否在简单多边形内
//			2. 判断简单多边形是否在另一个简单多边形内
//**********************************************************************************************/
//bool SegmentInsidePolygon(PointF* pPolygon, long nCount, RectF rect, Segment l)
//{
//	if (!rect.Contains(l.s) && !rect.Contains(l.e)) {
//		return false;
//	}
//
//	// 判断线端l的端点是否不都在多边形内 
//	if (!PointInPolygon(pPolygon, nCount, rect, l.s) || !PointInPolygon(pPolygon, nCount, rect, l.e)) {
//		return false;
//	}
//
//	int		top = 0, i, j;
//	PointF	PointSet[MAXV], tmp;
//	Segment s;
//	double	dL = min(l.s.X, l.e.X);
//	double	dR = max(l.s.X, l.e.X);
//	double	dT = min(l.s.Y, l.e.Y);
//	double	dB = max(l.s.Y, l.e.Y);
//
//	for (i = 0; i < nCount; i++) {
//		s.s = pPolygon[i];
//		s.e = pPolygon[(i + 1) % nCount];
//
//		//-----------------------------------
//		//提高计算速度的比较
//		if (!IsCanCross(s.s, s.e, dL, dR, dT, dB)) {
//			continue;
//		}
//		//提高计算速度的比较
//		//-----------------------------------
//
//		if (PointOnSegment(s, l.s))				//线段l的起始端点在线段s上 
//			PointSet[top++] = l.s;
//		else if (PointOnSegment(s, l.e))			//线段l的终止端点在线段s上 
//			PointSet[top++] = l.e;
//		else {
//			if (PointOnSegment(l, s.s))			//线段s的起始端点在线段l上 
//				PointSet[top++] = s.s;
//			else if (PointOnSegment(l, s.e))		// 线段s的终止端点在线段l上 
//				PointSet[top++] = s.e;
//			else {
//				if (intersect(l, s)) {		// 这个时候如果相交，肯定是内交，返回false 
//					return false;
//				}
//			}
//		}
//	}
//
//	for (i = 0; i < top - 1; i++) { /* 冒泡排序，x坐标小的排在前面；x坐标相同者，y坐标小的排在前面 */
//		for (j = i + 1; j < top; j++) {
//			if (PointSet[i].X > PointSet[j].X || fabs(PointSet[i].X - PointSet[j].X) < EP && PointSet[i].Y > PointSet[j].Y) {
//				tmp = PointSet[i];
//				PointSet[i] = PointSet[j];
//				PointSet[j] = tmp;
//			}
//		}
//	}
//
//	for (i = 0; i < top - 1; i++) {
//		tmp.X = (PointSet[i].X + PointSet[i + 1].X) / 2; //得到两个相邻交点的中点 
//		tmp.Y = (PointSet[i].Y + PointSet[i + 1].Y) / 2;
//		if (!PointInPolygon(pPolygon, nCount, rect, tmp)) {
//			return false;
//		}
//	}
//	return true;
//}
//
///*********************************************************************************************
//求任意简单多边形polygon的重心
//需要调用下面几个函数：
//	void AddPosPart(); 增加右边区域的面积
//	void AddNegPart(); 增加左边区域的面积
//	void AddRegion(); 增加区域面积
//在使用该程序时，如果把xtr,ytr,wtr,xtl,ytl,wtl设成全局变量就可以使这些函数的形式得到化简,
//但要注意函数的声明和调用要做相应变化
//**********************************************************************************************/
//void AddPosPart(double x, double y, double w, double& xtr, double& ytr, double& wtr)
//{
//	if (fabs(wtr + w) < EP) return; // detect zero regions 
//	xtr = (wtr * xtr + w * x) / (wtr + w);
//	ytr = (wtr * ytr + w * y) / (wtr + w);
//	wtr = w + wtr;
//	return;
//}
//void AddNegPart(double x, double y, double w, double& xtl, double& ytl, double& wtl)
//{
//	if (fabs(wtl + w) < EP)
//		return; // detect zero regions 
//
//	xtl = (wtl * xtl + w * x) / (wtl + w);
//	ytl = (wtl * ytl + w * y) / (wtl + w);
//	wtl = w + wtl;
//	return;
//}
//void AddRegion(double x1, double y1, double x2, double y2, double& xtr, double& ytr,
//	double& wtr, double& xtl, double& ytl, double& wtl)
//{
//	if (fabs(x1 - x2) < EP)
//		return;
//
//	if (x2 > x1)
//	{
//		AddPosPart((x2 + x1) / 2, y1 / 2, (x2 - x1) * y1, xtr, ytr, wtr); /* rectangle 全局变量变化处 */
//		AddPosPart((x1 + x2 + x2) / 3, (y1 + y1 + y2) / 3, (x2 - x1) * (y2 - y1) / 2, xtr, ytr, wtr);
//		// triangle 全局变量变化处 
//	}
//	else
//	{
//		AddNegPart((x2 + x1) / 2, y1 / 2, (x2 - x1) * y1, xtl, ytl, wtl);
//		// rectangle 全局变量变化处 
//		AddNegPart((x1 + x2 + x2) / 3, (y1 + y1 + y2) / 3, (x2 - x1) * (y2 - y1) / 2, xtl, ytl, wtl);
//		// triangle  全局变量变化处 
//	}
//}
//PointF cg_simple(int vcount, PointF polygon[])
//{
//	double xtr, ytr, wtr, xtl, ytl, wtl;
//	//注意： 如果把xtr,ytr,wtr,xtl,ytl,wtl改成全局变量后这里要删去 
//	PointF p1, p2, tp;
//	xtr = ytr = wtr = 0.0;
//	xtl = ytl = wtl = 0.0;
//	for (int i = 0; i < vcount; i++)
//	{
//		p1 = polygon[i];
//		p2 = polygon[(i + 1) % vcount];
//		AddRegion(p1.X, p1.Y, p2.X, p2.Y, xtr, ytr, wtr, xtl, ytl, wtl); //全局变量变化处 
//	}
//	tp.X = (wtr * xtr + wtl * xtl) / (wtr + wtl);
//	tp.Y = (wtr * ytr + wtl * ytl) / (wtr + wtl);
//	return tp;
//}
//
//// 求凸多边形的重心,要求输入多边形按逆时针排序 
//PointF gravitycenter(int vcount, PointF polygon[])
//{
//	PointF tp;
//	double x, y, s, x0, y0, cs, k;
//	x = 0; y = 0; s = 0;
//	for (int i = 1; i < vcount - 1; i++)
//	{
//		x0 = (polygon[0].X + polygon[i].X + polygon[i + 1].X) / 3;
//		y0 = (polygon[0].Y + polygon[i].Y + polygon[i + 1].Y) / 3;			//求当前三角形的重心 
//		cs = multiply(polygon[i], polygon[i + 1], polygon[0]) / 2;
//
//		//三角形面积可以直接利用该公式求解 
//		if (fabs(s) < 1e-20)
//		{
//			x = x0; y = y0; s += cs; continue;
//		}
//		k = cs / s; //求面积比例 
//		x = (x + k * x0) / (1 + k);
//		y = (y + k * y0) / (1 + k);
//		s += cs;
//	}
//	tp.X = x;
//	tp.Y = y;
//	return tp;
//}
//
///************************************************
//给定一简单多边形，找出一个肯定在该多边形内的点
//定理1	：每个多边形至少有一个凸顶点
//定理2	：顶点数>=4的简单多边形至少有一条对角线
//结论	： x坐标最大，最小的点肯定是凸顶点
//	y坐标最大，最小的点肯定是凸顶点
//************************************************/
//PointF a_point_insidepoly(int vcount, PointF polygon[])
//{
//	PointF v, a, b, r;
//	int i, index;
//	v = polygon[0];
//	index = 0;
//	for (i = 1; i < vcount; i++) //寻找一个凸顶点 
//	{
//		if (polygon[i].Y < v.Y)
//		{
//			v = polygon[i];
//			index = i;
//		}
//	}
//	a = polygon[(index - 1 + vcount) % vcount]; //得到v的前一个顶点 
//	b = polygon[(index + 1) % vcount]; //得到v的后一个顶点 
//	PointF tri[3], q;
//	tri[0] = a; tri[1] = v; tri[2] = b;
//	double md = INF;
//	int in1 = index;
//	bool bin = false;
//	for (i = 0; i < vcount; i++) //寻找在三角形avb内且离顶点v最近的顶点q 
//	{
//		if (i == index)continue;
//		if (i == (index - 1 + vcount) % vcount)continue;
//		if (i == (index + 1) % vcount)continue;
//		if (!InsideConvexPolygon(3, tri, polygon[i]))continue;
//		bin = true;
//		if (dist(v, polygon[i]) < md)
//		{
//			q = polygon[i];
//			md = dist(v, q);
//		}
//	}
//	if (!bin) //没有顶点在三角形avb内，返回线段ab中点 
//	{
//		r.X = (a.X + b.X) / 2;
//		r.Y = (a.Y + b.Y) / 2;
//		return r;
//	}
//	r.X = (v.X + q.X) / 2; //返回线段vq的中点 
//	r.Y = (v.Y + q.Y) / 2;
//	return r;
//}
///***********************************************************************************************
//求从多边形外一点p出发到一个简单多边形的切线,如果存在返回切点,其中rp点是右切点,lp是左切点
//注意：p点一定要在多边形外 ,输入顶点序列是逆时针排列
//原 理：	如果点在多边形内肯定无切线;凸多边形有唯一的两个切点,凹多边形就可能有多于两个的切点;
//		如果polygon是凸多边形，切点只有两个只要找到就可以,可以化简此算法
//		如果是凹多边形还有一种算法可以求解:先求凹多边形的凸包,然后求凸包的切线
///***********************************************************************************************/
//void pointtangentpoly(int vcount, PointF polygon[], PointF p, PointF& rp, PointF& lp)
//{
//	Segment ep, en;
//	bool blp, bln;
//	rp = polygon[0];
//	lp = polygon[0];
//	for (int i = 1; i < vcount; i++)
//	{
//		ep.s = polygon[(i + vcount - 1) % vcount];
//		ep.e = polygon[i];
//		en.s = polygon[i];
//		en.e = polygon[(i + 1) % vcount];
//		blp = multiply(ep.e, p, ep.s) >= 0;                // p is to the left of pre edge 
//		bln = multiply(en.e, p, en.s) >= 0;                // p is to the left of next edge 
//		if (!blp && bln)
//		{
//			if (multiply(polygon[i], rp, p) > 0)           // polygon[i] is above rp 
//				rp = polygon[i];
//		}
//		if (blp && !bln)
//		{
//			if (multiply(lp, polygon[i], p) > 0)           // polygon[i] is below lp 
//				lp = polygon[i];
//		}
//	}
//	return;
//}
//// 如果多边形polygon的核存在，返回true，返回核上的一点p.顶点按逆时针方向输入  
//bool core_exist(int vcount, PointF polygon[], PointF& p)
//{
//	int i, j, k;
//	Segment l;
//	LineParam lineset[MAXV];
//	for (i = 0; i < vcount; i++)
//	{
//		lineset[i] = makeline(polygon[i], polygon[(i + 1) % vcount]);
//	}
//	for (i = 0; i < vcount; i++)
//	{
//		for (j = 0; j < vcount; j++)
//		{
//			if (i == j)continue;
//			if (lineintersect(lineset[i], lineset[j], p))
//			{
//				for (k = 0; k < vcount; k++)
//				{
//					l.s = polygon[k];
//					l.e = polygon[(k + 1) % vcount];
//					if (multiply(p, l.e, l.s) > 0)
//						//多边形顶点按逆时针方向排列，核肯定在每条边的左侧或边上 
//						break;
//				}
//				if (k == vcount)             //找到了一个核上的点 
//					break;
//			}
//		}
//		if (j < vcount) break;
//	}
//	if (i < vcount)
//		return true;
//	else
//		return false;
//}
///*************************\
//*						 *
//* 圆的基本运算           *
//*					     *
//\*************************/
///******************************************************************************
//返回值	： 点p在圆内(包括边界)时，返回true
//用途	： 因为圆为凸集，所以判断点集，折线，多边形是否在圆内时，
//	只需要逐一判断点是否在圆内即可。
//*******************************************************************************/
//bool point_in_circle(PointF o, double r, PointF p)
//{
//	double d2 = (p.X - o.X) * (p.X - o.X) + (p.Y - o.Y) * (p.Y - o.Y);
//	double r2 = r * r;
//	return d2 < r2 || fabs(d2 - r2) < EP;
//}
//
///******************************************************************************
//用 途	：求不共线的三点确定一个圆
//输 入	：三个点p1,p2,p3
//返回值	：如果三点共线，返回false；反之，返回true。圆心由q返回，半径由r返回
//*******************************************************************************/
//bool cocircle(PointF p1, PointF p2, PointF p3, PointF& q, double& r)
//{
//	double x12 = p2.X - p1.X;
//	double y12 = p2.Y - p1.Y;
//	double x13 = p3.X - p1.X;
//	double y13 = p3.Y - p1.Y;
//	double z2 = x12 * (p1.X + p2.X) + y12 * (p1.Y + p2.Y);
//	double z3 = x13 * (p1.X + p3.X) + y13 * (p1.Y + p3.Y);
//	double d = 2.0 * (x12 * (p3.Y - p2.Y) - y12 * (p3.X - p2.X));
//	if (fabs(d) < EP) //共线，圆不存在 
//		return false;
//	q.X = (y13 * z2 - y12 * z3) / d;
//	q.Y = (x12 * z3 - x13 * z2) / d;
//	r = dist(p1, q);
//	return true;
//}
//int line_circle(LineParam l, PointF o, double r, PointF& p1, PointF& p2)
//{
//	return true;
//}
//
///**************************\
//*						  *
//* 矩形的基本运算          *
//*                         *
//\**************************/
///*
//说明：因为矩形的特殊性，常用算法可以化简：
//1.判断矩形是否包含点
//只要判断该点的横坐标和纵坐标是否夹在矩形的左右边和上下边之间。
//2.判断线段、折线、多边形是否在矩形中
//因为矩形是个凸集，所以只要判断所有端点是否都在矩形中就可以了。
//3.判断圆是否在矩形中
//圆在矩形中的充要条件是：圆心在矩形中且圆的半径小于等于圆心到矩形四边的距离的最小值。
//*/
//// 已知矩形的三个顶点(a,b,c)，计算第四个顶点d的坐标. 注意：已知的三个顶点可以是无序的 
//
//PointF rect4th(PointF a, PointF b, PointF c)
//{
//	PointF d;
//	if (fabs(dotmultiply(a, b, c)) < EP) // 说明c点是直角拐角处 
//	{
//		d.X = a.X + b.X - c.X;
//		d.Y = a.Y + b.Y - c.Y;
//	}
//	if (fabs(dotmultiply(a, c, b)) < EP) // 说明b点是直角拐角处 
//	{
//		d.X = a.X + c.X - b.X;
//		d.Y = a.Y + c.Y - b.X;
//	}
//	if (fabs(dotmultiply(c, b, a)) < EP) // 说明a点是直角拐角处 
//	{
//		d.X = c.X + b.X - a.X;
//		d.Y = c.Y + b.Y - a.Y;
//	}
//	return d;
//}
//
///*************************\
//*						*
//* 常用算法的描述		*
//*						*
//\*************************/
///*
//尚未实现的算法：
//1. 求包含点集的最小圆
//2. 求多边形的交
//3. 简单多边形的三角剖分
//4. 寻找包含点集的最小矩形
//5. 折线的化简
//6. 判断矩形是否在矩形中
//7. 判断矩形能否放在矩形中
//8. 矩形并的面积与周长
//9. 矩形并的轮廓
//10.矩形并的闭包
//11.矩形的交
//12.点集中的最近点对
//13.多边形的并
//14.圆的交与并
//15.直线与圆的关系
//16.线段与圆的关系
//17.求多边形的核监视摄象机
//18.求点集中不相交点对 railwai
//*//*
//寻找包含点集的最小矩形
//原理：该矩形至少一条边与点集的凸壳的某条边共线
//First take the convex hull of the points. Let the resulting convex
//polygon be P. It has been known for some time that the minimum
//area rectangle enclosing P must have one rectangle side flush with
//(i.e., collinear with and overlapping) one edge of P. This geometric
//fact was used by Godfried Toussaint to develop the "rotating calipers"
//algorithm in a hard-to-find 1983 paper, "Solving Geometric Problems
//with the Rotating Calipers" (Proc. IEEE MELECON). The algorithm
//rotates a surrounding rectangle from one flush edge to the next,
//keeping track of the minimum area for each edge. It achieves O(n)
//time (after hull computation). See the "Rotating Calipers Homepage"
//http://www.cs.mcgill.ca/~orm/rotcal.frame.html for a description
//and applet.
//*//*
//折线的化简 伪码如下：
//Input: tol = the approximation tolerance
//L = {V0,V1,...,Vn-1} is any n-vertex polyline
//
//Set start = 0;
//Set k = 0;
//Set W0 = V0;
//for each vertex Vi (i=1,n-1)
//{
//if Vi is within tol from Vstart
//then ignore it, and continue with the next vertex
//
//Vi is further than tol away from Vstart
//so add it as a new vertex of the reduced polyline
//Increment k++;
//Set Wk = Vi;
//Set start = i; as the new initial vertex
//}
//
//Output: W = {W0,W1,...,Wk-1} = the k-vertex simplified polyline
//*/
///********************\
//*				    *
//* 补充				*
//*					*
//\********************/
//
////两圆关系： 
///* 两圆：
//相离： return 1；
//外切： return 2；
//相交： return 3；
//内切： return 4；
//内含： return 5；
//*/
//int CircleRelation(PointF p1, double r1, PointF p2, double r2)
//{
//	double d = sqrt((p1.X - p2.X) * (p1.X - p2.X) + (p1.Y - p2.Y) * (p1.Y - p2.Y));
//
//	if (fabs(d - r1 - r2) < EP) // 必须保证前两个if先被判定！ 
//		return 2;
//	if (fabs(d - fabs(r1 - r2)) < EP)
//		return 4;
//	if (d > r1 + r2)
//		return 1;
//	if (d < fabs(r1 - r2))
//		return 5;
//	if (fabs(r1 - r2) < d && d < r1 + r2)
//		return 3;
//	return 0; // indicate an error! 
//}
//
////判断圆是否在矩形内：
//// 判定圆是否在矩形内，是就返回true（设矩形水平，且其四个顶点由左上开始按顺时针排列） 
//// 调用ptoldist函数，在第4页 
//bool CircleRecRelation(PointF pc, double r, PointF pr1, PointF pr2, PointF pr3, PointF pr4)
//{
//	if (pr1.X < pc.X && pc.X < pr2.X && pr3.Y < pc.Y && pc.Y < pr2.Y)
//	{
//		Segment line1(pr1, pr2);
//		Segment line2(pr2, pr3);
//		Segment line3(pr3, pr4);
//		Segment line4(pr4, pr1);
//		if (r < ptoldist(pc, line1) && r < ptoldist(pc, line2) && r < ptoldist(pc, line3) && r < ptoldist(pc, line4))
//			return true;
//	}
//	return false;
//}
////点到平面的距离： 
////点到平面的距离,平面用一般式表示ax+by+cz+d=0 
//double P2planeDist(double x, double y, double z, double a, double b, double c, double d)
//{
//	return fabs(a * x + b * y + c * z + d) / sqrt(a * a + b * b + c * c);
//}
////点是否在直线同侧：
////两个点是否在直线同侧，是则返回true 
//bool SameSide(PointF p1, PointF p2, LineParam line)
//{
//	return (line.a * p1.X + line.b * p1.Y + line.c) *
//		(line.a * p2.X + line.b * p2.Y + line.c) > 0;
//}
////镜面反射线：
//// 已知入射线、镜面，求反射线。 
//// a1,b1,c1为镜面直线方程(a1 x + b1 y + c1 = 0 ,下同)系数;  
////a2,b2,c2为入射光直线方程系数;  
////a,b,c为反射光直线方程系数. 
//// 光是有方向的，使用时注意：入射光向量:<-b2,a2>；反射光向量:<b,-a>. 
//// 不要忘记结果中可能会有"negative zeros" 
//void reflect(double a1, double b1, double c1, double a2, double b2, double c2, double& a, double& b, double& c)
//{
//	double n, m;
//	double tpb, tpa;
//	tpb = b1 * b2 + a1 * a2;
//	tpa = a2 * b1 - a1 * b2;
//	m = (tpb * b1 + tpa * a1) / (b1 * b1 + a1 * a1);
//	n = (tpa * b1 - tpb * a1) / (b1 * b1 + a1 * a1);
//	if (fabs(a1 * b2 - a2 * b1) < 1e-20)
//	{
//		a = a2; b = b2; c = c2;
//		return;
//	}
//	double xx, yy; //(xx,yy)是入射线与镜面的交点。 
//	xx = (b1 * c2 - b2 * c1) / (a1 * b2 - a2 * b1);
//	yy = (a2 * c1 - a1 * c2) / (a1 * b2 - a2 * b1);
//	a = n;
//	b = -m;
//	c = m * yy - xx * n;
//}
////矩形包含： 
//// 矩形2（C，D）是否在1（A，B）内
//bool r2inr1(double A, double B, double C, double D)
//{
//	double X, Y, L, K, DMax;
//	if (A < B)
//	{
//		double tmp = A;
//		A = B;
//		B = tmp;
//	}
//	if (C < D)
//	{
//		double tmp = C;
//		C = D;
//		D = tmp;
//	}
//	if (A > C && B > D)                 // trivial case  
//		return true;
//	else
//		if (D >= B)
//			return false;
//		else
//		{
//			X = sqrt(A * A + B * B);         // outer rectangle's diagonal  
//			Y = sqrt(C * C + D * D);         // inner rectangle's diagonal  
//			if (Y < B) // check for marginal conditions 
//				return true; // the inner rectangle can freely rotate inside 
//			else
//				if (Y > X)
//					return false;
//				else
//				{
//					L = (B - sqrt(Y * Y - A * A)) / 2;
//					K = (A - sqrt(Y * Y - B * B)) / 2;
//					DMax = sqrt(L * L + K * K);
//					if (D >= DMax)
//						return false;
//					else
//						return true;
//				}
//		}
//}
////两圆交点： 
//// 两圆已经相交（相切） 
//void  c2point(PointF p1, double r1, PointF p2, double r2, PointF& rp1, PointF& rp2)
//{
//	double a, b, r;
//	a = p2.X - p1.X;
//	b = p2.Y - p1.Y;
//	r = (a * a + b * b + r1 * r1 - r2 * r2) / 2;
//	if (Equal_Zero(a) && NotEqual_Zero(b))
//	{
//		rp1.Y = rp2.Y = r / b;
//		rp1.X = sqrt(r1 * r1 - rp1.Y * rp1.Y);
//		rp2.X = -rp1.X;
//	}
//	else if (NotEqual_Zero(a) && Equal_Zero(b))
//	{
//		rp1.X = rp2.X = r / a;
//		rp1.Y = sqrt(r1 * r1 - rp1.X * rp2.X);
//		rp2.Y = -rp1.Y;
//	}
//	else if (NotEqual_Zero(a) && NotEqual_Zero(b))
//	{
//		double delta;
//		delta = b * b * r * r - (a * a + b * b) * (r * r - r1 * r1 * a * a);
//		rp1.Y = (b * r + sqrt(delta)) / (a * a + b * b);
//		rp2.Y = (b * r - sqrt(delta)) / (a * a + b * b);
//		rp1.X = (r - b * rp1.Y) / a;
//		rp2.X = (r - b * rp2.Y) / a;
//	}
//
//	rp1.X += p1.X;
//	rp1.Y += p1.Y;
//	rp2.X += p1.X;
//	rp2.Y += p1.Y;
//}
////两圆公共面积：
//// 必须保证相交 
//double c2area(PointF p1, double r1, PointF p2, double r2)
//{
//	PointF rp1, rp2;
//	c2point(p1, r1, p2, r2, rp1, rp2);
//
//	// 	if(r1>r2) //保证r2>r1 
//	// 	{ 
//	// 		swap(p1,p2); 
//	// 		swap(r1,r2); 
//	// 	} 
//	double a, b, rr;
//	a = p1.X - p2.X;
//	b = p1.Y - p2.Y;
//	rr = sqrt(a * a + b * b);
//
//	double dx1, dy1, dx2, dy2;
//	double sita1, sita2;
//	dx1 = rp1.X - p1.X;
//	dy1 = rp1.Y - p1.Y;
//	dx2 = rp2.X - p1.X;
//	dy2 = rp2.Y - p1.Y;
//	sita1 = acos((dx1 * dx2 + dy1 * dy2) / r1 / r1);
//
//	dx1 = rp1.X - p2.X;
//	dy1 = rp1.Y - p2.Y;
//	dx2 = rp2.X - p2.X;
//	dy2 = rp2.Y - p2.Y;
//	sita2 = acos((dx1 * dx2 + dy1 * dy2) / r2 / r2);
//	double s = 0;
//	if (rr < r2)//相交弧为优弧 
//		s = r1 * r1 * (GPI - sita1 / 2 + sin(sita1) / 2) + r2 * r2 * (sita2 - sin(sita2)) / 2;
//	else//相交弧为劣弧 
//		s = (r1 * r1 * (sita1 - sin(sita1)) + r2 * r2 * (sita2 - sin(sita2))) / 2;
//
//	return s;
//}
////圆和直线关系： 
////0----相离 1----相切 2----相交 
//int clpoint(PointF p, double r, double a, double b, double c, PointF& rp1, PointF& rp2)
//{
//	int res = 0;
//
//	c = c + a * p.X + b * p.Y;
//	double tmp;
//	if (Equal_Zero(a) && NotEqual_Zero(b))
//	{
//		tmp = -c / b;
//		if (r * r < tmp * tmp)
//			res = 0;
//		else if (Equal_Float(r * r, tmp * tmp))
//		{
//			res = 1;
//			rp1.Y = tmp;
//			rp1.X = 0;
//		}
//		else
//		{
//			res = 2;
//			rp1.Y = rp2.Y = tmp;
//			rp1.X = sqrt(r * r - tmp * tmp);
//			rp2.X = -rp1.X;
//		}
//	}
//	else if (NotEqual_Zero(a) && Equal_Zero(b))
//	{
//		tmp = -c / a;
//		if (r * r < tmp * tmp)
//			res = 0;
//		else if (Equal_Float(r * r, tmp * tmp))
//		{
//			res = 1;
//			rp1.X = tmp;
//			rp1.Y = 0;
//		}
//		else
//		{
//			res = 2;
//			rp1.X = rp2.X = tmp;
//			rp1.Y = sqrt(r * r - tmp * tmp);
//			rp2.Y = -rp1.Y;
//		}
//	}
//	else if (a != 0 && b != 0)
//	{
//		double delta;
//		delta = b * b * c * c - (a * a + b * b) * (c * c - a * a * r * r);
//		if (delta < 0)
//			res = 0;
//		else if (Equal_Zero(delta))
//		{
//			res = 1;
//			rp1.Y = -b * c / (a * a + b * b);
//			rp1.X = (-c - b * rp1.Y) / a;
//		}
//		else
//		{
//			res = 2;
//			rp1.Y = (-b * c + sqrt(delta)) / (a * a + b * b);
//			rp2.Y = (-b * c - sqrt(delta)) / (a * a + b * b);
//			rp1.X = (-c - b * rp1.Y) / a;
//			rp2.X = (-c - b * rp2.Y) / a;
//		}
//	}
//	rp1.X += p.X;
//	rp1.Y += p.Y;
//	rp2.X += p.X;
//	rp2.Y += p.Y;
//	return res;
//}
////内切圆： 
//void incircle(PointF p1, PointF p2, PointF p3, PointF& rp, double& r)
//{
//	double dx31, dy31, dx21, dy21, d31, d21, a1, b1, c1;
//	dx31 = p3.X - p1.X;
//	dy31 = p3.Y - p1.Y;
//	dx21 = p2.X - p1.X;
//	dy21 = p2.Y - p1.Y;
//
//	d31 = sqrt(dx31 * dx31 + dy31 * dy31);
//	d21 = sqrt(dx21 * dx21 + dy21 * dy21);
//	a1 = dx31 * d21 - dx21 * d31;
//	b1 = dy31 * d21 - dy21 * d31;
//	c1 = a1 * p1.X + b1 * p1.Y;
//
//	double dx32, dy32, dx12, dy12, d32, d12, a2, b2, c2;
//	dx32 = p3.X - p2.X;
//	dy32 = p3.Y - p2.Y;
//	dx12 = -dx21;
//	dy12 = -dy21;
//
//	d32 = sqrt(dx32 * dx32 + dy32 * dy32);
//	d12 = d21;
//	a2 = dx12 * d32 - dx32 * d12;
//	b2 = dy12 * d32 - dy32 * d12;
//	c2 = a2 * p2.X + b2 * p2.Y;
//
//	rp.X = (c1 * b2 - c2 * b1) / (a1 * b2 - a2 * b1);
//	rp.Y = (c2 * a1 - c1 * a2) / (a1 * b2 - a2 * b1);
//	r = fabs(dy21 * rp.X - dx21 * rp.Y + dx21 * p1.Y - dy21 * p1.X) / d21;
//}
////求切点： 
//// p---圆心坐标， r---圆半径， sp---圆外一点， rp1,rp2---切点坐标 
//void cutpoint(PointF p, double r, PointF sp, PointF& rp1, PointF& rp2)
//{
//	PointF p2;
//	p2.X = (p.X + sp.X) / 2;
//	p2.Y = (p.Y + sp.Y) / 2;
//
//	double dx2, dy2, r2;
//	dx2 = p2.X - p.X;
//	dy2 = p2.Y - p.Y;
//	r2 = sqrt(dx2 * dx2 + dy2 * dy2);
//	c2point(p, r, p2, r2, rp1, rp2);
//}
////线段的左右旋： 
///* l2在l1的左/右方向（l1为基准线）
//返回	0	： 重合；
//返回	1	： 右旋；
//返回	–1 ： 左旋；
//*/
//int rotat(Segment l1, Segment l2)
//{
//	double dx1, dx2, dy1, dy2;
//	dx1 = l1.s.X - l1.e.X;
//	dy1 = l1.s.Y - l1.e.Y;
//	dx2 = l2.s.X - l2.e.X;
//	dy2 = l2.s.Y - l2.e.Y;
//
//	double d;
//	d = dx1 * dy2 - dx2 * dy1;
//	if (Equal_Zero(d))
//		return 0;
//	else if (d > 0)
//		return -1;
//	else
//		return 1;
//}
///*
//公式：
//
//球坐标公式：
//直角坐标为 P(x, y, z) 时，对应的球坐标是(rsinφcosθ, rsinφsinθ, rcosφ),其中φ是向量OP与Z轴的夹角，范围[0，π]；是OP在XOY面上的投影到X轴的旋角，范围[0，2π]
//
//直线的一般方程转化成向量方程：
//ax+by+c=0
//x-x0     y-y0
//   ------ = ------- // (x0,y0)为直线上一点，m,n为向量
//m        n
//转换关系：
//a=n；b=-m；c=m·y0-n·x0；
//m=-b; n=a;
//
//三点平面方程：
//三点为P1，P2，P3
//设向量  M1=P2-P1; M2=P3-P1;
//平面法向量：  M=M1 x M2 （）
//平面方程：    M.i(x-P1.X)+M.j(y-P1.Y)+M.k(z-P1.z)=0
//*/
//
//
//
//BOOL CGKMath::InEllipse(RectF rcEllipse, RectF rect) {
//	if (rcEllipse.IsEmptyArea()) {
//		return FALSE;
//	}
//	if (!InEllipse(rcEllipse, PointF(rect.GetLeft(), rect.GetTop()))) {
//		return FALSE;
//	}
//	if (!InEllipse(rcEllipse, PointF(rect.GetLeft(), rect.GetBottom()))) {
//		return FALSE;
//	}
//	if (!InEllipse(rcEllipse, PointF(rect.GetRight(), rect.GetTop()))) {
//		return FALSE;
//	}
//	if (!InEllipse(rcEllipse, PointF(rect.GetRight(), rect.GetBottom()))) {
//		return FALSE;
//	}
//	return TRUE;
//}
//BOOL CGKMath::InRect(RectF rcRect, RectF rect) {
//	if (rcRect.IsEmptyArea()) {
//		return FALSE;
//	}
//	if (!InRect(rcRect, PointF(rect.GetLeft(), rect.GetTop()))) {
//		return FALSE;
//	}
//	if (!InRect(rcRect, PointF(rect.GetLeft(), rect.GetBottom()))) {
//		return FALSE;
//	}
//	if (!InRect(rcRect, PointF(rect.GetRight(), rect.GetTop()))) {
//		return FALSE;
//	}
//	if (!InRect(rcRect, PointF(rect.GetRight(), rect.GetBottom()))) {
//		return FALSE;
//	}
//	return TRUE;
//}
//
//BOOL CGKMath::InEllipse(RectF rcEllipse, PointF point) {
//	if (rcEllipse.IsEmptyArea()) {
//		return FALSE;
//	}
//	if (!InRect(rcEllipse, point)) {
//		return FALSE;
//	}
//
//	double	a = (rcEllipse.GetRight() - rcEllipse.GetLeft()) / 2;
//	double	b = (rcEllipse.GetBottom() - rcEllipse.GetTop()) / 2;
//	double	x = (rcEllipse.GetRight() + rcEllipse.GetLeft()) / 2;
//	double	y = (rcEllipse.GetBottom() + rcEllipse.GetTop()) / 2;
//
//	double	dx = point.X - x;
//	dx = dx / a;
//	dx = dx * dx;
//	double	dy = point.Y - y;
//	dy = dy / b;
//	dy = dy * dy;
//	if (dx + dy > 1) {
//		return FALSE;
//	}
//
//	return TRUE;
//}
//
//BOOL CGKMath::InRect(RectF rcRect, PointF point) {
//	if (rcRect.IsEmptyArea()) {
//		return FALSE;
//	}
//	if (point.X < rcRect.GetLeft() || point.X > rcRect.GetRight()) {
//		return FALSE;
//	}
//	if (point.Y < rcRect.GetTop() || point.Y > rcRect.GetBottom()) {
//		return FALSE;
//	}
//	return TRUE;
//}
//
//BOOL CGKMath::InSegment(PointF p, PointF Sa, PointF Sb) {
//	double	PA = CalDistance(p, Sa);
//	double	PB = CalDistance(p, Sb);
//	double	AB = CalDistance(Sa, Sb);
//
//	PA += PB;
//	return Equal_Float(PA, AB);
//}
//
////ax + by + c = 0
//BOOL CGKMath::CalLineEquationParam(PointF pt1, PointF pt2, double& a, double& b, double& c) {
//	if (Equal_Point(pt1, pt2)) {
//		//两点相同，确定不了直线。
//		return FALSE;
//	}
//	else if (Equal_Float(pt1.X, pt2.X)) {
//		b = 0;
//		a = 1;
//		c = -(pt1.X);
//	}
//	else {
//		b = 1;
//		a = -(pt2.Y - pt1.Y) / (pt2.X - pt1.X);
//		c = pt1.X * (pt2.Y - pt1.Y) / (pt2.X - pt1.X) - pt1.Y;
//	}
//	return TRUE;
//}
//
//BOOL CGKMath::IntersectPoint_Segment(IN PointF line1Pt1, IN PointF line1Pt2, IN PointF line2Pt1, IN PointF line2Pt2, OUT PointF& ptIntersect) {
//	if (!IntersectPoint(line1Pt1, line1Pt2, line2Pt1, line2Pt2, ptIntersect)) {
//		return FALSE;
//	}
//
//	if (!InSegment(ptIntersect, line1Pt1, line1Pt2) || !InSegment(ptIntersect, line2Pt1, line2Pt2)) {
//		return FALSE;
//	}
//	return TRUE;
//}
//
////求两条直线的交点,没有交点返回FALSE
//BOOL CGKMath::IntersectPoint(IN PointF line1Pt1, IN PointF line1Pt2, IN PointF line2Pt1, IN PointF line2Pt2, OUT PointF& ptIntersect) {
//	//ax + by + c = 0	//直线一般方程(考虑到直线无斜率时不好处理，所以不采用直线的斜率方程方式
//	double	line1_a, line1_b, line1_c;
//	double	line2_a, line2_b, line2_c;
//	if (!CalLineEquationParam(line1Pt1, line1Pt2, line1_a, line1_b, line1_c)) {
//		return FALSE;
//	}
//	if (!CalLineEquationParam(line2Pt1, line2Pt2, line2_a, line2_b, line2_c)) {
//		return FALSE;
//	}
//
//	double	x = 0;
//	double	y = 0;
//
//	if (Equal_Zero(line1_b) && Equal_Zero(line2_b)) { //两直线都无斜率，平行
//		return FALSE;
//	}
//	else if (Equal_Zero(line1_b)) { //其中一条无斜率
//		x = -line1_c;
//		y = -(line2_a * x + line2_c) / line2_b;
//	}
//	else if (Equal_Zero(line2_b)) //其中一条无斜率
//	{
//		x = -line2_c;
//		y = -(line1_a * x + line1_c) / line1_b;
//	}
//	else {//两条都有斜率 
//		MYLOG("line1_a,line2_a: %.6f, %.6f\n", (line1_a), (line2_a));
//		if (Equal_Float((line1_a * line2_b), (line2_a * line1_b))) {//两直线都无斜率，平行
//			return FALSE;
//		}
//		else {
//			if (fabs(line1_a - line2_a) < 0.05) {//接近平等
//				return FALSE;
//			}
//			x = (line1_c - line2_c) / (line2_a - line1_a);
//			y = -(line1_a * x) - line1_c;
//		}
//	}
//
//	//用于控制近似平行
//	double	dDistance1 = CalDistance(line1Pt1, line1Pt2);
//	double	dDistance2 = CalDistance(x, y, line1Pt2.X, line1Pt2.Y);
//	if (dDistance2 / dDistance1 > 5) {
//		return FALSE;
//	}
//
//	ptIntersect.X = x;
//	ptIntersect.Y = y;
//
//
//	MYLOG("line1((%.6f, %.6f),(%.6f, %.6f))\n", line1Pt1.X, line1Pt1.Y, line1Pt2.X, line1Pt2.Y);
//	MYLOG("line2((%.6f, %.6f),(%.6f, %.6f))\n", line2Pt1.X, line2Pt1.Y, line2Pt2.X, line2Pt2.Y);
//	MYLOG("ptIntersect(%.6f, %.6f)\n", ptIntersect.X, ptIntersect.Y);
//
//	return TRUE;
//}
//
////求与已知直线指定距离的平行线(如距离大于0向量Pt1->Pt2左侧那条,否侧求右侧那条)
//BOOL CGKMath::ParallelLine(IN PointF linePt1, IN PointF linePt2, IN double dDistance, IN BOOL bClockwise, OUT PointF& parallelLinePt1, OUT PointF& parallelLinePt2) {
//	if (Equal_Point(linePt1, linePt2)) {//同一点无法确定直线
//		return FALSE;
//	}
//
//	//dDistance大于0时表示外扩平行线，否则表示内缩平行线
//	BOOL	bExpand = FALSE;
//	if (dDistance > 0) {
//		bExpand = TRUE;//外扩
//	}
//
//	if (!bClockwise) {
//		dDistance *= -1;
//	}
//
//	if (Equal_Float(linePt1.X, linePt2.X)) {//竖直直线
//		parallelLinePt1.Y = linePt1.Y;
//		parallelLinePt2.Y = linePt2.Y;
//
//		if (linePt2.Y < linePt1.Y) {
//			parallelLinePt1.X = linePt1.X - dDistance;
//			parallelLinePt2.X = linePt2.X - dDistance;
//		}
//		else {
//			parallelLinePt1.X = linePt1.X + dDistance;
//			parallelLinePt2.X = linePt2.X + dDistance;
//		}
//	}
//	else if (Equal_Float(linePt1.Y, linePt2.Y)) {//水平直线
//		parallelLinePt1.X = linePt1.X;
//		parallelLinePt2.X = linePt2.X;
//		if (linePt2.X > linePt1.X) {
//			parallelLinePt1.Y = linePt1.Y - dDistance;
//			parallelLinePt2.Y = linePt2.Y - dDistance;
//		}
//		else {
//			parallelLinePt1.Y = linePt1.Y + dDistance;
//			parallelLinePt2.Y = linePt2.Y + dDistance;
//		}
//
//	}
//	else {//斜线 y=kx+b
//		double	k = (linePt2.Y - linePt1.Y) / (linePt2.X - linePt1.X);
//		double	w = 0;
//		double	h = 0;
//
//		//w^2 + h^2 = d^2		
//		//k = w/h
//		//==>
//		//h^2=(d^2/(1+k^2)
//		//w=h*k
//		double	kk = k * k;
//		double	dd = dDistance * dDistance;
//
//		h = sqrt(dd / (1 + kk));
//		w = sqrt(dd * kk / (1 + kk));
//
//		//(注意坐标原点在左上角)
//		if (k > 0) {//x, y同加同减
//			if (linePt2.Y > linePt1.Y) {
//				if (bExpand)
//					h *= -1;
//				else
//					w *= -1;
//			}
//			else {
//				if (bExpand)
//					w *= -1;
//				else
//					h *= -1;
//			}
//		}
//		else {
//			if (linePt2.Y > linePt1.Y) {
//				if (!bExpand) {
//					w *= -1;
//					h *= -1;
//				}
//			}
//			else {
//				if (bExpand) {
//					w *= -1;
//					h *= -1;
//				}
//			}
//		}
//
//		if (!bClockwise) {
//			w *= -1;
//			h *= -1;
//		}
//
//		parallelLinePt1.X = linePt1.X + w;
//		parallelLinePt1.Y = linePt1.Y + h;
//		parallelLinePt2.X = linePt2.X + w;
//		parallelLinePt2.Y = linePt2.Y + h;
//
//	}
//
//	return TRUE;
//}
//
//double CGKMath::CalDistance(double dx1, double dy1, double dx2, double dy2) {
//	double	dx = dx2 - dx1;
//	double	dy = dy2 - dy1;
//	return sqrt(dx * dx + dy * dy);
//}
//
//double CGKMath::CalDistance(PointF& p1, PointF& p2) {
//	return CalDistance(p1.X, p1.Y, p2.X, p2.Y);
//}
//
//double CGKMath::CalDistance(std::vector<PointF>& pts) {
//	double	dLen = 0;
//	for (long i = 0; i < pts.size() - 1; i++) {
//		dLen += CGKMath::CalDistance(pts[i], pts[i + 1]);
//	}
//	return dLen;
//}
//double CGKMath::CalDistance(PointF* pts, long nCount) {
//	double	dLen = 0;
//	for (long i = 0; i < nCount - 1; i++) {
//		dLen += CGKMath::CalDistance(pts[i], pts[i + 1]);
//	}
//	return dLen;
//}
//
////计算线段AB上的点P，使AP长度为dLenAP
//BOOL CGKMath::CalPoint(IN PointF A, IN PointF B, IN double dLenAP, OUT PointF& P) {
//	double	dLenAB = CGKMath::CalDistance(A, B);
//	if (Equal_Zero(dLenAB)) {
//		return FALSE;
//	}
//
//	double	dRate = dLenAP / dLenAB;
//
//	P.X = A.X + (B.X - A.X) * dRate;
//	P.Y = A.Y + (B.Y - A.Y) * dRate;
//	return TRUE;
//}
////计算线段AB上的点P，使AP长度为dLenAP
//BOOL CGKMath::CalPoint(IN Point A, IN Point B, IN double dLenAP, OUT Point& P) {
//	double	dLenAB = CalDistance(A.X, A.Y, B.X, B.Y);
//	if (Equal_Zero(dLenAB)) {
//		return FALSE;
//	}
//
//	double	dRate = dLenAP / dLenAB;
//
//	P.X = A.X + (B.X - A.X) * dRate;
//	P.Y = A.Y + (B.Y - A.Y) * dRate;
//	return TRUE;
//}
//static double xmult(double x1, double y1, double x2, double y2, double x0, double y0) {
//	return (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0);
//}
//static double area_triangle(double x1, double y1, double x2, double y2, double x3, double y3) {
//	return fabs(xmult(x1, y1, x2, y2, x3, y3)) / 2;
//}
//
//double CGKMath::Point2Segment(double x1, double y1, double x2, double y2, double ex, double ey, OUT double& px, OUT double& py)
//{ //第一个点，第二个点，目标点  ax ay为答案点  返回距离
//	double	yd = CalDistance(x1, y1, x2, y2);
//	double	t2 = CalDistance(ex, ey, x2, y2);
//	double	t1 = CalDistance(ex, ey, x1, y1);
//	if (fabs(yd) <= 1e-6) {//线段两顶点相同
//		px = x1;
//		py = y1;
//		return t1;
//	}
//	double	dis = area_triangle(x1, y1, x2, y2, ex, ey) * 2 / yd;
//
//	double	tem1 = sqrt(t1 * t1 - dis * dis);
//	double	tem2 = sqrt(t2 * t2 - dis * dis);
//
//	if (tem1 > yd || tem2 > yd) {
//		if (t1 > t2) {
//			px = x2;
//			py = y2;
//			return t2;
//		}
//		else {
//			px = x1;
//			py = y1;
//			return t1;
//		}
//	}
//	px = x1 + (x2 - x1) * tem1 / yd;
//	py = y1 + (y2 - y1) * tem1 / yd;
//	return dis;
//
//}
//BOOL CGKMath::CalTriangleInsideCircleCenter(IN PointF A, IN PointF B, IN PointF C, OUT PointF& O) {
//	double	a = CalDistance(B, C);
//	double	b = CalDistance(A, C);
//	double	c = CalDistance(A, B);
//	double	p = a + b + c;
//
//	if (a + b > c && fabs(a - b) < c) {
//		O.X = (a * A.X + b * B.X + c * C.X) / (a + b + c);
//		O.Y = (a * A.Y + b * B.Y + c * C.Y) / (a + b + c);
//		return TRUE;
//	}
//
//	return FALSE;
//}
//
//BOOL CGKMath::IsTriangle(PointF pA, PointF pB, PointF pC) {
//	double	AB = CalDistance(pA, pB);
//	double	BC = CalDistance(pC, pB);
//	double	AC = CalDistance(pA, pC);
//
//	if (Equal_Zero(AB) || Equal_Zero(BC) || Equal_Zero(AC)) {
//		return FALSE;
//	}
//
//	if (AB + BC > AC && fabs(AB - BC) < AC) {
//		return TRUE;
//	}
//
//	return FALSE;
//}
//
//BOOL CGKMath::CalVectorAngle(PointF pA, PointF pB, PointF pC, double& dAngleABC) {
//	if (!CalAngle(pA, pB, pC, dAngleABC)) {
//		return FALSE;
//	}
//
//	if (CrossMultiply(pA, pB, pB, pC) < 0) {
//		dAngleABC = 2 * PI - dAngleABC;
//	}
//
//	return TRUE;
//}
//BOOL CGKMath::CalAngle(PointF pA, PointF pB, PointF pC, double& dAngleABC) {
//	double	AB, BC, AC, p, S;
//	int		N;
//
//	AB = CalDistance(pA, pB);
//	BC = CalDistance(pC, pB);
//	AC = CalDistance(pA, pC);
//
//	if (Equal_Zero(AB) || Equal_Zero(BC) || Equal_Zero(AC)) {
//		return FALSE;
//	}
//
//	//（海伦公式）（p=(a+b+c)/2）
//	p = (AB + BC + AC) / 2;
//	S = sqrt(p * (p - AB) * (p - BC) * (p - AC));
//	N = S * 2 / (AB * BC) * 10000;
//	dAngleABC = asin(N / 10000.0);//S= absinC/2
//	if (AB * AB + BC * BC < AC * AC) {
//		dAngleABC = PI - dAngleABC;
//	}
//
//	return TRUE;
//}
//
//BOOL CGKMath::CalTriangleCircumcircleCenter(PointF pA, PointF pB, PointF pC, PointF& pCenter) {
//	double	r;
//	if (cocircle(pA, pB, pC, pCenter, r)) {
//		return TRUE;
//	}
//	MYLOG("三点共线\n");
//	return FALSE;
//}
//
//
//BOOL CGKMath::IsConterClock(PointF* pPoints, UINT nCount) {
//	if (!pPoints || nCount < 2) {
//		return FALSE;
//	}
//
//	return isconterclock(nCount, pPoints);
//}
//
//BOOL CGKMath::IsConterClock(PointF A, PointF B, PointF C) {
//	PointF* pPolygon = new PointF[3];
//	pPolygon[0] = A;
//	pPolygon[1] = B;
//	pPolygon[2] = C;
//
//	BOOL	bRet = FALSE;
//	if (isconterclock(3, pPolygon)) {
//		bRet = TRUE;
//	}
//
//	delete[]pPolygon;
//	return bRet;
//}
//
////计算向量叉乘
//double CGKMath::CrossMultiply(PointF l1P1, PointF l1P2, PointF l2P1, PointF l2P2) {
//	double	x1 = l1P2.X - l1P1.X;
//	double	y1 = l1P2.Y - l1P1.Y;
//	double	x2 = l2P2.X - l2P1.X;
//	double	y2 = l2P2.Y - l2P2.Y;
//	double	d1 = sqrt(x1 * x1 + y1 * y1);
//	double	d2 = sqrt(x2 * x2 + y2 * y2);
//	if (Equal_Zero(d1) || Equal_Zero(d2)) {
//		return 0;
//	}
//	x1 /= d1;
//	y1 /= d1;
//	x2 /= d2;
//	y2 /= d2;
//	return x1 * y2 - x2 * y1;
//}
//
////计算多边形重心
//BOOL CGKMath::CalCenter(PointF* pPoints, UINT nCount, PointF& pCenter) {
//	double	area = 0;
//	PointF* p = pPoints;
//	pCenter.X = 0;
//	pCenter.Y = 0;
//
//	for (int i = 0; i < nCount - 1; i++) {
//		area += (p[i].X * p[i + 1].Y - p[i + 1].X * p[i].Y) / 2;
//		pCenter.X += (p[i].X * p[i + 1].Y - p[i + 1].X * p[i].Y) * (p[i].X + p[i + 1].X);
//		pCenter.Y += (p[i].X * p[i + 1].Y - p[i + 1].X * p[i].Y) * (p[i].Y + p[i + 1].Y);
//	}
//
//	area += (p[nCount - 1].X * p[0].Y - p[0].X * p[nCount - 1].Y) / 2;
//
//	if (area <= 0) {
//		return FALSE;
//	}
//	pCenter.X += (p[nCount - 1].X * p[0].Y - p[0].X * p[nCount - 1].Y) * (p[nCount - 1].X + p[0].X);
//	pCenter.Y += (p[nCount - 1].X * p[0].Y - p[0].X * p[nCount - 1].Y) * (p[nCount - 1].Y + p[0].Y);
//	pCenter.X /= 6 * area;
//	pCenter.Y /= 6 * area;
//
//	return TRUE;
//
//}
//
//BOOL CGKMath::IsPointAtEllipse(RectF rcEllipse, PointF point, double dError) {
//	//本函数只对椭圆焦点与X轴或Y轴平行的椭圆
//	//椭圆方程 ((X-X0)*(X-X0))/(A*A) + ((Y-Y0)*(Y-Y0))/(B*B) = 1
//	double	dRadioX = rcEllipse.Width / 2;
//	double	dRadioY = rcEllipse.Height / 2;
//	double	x = rcEllipse.GetLeft() + dRadioX;
//	double	y = rcEllipse.GetTop() + dRadioY;
//
//	double	dTmpX = (point.X - x) * (point.X - x) / (dRadioX * dRadioX);
//	double	dTmpY = (point.Y - y) * (point.Y - y) / (dRadioY * dRadioY);
//	double	dErr = fabs(dTmpX + dTmpY - 1);
//
//#ifdef _DEBUG
//	static double dErrMax = 0;
//	dErrMax = max(dErrMax, dErr);
//	//TRACE("dERrrMax: %.6f\n", dErrMax);
//#endif
//
//	if (dErr > dError) {
//		return FALSE;
//	}
//
//	return TRUE;
//}
//BOOL CGKMath::IsRect(PointF* pPoints, UINT nCount) {
//	if (!pPoints || (nCount != 4 && nCount != 5)) {
//		return FALSE;
//	}
//
//	if (nCount == 5) {
//		if (!Equal_Point(pPoints[0], pPoints[4])) {
//			return FALSE;
//		}
//	}
//
//	if (Equal_Float(pPoints[0].Y, pPoints[1].Y)) {
//		if (NotEqual_Float(pPoints[1].X, pPoints[2].X)
//			|| NotEqual_Float(pPoints[2].Y, pPoints[3].Y)
//			|| NotEqual_Float(pPoints[3].X, pPoints[0].X)) {
//			return FALSE;
//		}
//	}
//	else if (Equal_Float(pPoints[0].X, pPoints[1].X)) {
//		if (NotEqual_Float(pPoints[1].Y, pPoints[2].Y)
//			|| NotEqual_Float(pPoints[2].X, pPoints[3].X)
//			|| NotEqual_Float(pPoints[3].Y, pPoints[0].Y)) {
//			return FALSE;
//		}
//	}
//	else {
//		return FALSE;
//	}
//
//	return TRUE;
//}
//BOOL CGKMath::IsApproximateEllipse(RectF rect, PointF* pPoints, UINT nCount, double dError) {
//	if (!pPoints || nCount < 6) {
//		return FALSE;
//	}
//
//	for (UINT i = 0; i < nCount; i++) {
//		if (!IsPointAtEllipse(rect, pPoints[i], dError)) {
//			return FALSE;
//		}
//	}
//
//	return TRUE;
//}
//
//BOOL CGKMath::RemoveReversePoint(PointF* pPoints, UINT nCount, PointF* pPointsOut, UINT& nCountOut) {
//	UINT	A, B, C, D, E, i;
//	PointF	pA, pB, pC, pD, pE;
//	BOOL* bReverses = NULL;
//	BOOL	bConterclockABC;
//	BOOL	bConterclockBCD;
//	BOOL	bConterclockCDE;
//	double	dAngle = 0;
//
//	if (!pPoints || !pPointsOut || nCount < 6) {
//		return FALSE;
//	}
//
//	bReverses = new BOOL[nCount];
//	memset(bReverses, 0, sizeof(BOOL) * nCount);
//
//	for (i = 0; i < nCount; i++) {
//		A = i;
//		if (i == nCount - 1) {
//			B = 0;
//			C = 1;
//			D = 2;
//			E = 3;
//		}
//		else if (i == nCount - 2) {
//			B = i + 1;
//			C = 0;
//			D = 1;
//			E = 2;
//		}
//		else if (i == nCount - 3) {
//			B = i + 1;
//			C = i + 2;
//			D = 0;
//			E = 1;
//		}
//		else if (i == nCount - 4) {
//			B = i + 1;
//			C = i + 2;
//			D = i + 3;
//			E = 0;
//		}
//		else {
//			B = i + 1;
//			C = i + 2;
//			D = i + 3;
//			E = i + 4;
//		}
//
//		pA = pPoints[A];
//		pB = pPoints[B];
//		pC = pPoints[C];
//		pD = pPoints[D];
//		pE = pPoints[E];
//
//		bConterclockABC = IsConterClock(pA, pB, pC);
//		bConterclockBCD = IsConterClock(pB, pC, pD);
//		bConterclockCDE = IsConterClock(pC, pD, pE);
//		if (bConterclockABC == bConterclockBCD || bConterclockBCD == bConterclockCDE) {
//			continue;
//		}
//
//		if (bConterclockABC == bConterclockCDE && bConterclockCDE != bConterclockBCD) {
//			CalAngle(pB, pC, pD, dAngle);
//			if (dAngle * 180 / PI < 150) {
//				continue;
//			}
//			CalAngle(pA, pB, pC, dAngle);
//			if (dAngle * 180 / PI < 150) {
//				continue;
//			}
//			CalAngle(pC, pD, pE, dAngle);
//			if (dAngle * 180 / PI < 150) {
//				continue;
//			}
//
//			if (CalDistance(pA, pB) < 5 || CalDistance(pB, pC) < 5) {
//				bReverses[C] = TRUE;
//				break;
//			}
//
//		}
//	}
//
//	nCountOut = 0;
//	for (i = 0; i < nCount; i++) {
//		if (!bReverses[i]) {
//			pPointsOut[nCountOut++] = pPoints[i];
//		}
//	}
//
//	delete[]bReverses;
//
//	return TRUE;
//
//}
//
//PointF CGKMath::RotatePoint(PointF p, PointF o, double dAngle) {
//	PointF tp;
//
//	if (Equal_Zero(dAngle) || Equal_Float(dAngle, 360)) {
//		return p;
//	}
//
//	dAngle = dAngle * PI / 180;
//	p.X -= o.X;
//	p.Y -= o.Y;
//	tp.X = p.X * cos(dAngle) - p.Y * sin(dAngle) + o.X;
//	tp.Y = p.Y * cos(dAngle) + p.X * sin(dAngle) + o.Y;
//	return tp;
//}
//
//BOOL CGKMath::CrossPolyline(PointF* pPoints, UINT nCount, BOOL bClosed, PointF pt1, PointF pt2) {
//	BOOL	bRet = FALSE;
//	PointF	pt;
//
//	if (!pPoints || nCount <= 1) {
//		return bRet;
//	}
//
//	for (UINT i = 0; i < nCount - 1; i++) {
//		if (IntersectPoint_Segment(pPoints[i], pPoints[i + 1], pt1, pt2, pt)) {
//			bRet = TRUE;
//			break;
//		}
//	}
//
//	if (!bRet && bClosed) {
//		if (IntersectPoint_Segment(pPoints[0], pPoints[nCount - 1], pt1, pt2, pt)) {
//			bRet = TRUE;
//		}
//	}
//	return bRet;
//}
//
//double muti(PointF p1, PointF p2, PointF p0)
//{
//	return (p1.X - p0.X) * (p2.Y - p0.Y) - (p2.X - p0.X) * (p1.Y - p0.Y);
//}
//long CGKMath::ChainHull_2D(PointF* p, long nCount, PointF* pO)
//{
//	long	i = 0;
//	long	startID = 0;
//	PointF	temp;
//
//	//为凸壳上的点搜索初始点-------------------------------------------		
//	for (int i = 0; i < nCount; i++) {
//		if ((p[i].Y > p[startID].Y) || (p[i].Y == p[startID].Y) && (p[i].X < p[startID].X)) {
//			startID = i;
//		}
//	}
//
//	temp = p[0];
//	p[0] = p[startID];
//	p[startID] = temp;
//
//	//将除了初始点的所有点，按照与初始点的连线的极角大小进行排序----------------------		
//	for (int i = 1; i < nCount - 1; i++) {
//		int		k = i;
//		PointF	tem;
//		for (int j = i + 1; j < nCount; j++) {
//			if ((muti(p[k], p[j], p[0]) > 0) || ((muti(p[k], p[j], p[0]) == 0) && CGKMath::CalDistance(p[0], p[j]) > CGKMath::CalDistance(p[0], p[k])))
//			{
//				k = j;
//			}
//		}
//		tem = p[i];
//		p[i] = p[k];
//		p[k] = tem;
//	}
//
//	//求凸壳上点--------------------------------------------------------------------		
//	pO[0] = p[0];
//	pO[1] = p[1];
//	pO[2] = p[2];
//
//	long	len = 3;
//	long	top = 2;
//
//	for (int i = 3; i < nCount; i++) {
//		while (muti(pO[top - 1], pO[top], p[i]) >= 0) {
//			top--;
//		}
//		pO[++top] = p[i];
//	}
//	len = top + 1;
//
//	return len;
//}
//
//void CGKMath::CalBezierCtrlPoints(PointF* pPoints, long nCount, PointF ctrlPoints[4]) {
//	int		N0 = 0;
//	int		N1 = nCount / 3;
//	int		N2 = N1 * 2;
//	int		N3 = nCount - 1;
//
//	ctrlPoints[0].X = pPoints[N0].X;
//	ctrlPoints[0].Y = pPoints[N0].Y;
//	ctrlPoints[3].X = pPoints[N3].X;
//	ctrlPoints[3].Y = pPoints[N3].Y;
//
//	ctrlPoints[1].X = 3 * pPoints[N1].X - 3 / 2.0 * pPoints[N2].X
//		- 5 / 6.0 * ctrlPoints[0].X + 1 / 3.0 * ctrlPoints[3].X;
//	ctrlPoints[1].Y = 3 * pPoints[N1].Y - 3 / 2.0 * pPoints[N2].Y
//		- 5 / 6.0 * ctrlPoints[0].Y + 1 / 3.0 * ctrlPoints[3].Y;
//
//	ctrlPoints[2].X = 9 / 4.0 * pPoints[N2].X - 1 / 12.0 * ctrlPoints[0].X
//		- 2.0 / 3.0 * ctrlPoints[3].X - 1 / 2.0 * ctrlPoints[1].X;
//	ctrlPoints[2].Y = 9 / 4.0 * pPoints[N2].Y - 1 / 12.0 * ctrlPoints[0].Y
//		- 2.0 / 3.0 * ctrlPoints[3].Y - 1 / 2.0 * ctrlPoints[1].Y;
//}
//
//BOOL CGKMath::CreateRegularPolygon(RectF rcBox, int nCount, PointF pts[]) {
//	PointF	O;	//圆心
//	double	R;	//半么
//	double	A;	//角度
//	int		i;
//
//	if (nCount < 3) {
//		return FALSE;
//	}
//
//	O.X = rcBox.GetLeft() + rcBox.Width / 2;
//	O.Y = rcBox.GetTop() + rcBox.Height / 2;
//	R = min(rcBox.Width / 2, rcBox.Height / 2);
//	A = 2 * PI / nCount;
//
//	for (i = 0; i < nCount; i++) {
//		pts[i].X = R * sin(A * i + PI) + O.X;
//		pts[i].Y = R * cos(A * i + PI) + O.Y;
//	}
//
//	return TRUE;
//}
//
//void CGKMath::CreateStar5(RectF rcBox, PointF pts[]) {
//	PointF	A, B, C, D, E;
//	PointF	AB, BC, CD, DE, EA;
//
//	CreateRegularPolygon(rcBox, 5, pts);
//	A = pts[0];
//	B = pts[1];
//	C = pts[2];
//	D = pts[3];
//	E = pts[4];
//
//	IntersectPoint(A, C, B, E, AB);
//	IntersectPoint(B, D, C, A, BC);
//	IntersectPoint(C, E, D, B, CD);
//	IntersectPoint(D, A, E, C, DE);
//	IntersectPoint(E, B, A, D, EA);
//
//	pts[0] = A;
//	pts[1] = AB;
//	pts[2] = B;
//	pts[3] = BC;
//	pts[4] = C;
//	pts[5] = CD;
//	pts[6] = D;
//	pts[7] = DE;
//	pts[8] = E;
//	pts[9] = EA;
//
//}
//
//void CGKMath::CreateStar6(RectF rcBox, PointF pts[]) {
//	PointF	A, B, C, D, E, F;
//	PointF	AB, BC, CD, DE, EF, FA;
//
//	CreateRegularPolygon(rcBox, 6, pts);
//	A = pts[0];
//	B = pts[1];
//	C = pts[2];
//	D = pts[3];
//	E = pts[4];
//	F = pts[5];
//
//	IntersectPoint(A, C, B, F, AB);
//	IntersectPoint(B, D, C, A, BC);
//	IntersectPoint(C, E, D, B, CD);
//	IntersectPoint(D, F, E, C, DE);
//	IntersectPoint(E, A, F, D, EF);
//	IntersectPoint(F, B, A, E, FA);
//
//	pts[0] = A;
//	pts[1] = AB;
//	pts[2] = B;
//	pts[3] = BC;
//	pts[4] = C;
//	pts[5] = CD;
//	pts[6] = D;
//	pts[7] = DE;
//	pts[8] = E;
//	pts[9] = EF;
//	pts[10] = F;
//	pts[11] = FA;
//
//}
//
//double CGKMath::Nearest45(double dAngle) {
//	dAngle = dAngle * 180 / PI;
//	while (dAngle < 0) {
//		dAngle += 360;
//	}
//	while (dAngle > 360) {
//		dAngle -= 360;
//	}
//	if (dAngle < 90) {
//		dAngle = fabs(dAngle - 45);
//	}
//	else if (dAngle < 180) {
//		dAngle = fabs(dAngle - 135);
//	}
//	else if (dAngle < 270) {
//		dAngle = fabs(dAngle - 225);
//	}
//	else {
//		dAngle = fabs(dAngle - 315);
//	}
//	return dAngle;
//}
