//#include "pch.h"
#include "../Include/CurveOptm/shxRead.h"

#include <cmath>
#include <cstring>
#include <list>

using CHAR = char;
using LPSTR = CHAR*;

dxf_Point operator+(const dxf_Point& p1, const dxf_Point& p2)
{
    dxf_Point p;
    p.nColor = p1.nColor;
    p.px = p1.px + p2.px;
    p.py = p1.py + p2.py;
    p.ph = p1.ph + p2.ph;
    return p;
}

void dxf_PLine::AddPoint(const dxf_Point* addsp) {
    dxf_Point* pTmp = nullptr;

    pTmp = dp;

    dp = new dxf_Point[count + 1];
    memcpy(dp, pTmp, sizeof(dxf_Point) * count);
    dp[count] = *addsp;
    count++;

    DEL_ARRAY(pTmp);
}

void dxf_PLine::AddPoint(dxf_Point addsp) {
    AddPoint(&addsp);
}

void dxf_PLine::AddPoint(int addcount, dxf_Point* addsp)
{
    for (int i = 0; i < addcount; i++) {
        AddPoint(addsp + i);
    }
}

void dxf_LWPLine::AddPoint(dxf_Point* addsp)
{
    dxf_Point* pTmpP = nullptr;
    double* pTmpC = nullptr;

    pTmpP = dp;
    pTmpC = Curvature;

    dp = new dxf_Point[count + 1];
    memcpy(dp, pTmpP, sizeof(dxf_Point) * count);
    dp[count] = *addsp;

    Curvature = new double[count + 1];
    memcpy(Curvature, pTmpC, sizeof(double) * count);
    Curvature[count] = 0;

    count++;

    DEL_ARRAY(pTmpP);
    DEL_ARRAY(pTmpC);
}

SDxfLayerData::~SDxfLayerData() {
};

SDxfEntity::~SDxfEntity() {
}

dxf_Hatch::~dxf_Hatch() {
};

// ShxRead.cpp: implementation of the CShxRead class.
#define  pi 3.141592653

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CShxRead::CShxRead()
{
}

CShxRead::CShxRead(const std::string& mShxFileName, const std::string& mTxtFileName, int dir, double abase, int atype)
{
    shx_file_name = mShxFileName;
    txt_file_name = mTxtFileName;
    mANGDIR = dir;  //DXF图形角度方向定义
    mANGBASE = abase;  //起始角
    mAUNITS = atype;   //角度单位
}
CShxRead::~CShxRead()
{
    mPlsList.clear();
    // mPlsList.RemoveTail();
     //delete mShxDefineData;
}
//============================================================================
//仿宋体汉字字符转化为图形坐标
/*<参数说明>:
double a;     字体插入点的X坐标
double b;     字体插入点的Y坐标
double c,     字体对齐点的X坐标
double d,     字体对齐点的Y坐标
float w ,     字体宽度因子
float h,      字体高度
int LNum,     描述字体形的数据字节的数目
unsigned char FData []  描述字体的形定义数据
*/
void CShxRead::GetFsFontLines(double a, double b, double h, double w, double mAng, int LNum, unsigned char FData[])
{
    int n = 0;  //组成字的线的个数
    double k1 = 0, k2 = 0;
    int k = 2;
    dxf_PLine* pls, Tpls;
    double X = 0, Y = 0;
    dxf_Point Sp;
    ftl.x = 0;
    ftl.y = 0;

    for (int i = 1; i < LNum;)
    {
        switch (FData[i])
        {
        case 0:
        case 14:
        case 1:
            switch (FData[i + 1])
            {
            case 8:
                ftl.x += (char)FData[i + 2];                                                    //提取横坐标
                ftl.y += (char)FData[i + 3];
                //X=(ftl.x*c-ftl.y*d)*w*h/100.0+a+h*d;
                //Y=(ftl.x*d+ftl.y*c)*h/100.0+b-h*c;
                X = ftl.x * w * h / 100.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 100.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                //...
                Sp.px = X;                                                                    //将点坐标加入点结构
                Sp.py = Y;                                                                    //...
                Tpls.AddPoint(Sp);                                                         //将点结构加入折线结构
                n++;
                i += 4;
                break;
            case 9:
                for (k = 2; k < LNum;)
                {
                    k1 = ((char)FData[i + k] + (char)FData[i + k + 1]);
                    k2 = ((char)FData[i + k] - (char)FData[i + k + 1]);
                    if (k1 == 0 && k2 == 0)
                    {
                        i = i + k + 1;
                        break;
                    }
                    ftl.x += (char)FData[i + k];                                                   //提取横坐标
                    ftl.y += (char)FData[i + k + 1];                                                   //提取纵坐标
                    //X=(ftl.x*c-ftl.y*d)*w*h/100.0+a+h*d;
                    //Y=(ftl.x*d+ftl.y*c)*h/100.0+b-h*c;
                    X = ftl.x * w * h / 100.0;       //将字模数据转换为坐标
                    Y = ftl.y * h / 100.0 - h;
                    CalculateRoundCoord(0, 0, X, Y, mAng);
                    X += a;
                    Y += b;

                    Sp.px = X;                                                                     //...
                    Sp.py = Y;                                                                     //...
                    Tpls.AddPoint(Sp);
                    k += 2;
                }
                i++;
                n++;
                break;
            default:
                i++;
                break;
            }
            break;
        case 2:
            if (n > 0)                                   //判断折线的终点
            {
                pls = new dxf_PLine();
                pls->AddPoint(Tpls.count, Tpls.dp);
                mPlsList.push_back(pls);                  //将折线结构加入链表
                Tpls.count = 0;
            }
            n = 0;                                     //判断折线的起点
            if (FData[i + 1] == 8)
            {
                ftl.x += (char)FData[i + 2];
                ftl.y += (char)FData[i + 3];
                //X=(ftl.x*c-ftl.y*d)*w*h/100.0+a+h*d;
                //Y=(ftl.x*d+ftl.y*c)*h/100.0+b-h*c;
                X = ftl.x * w * h / 100.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 100.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;
                Sp.py = Y;
                Tpls.AddPoint(&Sp);
                n++;
                i += 4;
            }
            else {}
            break;
        case 3:
        case 4:
        case 05:
            if (FData[i + 1] == 2 && FData[i + 2] == 8)
            {
                i += 2;
            }
            else {}
            break;
        case 8:
            ftl.x += (char)FData[i + 1];
            ftl.y += (char)FData[i + 2];

            //X=(ftl.x*c-ftl.y*d)*w*h/100.0+a+h*d;
            //Y=(ftl.x*d+ftl.y*c)*h/100.0+b-h*c;
            X = ftl.x * w * h / 100.0;       //将字模数据转换为坐标
            Y = ftl.y * h / 100.0 - h;
            CalculateRoundCoord(0, 0, X, Y, mAng);
            X += a;
            Y += b;

            Sp.px = X;
            Sp.py = Y;
            Tpls.AddPoint(Sp);
            n++;
            i += 3;
            break;
        case 9:
        case 10:
        case 11:
        case 12:
        case 06:
            if (FData[i + 1] == 2 && FData[i + 2] == 8)
            {
                i += 5;
                if (n > 0)
                {
                    pls = new dxf_PLine();
                    pls->AddPoint(Tpls.count, Tpls.dp);
                    mPlsList.push_back(pls);                  //将最后一条折线加入链表
                }
            }
        case 13:
        default:
            i++;
            break;
        }
    }
    //delete [] Tpls.dp;
}

//============================================================================
//工程汉字字符转化为图形坐标（应考虑每个字的相对位置）
/*<参数说明>:
double a;     字体插入点的X坐标
double b;     字体插入点的Y坐标
double c,     字体对齐点的X坐标
double d,     字体对齐点的Y坐标
float w ,     字体宽度因子
float h,      字体高度
int LNum,     描述字体形的数据字节的数目
unsigned char FData []  描述字体的形定义数据
*/
void CShxRead::GetGbcbigFontLines(double a, double b, double h, double w, double mAng, int LNum, unsigned char FData[])
{
    int n = 0;
    int L = 1;
    int k = 0;
    dxf_PLine* pls, Tpls;           //组成字体的折线
    double X = 0, Y = 0;
    dxf_Point Sp;                       //组成字体的折线
    dxf_Point Ap[16];                   //字体中弧上坐标点
    ftl.x = 0;
    ftl.y = 0;
    //=================
    for (int i = 3; i < LNum;)                //解析形定义字节
    {
        switch (FData[i])                 //解析形定义字节转换为坐标点，将坐标点组合成描述字的折线
        {
        case 0:
        case 5:
        case 6:
        case 14:
        case 1:
            switch (FData[i + 1])                       //解析形定义中特殊字节
            {
            case 8:
                ftl.x += (char)FData[i + 2];                    //读取字模中的点值                                 //提取横坐标
                ftl.y += (char)FData[i + 3];                                                    //提取纵坐标
                //X=(ftl.x*c-ftl.y*d)*w*h/96.0+a+h*d;     //将字模数据转换为坐标
                //Y=(ftl.x*d+ftl.y*c)*h/96.0+b-h*c;
                X = ftl.x * w * h / 96.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 96.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;                                                                    //将点坐标加入点结构
                Sp.py = Y;                                                                    //...
                Tpls.AddPoint(Sp);                       //将点存到线上                                  //将点结构加入折线结构
                n++;
                i += 4;
                break;
            case 12:                          			//解析字体中的弧
            {
                double a1, a2, a3, a4, a5;
                a1 = ftl.x;                               //弧的起点的横坐标
                a2 = ftl.y;                               //弧的起点的纵坐标
                a3 = (char)FData[i + 2];					//弧的终点的横坐标
                a4 = (char)FData[i + 3];                    //弧的终点的纵坐标
                a5 = (char)FData[i + 4];					//弧的凸度
                LineToArc(a1, a2, a3, a4, a5);				//特殊线转化为弧线坐标
            }
            for (k = 0; k <= 15; k++)                         //将字模中弧上的点按16等份组成折线
            {
                //X=(Arc[k].px*c-Arc[k].py*d)*w*h/96.0+a+h*d;    //将字模中弧上的点数据转换为坐标（字模为96×96的点阵）
                //Y=(Arc[k].py*d+Arc[k].py*c)*h/96.0+b-h*c;	   //...

                X = Arc[k].px * w * h / 96.0;       //将字模数据转换为坐标
                Y = Arc[k].py * h / 96.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;                                                                     //...
                Sp.py = Y;                                                                     //...					                                        //...
                Tpls.AddPoint(&Sp);						     //将点存到线上
            }
            ftl.x += (char)FData[i + 2];                                                   //提取横坐标
            ftl.y += (char)FData[i + 3];

            //X=(ftl.x*c-ftl.y*d)*w*h/96.0+a+h*d;     //将字模数据转换为坐标
            //Y=(ftl.x*d+ftl.y*c)*h/96.0+b-h*c;
            X = ftl.x * w * h / 96.0;       //将字模数据转换为坐标
            Y = ftl.y * h / 96.0 - h;
            CalculateRoundCoord(0, 0, X, Y, mAng);
            X += a;
            Y += b;

            Sp.px = X;                                                                    //将点坐标加入点结构
            Sp.py = Y;
            Tpls.AddPoint(Sp);

            i += 5;
            n++;
            break;
            default:
                i++;
                break;
            }
            break;
        case 2:
            if (n > 0)                                   //判断折线的终点
            {
                std::string str, str1;
                pls = new dxf_PLine();
                pls->AddPoint(Tpls.count, Tpls.dp);
                mPlsList.push_back(pls);                  //将折线结构加入链表

                Tpls.count = 0;
                L++;
            }
            n = 0;                                     //判断折线的起点
            if (FData[i + 1] == 8)
            {
                ftl.x += (char)FData[i + 2];
                ftl.y += (char)FData[i + 3];

                //X=(ftl.x*c-ftl.y*d)*w*h/96.0+a+h*d;
                //Y=(ftl.x*d+ftl.y*c)*h/96.0+b-h*c;
                X = ftl.x * w * h / 96.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 96.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;
                Sp.py = Y;
                Tpls.AddPoint(Sp);
                n++;
                i += 4;
            }
            else {}
            break;
        case 3:
        case 4:
        case 7:
            if (FData[i + 1] == 142 && FData[i + 2] == 2)
            {
                i += 2;
            }
            else if (FData[i + 1] == 143 && FData[i + 2] == 0)
            {
                i += 2;
                if (n > 0)
                {
                    pls = new dxf_PLine();
                    pls->AddPoint(Tpls.count, Tpls.dp);
                    mPlsList.push_back(pls);                  //将最后一条折线加入链表
                }
            }
            else
            {
            }
            break;
        case 8:
            ftl.x += (char)FData[i + 1];
            ftl.y += (char)FData[i + 2];
            //X=(ftl.x*c-ftl.y*d)*w*h/96.0+a+h*d;
            //Y=(ftl.x*d+ftl.y*c)*h/96.0+b-h*c;
            X = ftl.x * w * h / 96.0;       //将字模数据转换为坐标
            Y = ftl.y * h / 96.0 - h;
            CalculateRoundCoord(0, 0, X, Y, mAng);
            X += a;
            Y += b;

            Sp.px = X;
            Sp.py = Y;
            Tpls.AddPoint(Sp);
            n++;
            i += 3;
            break;
        case 9:
        case 10:
        case 11:
        case 12:
            double a6, a7, a8, a9, a10;						 //解析字体中的弧
            a6 = ftl.x;
            a7 = ftl.y;
            a8 = (char)FData[i + 1];
            a9 = (char)FData[i + 2];
            a10 = (char)FData[i + 3];
            LineToArc(a6, a7, a8, a9, a10);
            for (k = 0; k <= 15; k++)
            {
                //X=(Arc[k].px*c-Arc[k].py*d)*w*h/96.0+a+h*d;
                //Y=(Arc[k].py*d+Arc[k].py*c)*h/96.0+b-h*c;	//...
                X = Arc[k].px * w * h / 96.0;       //将字模数据转换为坐标
                Y = Arc[k].py * h / 96.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;                                                                     //...
                Sp.py = Y;                                                                     //...					                                        //...
                Tpls.AddPoint(Sp);
            }
            ftl.x += (char)FData[i + 1];                                                   //提取横坐标
            ftl.y += (char)FData[i + 2];
            //X=(ftl.x*c-ftl.y*d)*w*h/96.0+a+h*d;          //将字模数据转换为坐标
            //Y=(ftl.x*d+ftl.y*c)*h/96.0+b-h*c;
            X = ftl.x * w * h / 96.0;       //将字模数据转换为坐标
            Y = ftl.y * h / 96.0 - h;
            CalculateRoundCoord(0, 0, X, Y, mAng);
            X += a;
            Y += b;

            Sp.px = X;
            Sp.py = Y;
            Tpls.AddPoint(Sp);
            i += 4;
            n++;
            break;
        case 13:
        default:
            i++;
            break;
        }
    }
    //delete [] Tpls.dp;
}
//==========================================================
//文本型汉字转化为图形坐标
/*<参数说明>:
double a;     字体插入点的X坐标
double b;     字体插入点的Y坐标
double c,     字体对齐点的X坐标
double d,     字体对齐点的Y坐标
float w ,     字体宽度因子
float h,      字体高度
int LNum,     描述字体形的数据字节的数目
unsigned char FData []  描述字体的形定义数据
*/
void CShxRead::GetHztxtFontLines(double a, double b, double h, double w, double mAng, int LNum, unsigned char FData[])
{
    int n = 0;
    int k = 0;
    int f = 0;
    double L = 0;
    double g = 1.41421356;
    double angle = 0;
    double excx = 0, excy = 0;

    dxf_PLine* pls, Tpls;    //组成字体的折线
    double X = 0, Y = 0;
    dxf_Point Sp;              //组成字体的折线
    dxf_Point Ap[16];         //字体中弧上坐标点
    ftl.x = 0;
    ftl.y = 0;

    //=================
    for (int i = 1; i < LNum;)         //解析形定义字节
    {
        switch (FData[i])         //解析形定义字节转换为坐标点，将坐标点组合成描述字的折线
        {
        case 0:
            i++;
            break;
        case 5:
        case 6:
        case 14:
        case 1:
            if (FData[i + 1] == 8)
            {
                ftl.x += (char)FData[i + 2];             //读取字模中的点值                                       //提取横坐标
                ftl.y += (char)FData[i + 3];                                                    //提取纵坐标
                //X=(ftl.x*c-ftl.y*d)*w*h/15.0+a+h*d;  //将字模数据转换为坐标
                //Y=(ftl.x*d+ftl.y*c)*h/15.0+b-h*c;					 	                                                                        //...
                X = ftl.x * w * h / 15.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 15.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;                                                                    //将点坐标加入点结构
                Sp.py = Y;                                                                    //...
                Tpls.AddPoint(Sp);        //将点存到线上                                                 //将点结构加入折线结构
                n++;
                i += 4;
            }
            else
            {
                L = ((char)FData[i + 1] & 0xf0) >> 4;    //读取字模中的矢量方向长度值
                k = ((char)FData[i + 1] & 0x0f);		//读取字模中的矢量方向的方向值
                angle = (double)(k * pi / 8.0);
                excx = cos(angle);
                excy = sin(angle);
                //{
                if (k == 8)                          //判断矢量方向
                {
                    excx = -1;
                    excy = 0;
                }
                else if (k == 4)
                {
                    excx = 0;
                    excy = 1;
                }
                else if (k == 12)
                {
                    excx = 0;
                    excy = -1;
                }
                if (k == 2 || k == 6 || k == 10 || k == 14)
                {
                    L = g * L;
                }
                if (k == 1 || k == 5 || k == 9 || k == 13)
                {
                    excx = 1;
                    excy = 0.5; //处理特殊方向值
                    if (k > 4)
                    {
                        excx = 1 * cos((k - 1) * pi / 8) - 0.5 * sin((k - 1) * pi / 8);
                        excy = 1 * sin((k - 1) * pi / 8) + 0.5 * cos((k - 1) * pi / 8);
                    }
                }
                if (k == 3 || k == 7 || k == 11 || k == 15)
                {
                    excx = 0.5;
                    excy = 1;
                    if (k > 4)
                    {
                        excx = 0.5 * cos((k - 3) * pi / 8) - 1 * sin((k - 3) * pi / 8);
                        excy = 0.5 * sin((k - 3) * pi / 8) + 1 * cos((k - 3) * pi / 8);
                    }
                }
                //}
                ftl.x += (double)(excx * L);                   // 解析矢量方向为坐标值
                ftl.y += (double)(excy * L);
                //X=(ftl.x*c-ftl.y*d)*w*h/15.0+a+h*d;    //将字模数据转换为坐标
                //Y=(ftl.x*d+ftl.y*c)*h/15.0+b-h*c;					 	                                                                        //...
                X = ftl.x * w * h / 15.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 15.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;
                Sp.py = Y;                                 //将点坐标加入点结构
                Tpls.AddPoint(Sp);                     //将点存到线上
                n++;
                i += 2;
            }
            f = ((double)FData[i] - 15);				   //判断并读取矢量方向
            for (f; f >= 0;)
            {
                L = ((char)FData[i] & 0xf0) >> 4;
                k = ((char)FData[i] & 0x0f);
                angle = (double)(k * pi / 8.0);
                excx = cos(angle);
                excy = sin(angle);
                //{
                if (k == 8)                          //判断矢量方向
                {
                    excx = -1;
                    excy = 0;
                }
                else if (k == 4)
                {
                    excx = 0;
                    excy = 1;
                }
                else if (k == 12)
                {
                    excx = 0;
                    excy = -1;
                }
                if (k == 2 || k == 6 || k == 10 || k == 14)
                {
                    L = g * L;
                }
                if (k == 1 || k == 5 || k == 9 || k == 13)
                {
                    excx = 1;
                    excy = 0.5;
                    if (k > 4)
                    {
                        excx = 1.0 * cos((k - 1) * pi / 8.0) - 0.5 * sin((k - 1) * pi / 8.0);
                        excy = 1.0 * sin((k - 1) * pi / 8.0) + 0.5 * cos((k - 1) * pi / 8.0);
                    }
                }
                if (k == 3 || k == 7 || k == 11 || k == 15)
                {
                    excx = 0.5;
                    excy = 1;
                    if (k > 4)
                    {
                        excx = (double)(0.5 * cos((k - 3.0) * pi / 8.0) - 1 * sin((k - 3.0) * pi / 8.0));
                        excy = (double)(0.5 * sin((k - 3.0) * pi / 8.0) + 1 * cos((k - 3.0) * pi / 8.0));
                    }
                }
                //}
                ftl.x += (double)(excx * L);
                ftl.y += (double)(excy * L);
                //X=(ftl.x*c-ftl.y*d)*w*h/15.0+a+h*d;
                //Y=(ftl.x*d+ftl.y*c)*h/15.0+b-h*c;					 	                                                                        //...
                X = ftl.x * w * h / 15.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 15.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;                                                                    //将点坐标加入点结构
                Sp.py = Y;                                                                    //...
                Tpls.AddPoint(Sp);                                                         //将点结构加入折线结构
                n++;
                i++;
                f = ((double)FData[i] - 15);               //判断是否为矢量方向
            }
            break;
        case 2:
            if (n > 0)                                   //判断折线的终点
            {
                std::string str, str1;
                pls = new dxf_PLine();
                pls->AddPoint(Tpls.count, Tpls.dp);
                mPlsList.push_back(pls);                  //将折线结构加入链表

                Tpls.count = 0;
            }
            n = 0;                                     //判断折线的起点
            if (FData[i + 1] == 8)
            {
                ftl.x += (char)FData[i + 2];
                ftl.y += (char)FData[i + 3];
                //X=(ftl.x*c-ftl.y*d)*w*h/15.0+a+h*d;
                //Y=(ftl.x*d+ftl.y*c)*h/15.0+b-h*c;
                X = ftl.x * w * h / 15.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 15.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;
                Sp.py = Y;
                Tpls.AddPoint(Sp);					//将点存到线上
                n++;
                i += 4;
            }
            else
            {
                L = ((char)FData[i + 1] & 0xf0) >> 4;    //读取字模中的矢量方向长度值
                k = ((char)FData[i + 1] & 0x0f);	   //读取字模中的矢量方向的方向值
                angle = (double)(k * pi / 8.0);
                excx = cos(angle);
                excy = sin(angle);
                //{
                if (k == 8)                       //判断矢量方向
                {
                    excx = -1;
                    excy = 0;
                }
                else if (k == 4)
                {
                    excx = 0;
                    excy = 1;
                }
                else if (k == 12)
                {
                    excx = 0;
                    excy = -1;
                }
                if (k == 2 || k == 6 || k == 10 || k == 14)
                {
                    L = g * L;
                }    //处理特殊方向值
                if (k == 1 || k == 5 || k == 9 || k == 13)
                {
                    excx = 1;
                    excy = 0.5;
                    if (k > 4)
                    {
                        excx = 1 * cos((k - 1) * pi / 8) - 0.5 * sin((k - 1) * pi / 8);
                        excy = 1 * sin((k - 1) * pi / 8) + 0.5 * cos((k - 1) * pi / 8);
                    }
                }
                if (k == 3 || k == 7 || k == 11 || k == 15)
                {
                    excx = 0.5;
                    excy = 1;
                    if (k > 4)
                    {
                        excx = (double)(0.5 * cos((k - 3) * pi / 8.0) - 1 * sin((k - 3) * pi / 8.0));
                        excy = (double)(0.5 * sin((k - 3) * pi / 8.0) + 1 * cos((k - 3) * pi / 8.0));
                    }
                }
                //}
                ftl.x += (double)(excx * L);                          // 解析矢量方向为坐标值
                ftl.y += (double)(excy * L);
                //X=(ftl.x*c-ftl.y*d)*w*h/15.0+a+h*d;                //将字模数据转换为坐标
                //Y=(ftl.x*d+ftl.y*c)*h/15.0+b-h*c;					 	                                                                        //...
                X = ftl.x * w * h / 15.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 15.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;                                                         //将点坐标加入点结构
                Sp.py = Y;                                                          //...
                Tpls.AddPoint(Sp);                                //将点结构加入折线结构
                n++;
                i += 2;
            }
            break;
        case 3:
        case 4:
        case 7:
        case 8:
            ftl.x += (char)FData[i + 1];                       //读取字模中的点值
            ftl.y += (char)FData[i + 2];
            //X=(ftl.x*c-ftl.y*d)*w*h/15.0+a+h*d;           //将字模数据转换为坐标
            //Y=(ftl.x*d+ftl.y*c)*h/15.0+b-h*c;
            X = ftl.x * w * h / 15.0;       //将字模数据转换为坐标
            Y = ftl.y * h / 15.0 - h;
            CalculateRoundCoord(0, 0, X, Y, mAng);
            X += a;
            Y += b;

            Sp.px = X;
            Sp.py = Y;
            Tpls.AddPoint(Sp);                            //将点存到线上
            n++;
            i += 3;
            f = ((double)FData[i] - 15);
            for (f; f >= 0;)
            {
                L = ((char)FData[i] & 0xf0) >> 4;              //读取字模中的矢量方向长度值
                k = ((char)FData[i] & 0x0f);
                angle = (double)(k * pi / 8.0);
                excx = cos(angle);
                excy = sin(angle);
                //{
                if (k == 8)
                {
                    excx = -1;
                    excy = 0;
                }
                else if (k == 4)
                {
                    excx = 0;
                    excy = 1;
                }
                else if (k == 12)
                {
                    excx = 0;
                    excy = -1;
                }

                if (k == 2 || k == 6 || k == 10 || k == 14)
                {
                    L = g * L;
                }
                if (k == 1 || k == 5 || k == 9 || k == 13)
                {
                    excx = 1;
                    excy = 0.5;
                    if (k > 4)
                    {
                        excx = (double)(1.0 * cos((k - 1) * pi / 8.0) - 0.5 * sin((k - 1) * pi / 8.0));
                        excy = (double)(1.0 * sin((k - 1) * pi / 8.0) + 0.5 * cos((k - 1) * pi / 8.0));
                    }
                }
                if (k == 3 || k == 7 || k == 11 || k == 15)
                {
                    excx = 0.5;
                    excy = 1;
                    if (k > 4)
                    {
                        excx = (double)(0.5 * cos((k - 3) * pi / 8) - 1 * sin((k - 3) * pi / 8.0));
                        excy = (double)(0.5 * sin((k - 3) * pi / 8) + 1 * cos((k - 3) * pi / 8.0));
                    }
                }
                //}

                ftl.x += (double)(excx * L);
                ftl.y += (double)(excy * L);
                //X=(ftl.x*c-ftl.y*d)*w*h/15.0+a+h*d;
                //Y=(ftl.x*d+ftl.y*c)*h/15.0+b-h*c;					 	                                                                        //...
                X = ftl.x * w * h / 15.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 15.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;                                                                    //将点坐标加入点结构
                Sp.py = Y;                                                                    //...
                Tpls.AddPoint(Sp);                                                         //将点结构加入折线结构
                n++;
                i++;
                f = ((double)FData[i] - 15);
            }
            break;

        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        default:
            i++;
            break;
        }
    }
    //delete [] Tpls.dp;
}

//===========================================
//黑体汉字字符转化为图形坐标
/*<参数说明>:
double a;     字体插入点的X坐标
double b;     字体插入点的Y坐标
double c,     字体对齐点的X坐标
double d,     字体对齐点的Y坐标
float w ,     字体宽度因子
float h,      字体高度
int LNum,     描述字体形的数据字节的数目
unsigned char FData []  描述字体的形定义数据
*/
void CShxRead::GetHtFontLines(double a, double b, double h, double w, double mAng, int LNum, unsigned char FData[])
{
    int n = 0;
    int k = 0;
    int f = 0;
    double L = 0;
    double angle = 0;
    double excx = 0, excy = 0;
    double g = 1.41421356;
    double r = 0;
    dxf_PLine* pls, Tpls;             //组成字体的折线
    double X = 0, Y = 0;

    dxf_Point Sp;                        //组成字体的折线上的点
    ftl.x = 0;
    ftl.y = 0;
    r = cos(pi / 8);
    //=================
    for (int i = 1; i < LNum;)                    //解析形定义字节
    {
        switch (FData[i])                    //解析形定义字节转换为坐标点，将坐标点组合成描述字的折线
        {
        case 0:
            i++;
            break;
        case 5:
        case 6:
        case 14:
        case 1:
            if (FData[i + 1] == 8)
            {
                ftl.x += (char)FData[i + 2];                   //读取字模中的点值                                   //提取横坐标
                ftl.y += (char)FData[i + 3];                                                    //提取纵坐标
                //X=(ftl.x*c-ftl.y*d)*w*h/64.0+a+h*d;       //将字模数据转换为坐标
                //Y=(ftl.x*d+ftl.y*c)*h/64.0+b-h*c;

                X = ftl.x * w * h / 64.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 64.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;                                                                    //将点坐标加入点结构
                Sp.py = Y;                                                                    //...
                Tpls.AddPoint(Sp);                       //将点存到线上                                  //将点结构加入折线结构
                n++;
                i += 4;
            }
            else
            {
                L = ((char)FData[i + 1] & 0xf0) >> 4;         //读取字模中的矢量方向长度值
                k = ((char)FData[i + 1] & 0x0f);			//读取字模中的矢量方向的方向值
                angle = (double)(k * pi / 8.0);
                excx = cos(angle);
                excy = sin(angle);
                //{
                if (k == 8)                              //判断矢量方向
                {
                    excx = -1;
                    excy = 0;
                }
                else if (k == 4)
                {
                    excx = 0;
                    excy = 1;
                }
                else if (k == 12)
                {
                    excx = 0;
                    excy = -1;
                }
                if (k == 2 || k == 6 || k == 10 || k == 14)
                {
                    L = g * L;
                }
                if (k % 2 == 1)
                {
                    L = (1.0 / r) * L;
                }
                //}
                ftl.x += (double)(excx * L);              // 解析矢量方向为坐标值
                ftl.y += (double)(excy * L);
                //X=(ftl.x*c-ftl.y*d)*w*h/64.0+a+h*d;
                //Y=(ftl.x*d+ftl.y*c)*h/64.0+b-h*c;					 	                                                                        //...

                X = ftl.x * w * h / 64.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 64.0 - h;

                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;                                                                    //将点坐标加入点结构
                Sp.py = Y;                                                                    //...
                Tpls.AddPoint(Sp);                                                         //将点结构加入折线结构
                n++;
                i += 2;
            }
            f = ((double)FData[i] - 15);		          //判断并读取矢量方向
            for (f; f >= 0;)
            {
                L = ((char)FData[i] & 0xf0) >> 4;
                k = ((char)FData[i] & 0x0f);
                angle = (double)(k * pi / 8.0);
                excx = cos(angle);
                excy = sin(angle);
                //{
                if (k == 8)
                {
                    excx = -1;
                    excy = 0;
                }
                if (k == 4)
                {
                    excx = 0;
                    excy = 1;
                }
                if (k == 12)
                {
                    excx = 0;
                    excy = -1;
                }
                if (k == 2 || k == 6 || k == 10 || k == 14)
                {
                    L = g * L;
                }
                if (k == 1 || k == 3 || k == 5 || k == 7 || k == 9 || k == 11 || k == 13 || k == 15)
                {
                    L = (1.0 / r) * L;
                }
                //}
                ftl.x += (double)(excx * L);
                ftl.y += (double)(excy * L);
                //X=(ftl.x*c-ftl.y*d)*w*h/64.0+a+h*d;
                //Y=(ftl.x*d+ftl.y*c)*h/64.0+b-h*c;

                X = ftl.x * w * h / 64.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 64.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;                                                                    //将点坐标加入点结构
                Sp.py = Y;                                                                    //...
                Tpls.AddPoint(Sp);                                                         //将点结构加入折线结构
                n++;
                i++;
                f = ((double)FData[i] - 15);
            }
            break;
        case 2:
            if (n > 0)                                   //判断折线的终点
            {
                std::string str, str1;
                pls = new dxf_PLine();
                pls->AddPoint(Tpls.count, Tpls.dp);
                mPlsList.push_back(pls);                  //将折线结构加入链表

                Tpls.count = 0;
            }
            n = 0;                                     //判断折线的起点
            if (FData[i + 1] == 8)
            {
                ftl.x += (char)FData[i + 2];
                ftl.y += (char)FData[i + 3];
                //X=(ftl.x*c-ftl.y*d)*w*h/64.0+a+h*d;
                //Y=(ftl.x*d+ftl.y*c)*h/64.0+b-h*c;

                X = ftl.x * w * h / 64.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 64.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;
                Sp.py = Y;
                Tpls.AddPoint(Sp);
                n++;
                i += 4;
            }
            else
            {
            }
            break;
        case 3:
        case 4:
        case 7:
        case 8:
            ftl.x += (char)FData[i + 1];
            ftl.y += (char)FData[i + 2];
            //X=(ftl.x*c-ftl.y*d)*w*h/64.0+a+h*d;
            //Y=(ftl.x*d+ftl.y*c)*h/64.0+b-h*c;

            X = ftl.x * w * h / 64.0;       //将字模数据转换为坐标
            Y = ftl.y * h / 64.0 - h;
            CalculateRoundCoord(0, 0, X, Y, mAng);
            X += a;
            Y += b;

            Sp.px = X;
            Sp.py = Y;
            Tpls.AddPoint(Sp);
            n++;
            i += 3;

            f = ((double)FData[i] - 15.0);
            for (f; f >= 0;)
            {
                L = ((char)FData[i] & 0xf0) >> 4;
                k = ((char)FData[i] & 0x0f);
                angle = (double)(k * pi / 8.0);
                excx = cos(angle);
                excy = sin(angle);
                if (k == 8)
                {
                    excx = -1;
                    excy = 0;
                }
                else if (k == 4)
                {
                    excx = 0;
                    excy = 1;
                }
                else if (k == 12)
                {
                    excx = 0;
                    excy = -1;
                }
                if (k == 2 || k == 6 || k == 10 || k == 14)
                {
                    L = g * L;
                }
                if (k == 1 || k == 3 || k == 5 || k == 7 || k == 9 || k == 11 || k == 13 || k == 15)
                {
                    L = (1.0 / r) * L;
                }
                ftl.x += (double)(excx * L);
                ftl.y += (double)(excy * L);
                //X=(ftl.x*c-ftl.y*d)*w*h/64.0+a+h*d;
                //Y=(ftl.x*d+ftl.y*c)*h/64.0+b-h*c;

                X = ftl.x * w * h / 64.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 64.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;                                                                    //将点坐标加入点结构
                Sp.py = Y;                                                                    //...
                Tpls.AddPoint(Sp);                                                         //将点结构加入折线结构
                n++;
                i++;
                f = ((double)FData[i] - 15.0);
            }
            break;
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        default:
            i++;
            break;
        }
    }
    //delete [] Tpls.dp;
}
//==========================================================
//空心字转化为图形坐标
/*<参数说明>:
double a;     字体插入点的X坐标
double b;     字体插入点的Y坐标
double c,     字体对齐点的X坐标
double d,     字体对齐点的Y坐标
float w ,     字体宽度因子
float h,      字体高度
int LNum,     描述字体形的数据字节的数目
unsigned char FData []  描述字体的形定义数据
*/
void CShxRead::GetKhzFontLines(double a, double b, double h, double w, double mAng, int LNum, unsigned char FData[])
{
    int n = 0;  //组成字的线的个数
    int k = 0;
    int f = 0;
    double L = 0;
    double angle = 0;
    double excx = 0, excy = 0;
    double g = 1.41421356;
    double r = 1.1180339;
    dxf_PLine* pls, Tpls;       //组成字体的折线
    double X = 0, Y = 0;
    dxf_Point Sp;//,Ap[16]          //组成字体的折线上的点
    ftl.x = 0;
    ftl.y = 0;
    //=================
    for (int i = 1; i < LNum;)           //解析形定义字节
    {
        switch (FData[i])            //解析形定义字节转换为坐标点，将坐标点组合成描述字的折线
        {
        case 0:
            i++;
            break;
        case 5:
        case 6:
        case 14:
        case 1:
            if (FData[i + 1] == 8)
            {
                ftl.x += (char)FData[i + 2];                       //读取字模中的点值     //提取横坐标
                ftl.y += (char)FData[i + 3];
                //X=(ftl.x*c-ftl.y*d)*w*h/64.0+a+h*d;
                //Y=(ftl.x*d+ftl.y*c)*h/64.0+b-h*c;
                X = ftl.x * w * h / 64.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 64.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;                                              //将点坐标加入点结构
                Sp.py = Y;                                                         //...
                Tpls.AddPoint(Sp);                                  //将点结构加入折线结构
                n++;
                i += 4;
            }
            else
            {
                L = ((char)FData[i + 1] & 0xf0) >> 4;           //读取字模中的矢量方向长度值
                k = ((char)FData[i + 1] & 0x0f);		//读取字模中的矢量方向的方向值
                angle = k * pi / 8;
                excx = cos(angle);
                excy = sin(angle);
                //{
                //{
                if (k == 8)                      //判断矢量方向
                {
                    excx = -1;
                    excy = 0;
                }
                else if (k == 4)
                {
                    excx = 0;
                    excy = 1;
                }
                else if (k == 12)
                {
                    excx = 0;
                    excy = -1;
                }
                if (k == 2 || k == 6 || k == 10 || k == 14)
                {
                    L = g * L;
                }				 //处理特殊方向值
                if (k == 1 || k == 3 || k == 5 || k == 7 || k == 9 || k == 11 || k == 13 || k == 15)
                {
                    L = r * L;
                }
                //}
                ftl.x += (double)(excx * L);                          // 解析矢量方向为坐标值
                ftl.y += (double)(excy * L);
                //X=(ftl.x*c-ftl.y*d)*w*h/64.0+a+h*d;            //将字模数据转换为坐标(字模为64×64的点阵)
                //Y=(ftl.x*d+ftl.y*c)*h/64.0+b-h*c;
                X = ftl.x * w * h / 64.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 64.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;                                                  //将点坐标加入点结构
                Sp.py = Y;                                                       //...
                Tpls.AddPoint(Sp);                                        //将点结构加入折线结构
                n++;
                i += 2;
                //}
            }
            f = ((double)FData[i] - 15);
            for (f; f >= 0;)
            {
                L = ((char)FData[i] & 0xf0) >> 4;
                k = ((char)FData[i] & 0x0f);
                angle = k * pi / 8;
                excx = cos(angle);
                excy = sin(angle);
                //{
                if (k == 8)
                {
                    excx = -1;
                    excy = 0;
                }
                else if (k == 4)
                {
                    excx = 0;
                    excy = 1;
                }
                else if (k == 12)
                {
                    excx = 0;
                    excy = -1;
                }
                if (k == 2 || k == 6 || k == 10 || k == 14)
                {
                    L = g * L;
                }
                if (k == 1 || k == 3 || k == 5 || k == 7 || k == 9 || k == 11 || k == 13 || k == 15)
                {
                    L = r * L;
                }
                //}
                ftl.x += (double)(excx * L);
                ftl.y += (double)(excy * L);
                //X=(ftl.x*c-ftl.y*d)*w*h/64.0+a+h*d;
                //Y=(ftl.x*d+ftl.y*c)*h/64.0+b-h*c;					 	                                                                        //...
                X = ftl.x * w * h / 64.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 64.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;                                                                    //将点坐标加入点结构
                Sp.py = Y;                                                                    //...
                Tpls.AddPoint(Sp);                                                         //将点结构加入折线结构
                n++;
                i++;
                f = ((double)FData[i] - 15);
            }
            break;
        case 2:
            if (n > 0)                                   //判断折线的终点
            {
                std::string str, str1;
                pls = new dxf_PLine();
                pls->AddPoint(Tpls.count, Tpls.dp);
                mPlsList.push_back(pls);                  //将折线结构加入链表

                Tpls.count = 0;
            }
            n = 0;                                     //判断折线的起点
            if (FData[i + 1] == 8)
            {
                ftl.x += (char)FData[i + 2];
                ftl.y += (char)FData[i + 3];
                //X=(ftl.x*c-ftl.y*d)*w*h/64.0+a+h*d;
                //Y=(ftl.x*d+ftl.y*c)*h/64.0+b-h*c;
                X = ftl.x * w * h / 64.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 64.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;
                Sp.py = Y;
                Tpls.AddPoint(Sp);
                n++;
                i += 4;
            }
            else
            {
                L = ((char)FData[i + 1] & 0xf0) >> 4;
                k = ((char)FData[i + 1] & 0x0f);
                angle = k * pi / 8;
                excx = cos(angle);
                excy = sin(angle);
                //{
                if (k == 8)
                {
                    excx = -1;
                    excy = 0;
                }
                else if (k == 4)
                {
                    excx = 0;
                    excy = 1;
                }
                else if (k == 12)
                {
                    excx = 0;
                    excy = -1;
                }
                if (k == 2 || k == 6 || k == 10 || k == 14)
                {
                    L = g * L;
                }
                if (k == 1 || k == 3 || k == 5 || k == 7 || k == 9 || k == 11 || k == 13 || k == 15)
                {
                    L = r * L;
                }
                //}
                ftl.x += (double)(excx * L);
                ftl.y += (double)(excy * L);
                //X=(ftl.x*c-ftl.y*d)*w*h/64.0+a+h*d;
                //Y=(ftl.x*d+ftl.y*c)*h/64.0+b-h*c;					 	                                                                        //...
                X = ftl.x * w * h / 64.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 64.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;                                                                    //将点坐标加入点结构
                Sp.py = Y;                                                                    //...
                Tpls.AddPoint(Sp);                                                         //将点结构加入折线结构
                n++;
                i += 2;
            }
            break;
        case 3:
        case 4:
        case 7:
        case 8:
            ftl.x += (char)FData[i + 1];
            ftl.y += (char)FData[i + 2];
            //X=(ftl.x*c-ftl.y*d)*w*h/64.0+a+h*d;
            //Y=(ftl.x*d+ftl.y*c)*h/64.0+b-h*c;
            X = ftl.x * w * h / 64.0;       //将字模数据转换为坐标
            Y = ftl.y * h / 64.0 - h;
            CalculateRoundCoord(0, 0, X, Y, mAng);
            X += a;
            Y += b;

            Sp.px = X;
            Sp.py = Y;
            Tpls.AddPoint(Sp);
            n++;
            i += 3;
            f = ((double)FData[i] - 15);
            for (f; f > 0;)
            {
                L = ((char)FData[i] & 0xf0) >> 4;
                k = ((char)FData[i] & 0x0f);
                angle = k * pi / 8;
                excx = cos(angle);
                excy = sin(angle);
                //{
                if (k == 8)
                {
                    excx = -1;
                    excy = 0;
                }
                else if (k == 4)
                {
                    excx = 0;
                    excy = 1;
                }
                else if (k == 12)
                {
                    excx = 0;
                    excy = -1;
                }
                if (k == 2 || k == 6 || k == 10 || k == 14)
                {
                    L = g * L;
                }
                if (k == 1 || k == 3 || k == 5 || k == 7 || k == 9 || k == 11 || k == 13 || k == 15)
                {
                    L = r * L;
                }
                //}
                ftl.x += (double)(excx * L);
                ftl.y += (double)(excy * L);
                //X=(ftl.x*c-ftl.y*d)*w*h/64.0+a+h*d;
                //Y=(ftl.x*d+ftl.y*c)*h/64.0+b-h*c;					 	                                                                        //...
                X = ftl.x * w * h / 64.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 64.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;                                                                    //将点坐标加入点结构
                Sp.py = Y;                                                                    //...
                Tpls.AddPoint(Sp);                                                         //将点结构加入折线结构
                n++;
                i++;
                f = ((double)FData[i] - 15);
            }
            break;
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        default:
            i++;
            break;
        }
    }
    //delete [] Tpls.dp;
}

/*void CShxRead::GetLtypeLines( double a,double b,double c,double d,double h,double w,double mAng,int LNum,unsigned char FData[])
{
}
*/
//==============================================================
//<<功能及用途>>:读取并处理DXF文件中的形及汉字
//<<返回值>>:
//<<参数说明>>: mFontType 字库对应的类型号  0--国标  1--空心体
//              2--空心黑体  3--仿宋  4--HZTXT

dxf_TextPLine* CShxRead::GetShxGraMT(dxf_MText mMtext, int mFontType)
{
    double x0;					//字体插入点的X坐标
    double y0;					//字体插入点的Y坐标
    double x1;					//字体对齐点的X坐标
    double y1;					//字体对齐点的Y坐标
    double FHeight;				//字体高度
    double FWidth;				//字宽与高度比例
    std::string mFontStr;			//字体的ASCII 码
    //double LTscale;				//字体参考矩形宽度

    double    mAngle;		    //50 旋转角度
    int TextsHorizontal;		//71 水平对齐方式
    int TextsdDirection;		//72 绘制方向
    double TextsRect;		    //41 文字框矩形宽
    //=====================================================================

    x0 = mMtext.dp.px;							//字体插入点的X坐标
    y0 = mMtext.dp.py;							//字体插入点的Y坐标
    x1 = mMtext.mp.px;							//字体对齐点的X坐标
    y1 = mMtext.mp.py;							//字体对齐点的Y坐标
    FHeight = mMtext.dTextHeight;					//字体高度
    FWidth = mMtext.dTextWidth;					//字宽与高度比例
    mFontStr = mMtext.szText;						//字体的ASCII 码
    //LTscale=mMtext.LineScale;					//绘制比例
    mAngle = mMtext.dRoundAngle;				//50 旋转角度
    TextsHorizontal = mMtext.nTextsHorizontal;	//71 水平对齐方式
    TextsdDirection = mMtext.nTextsdDirection;    //72 绘制方向
    TextsRect = mMtext.dTextRec;		            //41 文字框矩形宽

    double x2 = 0, y2 = 0, x4, y4;
    double x3 = x0, y3 = y0;

    mAngle = pi / 2.00 - CalculateAzimuth(0, 0, x1, y1);

    //如果角度单位为度，则计算时化为弧度
    //0 = 十进制度数；1 = 度/分/秒；2 = 百分度；3 = 弧度

 //=====================================================================

    int strlengh;
    int i = 0, k = 0, k1 = 0;
    int ItemNumber = 0;
    CHAR SignFont[20];
    char temp;

    //=============================================================
    x2 = y2 = 0;
    strlengh = mFontStr.size();
    if (mFontStr[0] == '{')
    {
        mFontStr = mFontStr.substr(5, strlengh - 6);
    }

    strlengh = mFontStr.size();
    //计算字长
    double x2back = x0;
    for (i = 0; i < strlengh; i++)
    {
        temp = mFontStr[i];
        if (temp == '\\')
        {
            if (mFontStr[i + 1] == '{' || mFontStr[i + 1] == '}' || mFontStr[i + 1] == '\\')
                continue;
        }
        if (temp == ' ' && mFontStr[i + 1] == '&')
            continue;

        if ((unsigned short)temp > 0xa0)   //如果汉字形
        {
            strcpy(SignFont, mFontStr.substr(i, 2).c_str());
            i++;
            k1++;
            //根据排列方式重新定义基准坐标
            if (i > 0)
            {
                x4 = x2;
                y4 = 0;
                CalculateRoundCoord(0, 0, x4, y4, mAngle);
                x0 += x4;
                y0 += y4;
            }

            if (sqrt((x0 - x3) * (x0 - x3) + (y0 - y3) * (y0 - y3)) + FHeight / 1.66667 > TextsRect)
            {
                x4 = x3;
                y4 = y3 - FHeight * 1.66667;
                CalculateRoundCoord(x3, y3, x4, y4, mAngle);
                x3 = x0 = x4;
                y3 = y0 = y4;
            }

            switch (mFontType)
            {
            case 0:  //0--国标
                x2 = FHeight * FWidth - FHeight * 0.27095;
                break;
            case 1:  //1--空心体
                x2 = FHeight * FWidth + FHeight * 0.015605;
                break;
            case 2: //2--空心黑体
                x2 = FHeight * FWidth + FHeight * 0.012467;
                break;
            case 3: //3--仿宋
                x2 = FHeight * FWidth;  //+FHeight*0.012467;
                break;
            case 4: //4--HZTXT
                x2 = FHeight * FWidth + FHeight * 0.13335;
                break;
            default:
                break;
            }
        }
        else if (temp == '\\' && mFontStr[i + 1] == 'P')
        {
            i++;

            x4 = x3;
            y4 = y3 - FHeight * 1.66667;
            CalculateRoundCoord(x3, y3, x4, y4, mAngle);
            x3 = x0 = x4;
            y3 = y0 = y4;
            x2 = 0;
        }
        else       //是如果普通形
        {
            k++;
            //根据排列方式重新定义基准坐标
            if (temp >= 0x21 && temp <= 0x2f) x2 -= 0.0075 * FHeight * FWidth;
            else if (temp >= 0x3a && temp <= 0x3f) x2 -= 0.0075 * FHeight * FWidth;

            if (i > 0)
            {
                x4 = x2;
                y4 = 0;
                CalculateRoundCoord(0, 0, x4, y4, mAngle);
                x0 += x4;
                y0 += y4;
            }
            if (mFontType == 0)
            {
                x2 = FHeight * FWidth + FHeight * 0.00785;
            }
            else if (mFontType == 1)
            {
                x2 = FHeight * FWidth + FHeight * 0.00785;
            }
            else if (mFontType == 2)
            {
                x2 = FHeight * FWidth + FHeight * 0.00785;
            }
            else if (mFontType == 3)
            {
                x2 = FHeight * FWidth;
            }
            else if (mFontType == 4)
            {
                x2 = FHeight * FWidth + FHeight * 0.00785;
            }

            if (temp == 'i') x2 -= 0.6668 * FHeight * FWidth;
            else if (temp == 'I' || temp == '1') x2 -= 0.3334 * FHeight * FWidth;
            else if (temp == 'W') x2 += 0.3353 * FHeight * FWidth;
            else if (temp == 'V') x2 += 0.3325 * FHeight * FWidth;
            else if (temp == 'j' || temp == '0') x2 -= 0.1668 * FHeight * FWidth;
            else if (temp == 'l') x2 -= 0.5005 * FHeight * FWidth;
            else if (temp == 'b') x2 -= 0.0045 * FHeight * FWidth;
            else if (temp == '|') x2 -= 0.6745 * FHeight * FWidth;

            if (temp >= 0x21 && temp <= 0x2f) x2 -= 0.5008 * FHeight * FWidth;
            else if (temp >= 0x3a && temp <= 0x3f) x2 -= 0.5008 * FHeight * FWidth;

            if (temp == 0x2e || temp == 0x3a) x2 -= 0.1663 * FHeight * FWidth;
            else if (temp == '"') x2 += 0.1608 * FHeight * FWidth;
            else if (temp == '?' || temp == '<' || temp == '>') x2 += 0.3328 * FHeight * FWidth;
            else if (temp == '+') x2 += 0.5048 * FHeight * FWidth;
            else if (temp == '-') x2 += 0.4988 * FHeight * FWidth;
            else if (temp == '!') x2 -= 0.1736 * FHeight * FWidth;
            else if (temp == 0x60) x2 -= 0.5076 * FHeight * FWidth;
            else if (temp == '~') x2 -= 0.0084 * FHeight * FWidth;
            else if (temp == '$') x2 += 0.4980 * FHeight * FWidth;
            else if (temp == '%') x2 += 0.4948 * FHeight * FWidth;
            else if (temp == '#') x2 += 0.5002 * FHeight * FWidth;
            else if (temp == '&') x2 += 0.5028 * FHeight * FWidth;
            else if (temp == '*') x2 += 0.4916 * FHeight * FWidth;
            else if (temp == '{' || temp == '}') x2 -= 0.3412 * FHeight * FWidth;
            else if (temp == '[' || temp == ']') x2 -= 0.3412 * FHeight * FWidth;
        }
    }
    x2back = x0 - x2back;

    x0 = mMtext.dp.px;							//字体插入点的X坐标
    y0 = mMtext.dp.py;							//字体插入点的Y坐标
    x1 = mMtext.mp.px;							//字体对齐点的X坐标
    y1 = mMtext.mp.py;							//字体对齐点的Y坐标

    // attachmentPoint: 1-3上对齐, 4-6中对齐, 7-9下对齐
    // 水平: 1,4,7=左  2,5,8=中  3,6,9=右
    // 垂直偏移计算：(attachmentPoint-1)/3 得到 0=上, 1=中, 2=下
    int vAlign = (TextsHorizontal - 1) / 3;  // 0=上, 1=中, 2=下
    int hAlign = (TextsHorizontal - 1) % 3;  // 0=左, 1=中, 2=右

    if (TextsHorizontal >= 1 && TextsHorizontal <= 9)
    {
        if (mAngle == 0)
        {
            // 水平对齐调整
            if (hAlign == 1) // 中
                x0 = x0 - x2back / 2.0;
            else if (hAlign == 2) // 右
                x0 = x0 - x2back;

            // 垂直对齐调整（基于SHX绘制特性，需要加上相应偏移）
            if (vAlign == 0) // 上对齐
                y0 = y0 + FHeight;
            else if (vAlign == 1) // 中对齐
                y0 = y0 + FHeight / 2.0;
            // vAlign == 2 (下对齐) 不需要调整，插入点就是基线位置

            x1 = 1.0;
            y1 = 0;
        }
        else
        {
            // 有旋转角度时的处理
            x2 = x0;
            y2 = y0;

            // 水平对齐调整
            if (hAlign == 1) // 中
                x2 = x0 - x2back / 2.0;
            else if (hAlign == 2) // 右
                x2 = x0 - x2back;

            // 垂直对齐调整
            if (vAlign == 0) // 上对齐
                y2 = y0 + FHeight;
            else if (vAlign == 1) // 中对齐
                y2 = y0 + FHeight / 2.0;
            // vAlign == 2 (下对齐) y2 = y0，不需要调整

            CalculateRoundCoord(x0, y0, x2, y2, mAngle);
            x0 = x2;
            y0 = y2;
            x1 = 1.0;
            y1 = 0;
        }
    }
    else
    {
        // 默认处理（attachmentPoint无效时）
        y0 = y0 + FHeight;
        x1 = x1 - x0;
        y1 = y1 - y0;
    }
    x2 = y2 = 0.0;
    x3 = x0;
    y3 = y0;
    //========================================
    for (i = 0; i < strlengh; i++)
    {
        temp = mFontStr[i];
        if (temp == '\\')
        {
            if (mFontStr[i + 1] == '{' || mFontStr[i + 1] == '}' || mFontStr[i + 1] == '\\')
                continue;
        }
        if (temp == ' ' && mFontStr[i + 1] == '&')
            continue;

        if ((unsigned short)temp > 0xa0)   //如果汉字形
        {
            strcpy(SignFont, mFontStr.substr(i, 2).c_str());
            i++;
            k1++;
            //根据排列方式重新定义基准坐标
            if (i > 0)
            {
                x4 = x2;
                y4 = 0;
                CalculateRoundCoord(0, 0, x4, y4, mAngle);
                x0 += x4;
                y0 += y4;
            }

            if (sqrt((x0 - x3) * (x0 - x3) + (y0 - y3) * (y0 - y3)) + FHeight / 1.66667 > TextsRect)
            {
                x4 = x3;
                y4 = y3 - FHeight * 1.66667;
                CalculateRoundCoord(x3, y3, x4, y4, mAngle);
                x3 = x0 = x4;
                y3 = y0 = y4;
            }

            ItemNumber = GetShxDefineData(SignFont);  //取出字的形定义数据
            if (ItemNumber < 0) continue;
            switch (mFontType)
            {
            case 0:  //0--国标
                GetGbcbigFontLines(x0, y0, FHeight, FWidth, mAngle, ItemNumber, mShxDefineData);	  //工程汉字字符转化为图形坐标
                x2 = FHeight * FWidth - FHeight * 0.27095;
                break;
            case 1:  //1--空心体
                GetKhzFontLines(x0, y0, FHeight, FWidth, mAngle, ItemNumber, mShxDefineData);      //空心汉字转化为图形坐标
                x2 = FHeight * FWidth + FHeight * 0.015605;
                break;
            case 2: //2--空心黑体
                GetHtFontLines(x0, y0, FHeight, FWidth, mAngle, ItemNumber, mShxDefineData);       //黑体汉字转化为图形坐标
                x2 = FHeight * FWidth + FHeight * 0.012467;
                break;
            case 3: //3--仿宋
                GetFsFontLines(x0, y0, FHeight, FWidth, mAngle, ItemNumber, mShxDefineData);	  //仿宋体汉字转化为图形坐标
                x2 = FHeight * FWidth;  //+FHeight*0.012467;
                break;
            case 4: //4--HZTXT
                GetHztxtFontLines(x0, y0, FHeight, FWidth, mAngle, ItemNumber, mShxDefineData);    //文本型汉字转化为图形坐标
                x2 = FHeight * FWidth + FHeight * 0.13335;
                break;
            default:
                break;
            }
        }
        else if (temp == '\\' && mFontStr[i + 1] == 'P')
        {
            i++;

            x4 = x3;
            y4 = y3 - FHeight * 1.66667;
            CalculateRoundCoord(x3, y3, x4, y4, mAngle);
            x3 = x0 = x4;
            y3 = y0 = y4;
            x2 = 0;
        }
        else       //是如果普通形
        {
            k++;
            //根据排列方式重新定义基准坐标
            if (temp >= 0x21 && temp <= 0x2f) x2 -= 0.0075 * FHeight * FWidth;
            else if (temp >= 0x3a && temp <= 0x3f) x2 -= 0.0075 * FHeight * FWidth;

            if (i > 0)
            {
                x4 = x2;
                y4 = 0;
                CalculateRoundCoord(0, 0, x4, y4, mAngle);
                x0 += x4;
                y0 += y4;
            }
            /*
            if(sqrt((x0-x3)*(x0-x3)+(y0-y3)*(y0-y3))+FHeight/1.66667>TextsRect)
            {
              x4=x3;
              y4=y3-FHeight*1.66667;
              CalculateRoundCoord(x3,y3,x4,y4,mAngle);
              x3=x0=x4;
              y3=y0=y4;
            }
            */
            strcpy(SignFont, mFontStr.substr(i, 1).c_str());
            ItemNumber = FindExtendedStandardFont(SignFont);  //取出形定义
            if (ItemNumber < 0)
            {
                x2 = FHeight * FWidth + FHeight * 0.00785;
                continue;
            }

            GetTxtFontLines(x0, y0, x1, y1, FHeight, FWidth, mAngle, ItemNumber, mShxDefineData);         //西文字体转化为图形坐标
            if (mFontType == 0)
            {
                x2 = FHeight * FWidth + FHeight * 0.00785;
            }
            else if (mFontType == 1)
            {
                x2 = FHeight * FWidth + FHeight * 0.00785;
            }
            else if (mFontType == 2)
            {
                x2 = FHeight * FWidth + FHeight * 0.00785;
            }
            else if (mFontType == 3)
            {
                x2 = FHeight * FWidth;
            }
            else if (mFontType == 4)
            {
                x2 = FHeight * FWidth + FHeight * 0.00785;
            }

            if (temp == 'i') x2 -= 0.6668 * FHeight * FWidth;
            else if (temp == 'I' || temp == '1') x2 -= 0.3334 * FHeight * FWidth;
            else if (temp == 'W') x2 += 0.3353 * FHeight * FWidth;
            else if (temp == 'V') x2 += 0.3325 * FHeight * FWidth;
            else if (temp == 'j' || temp == '0') x2 -= 0.1668 * FHeight * FWidth;
            else if (temp == 'l') x2 -= 0.5005 * FHeight * FWidth;
            else if (temp == 'b') x2 -= 0.0045 * FHeight * FWidth;
            else if (temp == '|') x2 -= 0.6745 * FHeight * FWidth;

            if (temp >= 0x21 && temp <= 0x2f) x2 -= 0.5008 * FHeight * FWidth;
            else if (temp >= 0x3a && temp <= 0x3f) x2 -= 0.5008 * FHeight * FWidth;

            if (temp == 0x2e || temp == 0x3a) x2 -= 0.1663 * FHeight * FWidth;
            else if (temp == '"') x2 += 0.1608 * FHeight * FWidth;
            else if (temp == '?' || temp == '<' || temp == '>') x2 += 0.3328 * FHeight * FWidth;
            else if (temp == '+') x2 += 0.5048 * FHeight * FWidth;
            else if (temp == '-') x2 += 0.4988 * FHeight * FWidth;
            else if (temp == '!') x2 -= 0.1736 * FHeight * FWidth;
            else if (temp == 0x60) x2 -= 0.5076 * FHeight * FWidth;
            else if (temp == '~') x2 -= 0.0084 * FHeight * FWidth;
            else if (temp == '$') x2 += 0.4980 * FHeight * FWidth;
            else if (temp == '%') x2 += 0.4948 * FHeight * FWidth;
            else if (temp == '#') x2 += 0.5002 * FHeight * FWidth;
            else if (temp == '&') x2 += 0.5028 * FHeight * FWidth;
            else if (temp == '*') x2 += 0.4916 * FHeight * FWidth;
            else if (temp == '{' || temp == '}') x2 -= 0.3412 * FHeight * FWidth;
            else if (temp == '[' || temp == ']') x2 -= 0.3412 * FHeight * FWidth;
        }
    }
    if (mPlsList.size() <= 0) return nullptr;
    dxf_TextPLine* mTextPLine = new dxf_TextPLine;

    mTextPLine->nColor = mMtext.nColor;
    mTextPLine->PlineCount = mPlsList.size();
    mTextPLine->m_dxf_PLine = new dxf_PLine[mPlsList.size()];
    int nk = 0;

    dxf_PLine* mPline;
    for (int h = 0; h < mPlsList.size(); h++)
    {
        mPline = mPlsList[h];//GetAt
        nk = mPline->count;
        mTextPLine->m_dxf_PLine[h].count = 0;
        mTextPLine->m_dxf_PLine[h].AddPoint(nk, mPline->dp);
    }
    mPlsList.pop_back();
    return mTextPLine;
}
//=================================================================
dxf_TextPLine* CShxRead::GetShxGraT(dxf_Text mText, int mFontType)
{
    double x0;					//字体插入点的X坐标
    double y0;					//字体插入点的Y坐标
    double x1;					//字体对齐点的X坐标
    double y1;					//字体对齐点的Y坐标
    double FHeight;				//字体高度
    double FWidth;				//字宽与高度比例
    std::string mFontStr;			//字体的ASCII 码
    //double LTscale;			//字体参考矩形宽度

    double    mAngle;	        //50 旋转角度
    std::string   TextStyle;		//[20];     //7--字体样式（字型名）
    int TextsHorizontal;		//71 水平对齐方式
    int TextsdDirection;		//72 绘制方向
    //=====================================================================
    double mAngBase = mANGBASE;

    x0 = mText.dp.px;							//字体插入点的X坐标
    y0 = mText.dp.py;							//字体插入点的Y坐标
    x1 = mText.mp.px;							//字体对齐点的X坐标
    y1 = mText.mp.py;							//字体对齐点的Y坐标
    FHeight = mText.dTextHeight;					//字体高度
    FWidth = mText.dTextWidth;					//字宽与高度比例
    mFontStr = mText.szText;						//字体的ASCII 码
    //LTscale=1.0;               			    //绘制比例
    mAngle = mText.dRoundAngle;				        //50 旋转角度
    TextsHorizontal = mText.nTextsHorizontal;	//71 水平对齐方式
    TextsdDirection = 0.0;  //mText.TextsdDirection;    //72 绘制方向

    double x2 = 0, y2 = 0;
    double x3, y3;

    //如果角度单位为度，则计算时化为弧度
    //0 = 十进制度数；1 = 度/分/秒；2 = 百分度；3 = 弧度

    if (mAUNITS == 0)
    {
        mAngle = mAngle * pi / 180.000000;
        mAngBase = mAngBase * pi / 180.000000;
    }
    else if (mAUNITS == 1)
    {
        mAngle = DegreeToRadian(DFMToDegree(mAngle));
        mAngBase = DegreeToRadian(DFMToDegree(mAngBase));
    }
    else if (mAUNITS == 2)
    {
        mAngle = mAngle * pi / 180.000000;
        mAngBase = mAngBase * pi / 180.000000;
    }
    mAngle = mAngle - mAngBase;
    if (mANGDIR == 1) mAngle = -1.0 * mAngle;
    //=====================================================================

    int strlengh;
    int i = 0, k = 0, k1 = 0;
    int ItemNumber = 0;
    CHAR SignFont[20];
    char temp;

    strlengh = mFontStr.size();
    if (mFontStr[0] == '{')
    {
        mFontStr = mFontStr.substr(5, strlengh - 6);
    }

    strlengh = mFontStr.size();

    if (TextsHorizontal < 4)
    {
        y0 = y0 + FHeight;
        x1 = x1 - x0;
        y1 = y1 - y0;
        //左
    }
    else if (TextsHorizontal == 4)  //中央
    {
        if (mAngle == 0)
        {
            y0 = y0 + FHeight;
            x1 = 1.0;
            y1 = 0;
        }
        else
        {
            x2 = x0;
            y2 = y0 + FHeight;
            CalculateRoundCoord(x0, y0, x2, y2, mAngle);
            x0 = x2;
            y0 = y2;
            x1 = 1.0;
            y1 = 0;
        }
    }
    else if (TextsHorizontal == 5)
    {
        x1 = x1 - x0;
        y1 = y1 - y0;  //调整
    }
    else
    {
        x1 = x1 - x0;
        y1 = y1 - y0;
    }

    x2 = y2 = 0.0;
    for (i = 0; i < strlengh; i++)
    {
        temp = mFontStr[i];
        if (temp == '\\')
        {
            if (mFontStr[i + 1] == '{' || mFontStr[i + 1] == '}' || mFontStr[i + 1] == '\\')
                continue;
        }
        if (temp == ' ' && mFontStr[i + 1] == '&')
            continue;
        if ((unsigned short)temp > 0xa0)   //如果汉字形
        {
            strcpy(SignFont, mFontStr.substr(i, 2).c_str());
            i++;
            k1++;
            //根据排列方式重新定义基准坐标

            if (i > 0)
            {
                x3 = x2;
                y3 = 0;
                CalculateRoundCoord(0, 0, x3, y3, mAngle);
                x0 += x3;
                y0 += y3;
            }

            ItemNumber = GetShxDefineData(SignFont);  //取出字的形定义数据
            if (ItemNumber < 0) continue;
            switch (mFontType)
            {
            case 0:  //0--国标
                GetGbcbigFontLines(x0, y0, FHeight, FWidth, mAngle, ItemNumber, mShxDefineData);	  //工程汉字字符转化为图形坐标
                x2 = FHeight * FWidth - FHeight * 0.27095;
                break;
            case 1:  //1--空心体
                GetKhzFontLines(x0, y0, FHeight, FWidth, mAngle, ItemNumber, mShxDefineData);      //空心汉字转化为图形坐标
                x2 = FHeight * FWidth + FHeight * 0.015605;
                break;
            case 2: //2--空心黑体
                GetHtFontLines(x0, y0, FHeight, FWidth, mAngle, ItemNumber, mShxDefineData);       //黑体汉字转化为图形坐标
                x2 = FHeight * FWidth + FHeight * 0.012467;
                break;
            case 3: //3--仿宋
                GetFsFontLines(x0, y0, FHeight, FWidth, mAngle, ItemNumber, mShxDefineData);	  //仿宋体汉字转化为图形坐标
                x2 = FHeight * FWidth;  //+FHeight*0.012467;
                break;
            case 4: //4--HZTXT
                GetHztxtFontLines(x0, y0, FHeight, FWidth, mAngle, ItemNumber, mShxDefineData);    //文本型汉字转化为图形坐标
                x2 = FHeight * FWidth + FHeight * 0.13335;
                break;
            default:
                break;
            }
        }
        else       //是如果普通形
        {
            k++;
            //根据排列方式重新定义基准坐标
            //if(TextsHorizontal==1)

            if (temp >= 0x21 && temp <= 0x2f) x2 -= 0.0075 * FHeight * FWidth;
            else if (temp >= 0x3a && temp <= 0x3f) x2 -= 0.0075 * FHeight * FWidth;

            if (i > 0)
            {
                x3 = x2;
                y3 = 0;
                CalculateRoundCoord(0, 0, x3, y3, mAngle);
                x0 += x3;
                y0 += y3;

                //x0 +=(x1/fabs(x1)*x2*cos(a1));  //左
                //if(y1!=0) y0 +=(y1/fabs(y1)*x2*sin(a1));
            }

            strcpy(SignFont, mFontStr.substr(i, 1).c_str());
            ItemNumber = FindExtendedStandardFont(SignFont);  //取出形定义
            if (ItemNumber < 0)
            {
                x2 = FHeight * FWidth + FHeight * 0.00785;
                continue;
            }
            GetTxtFontLines(x0, y0, x1, y1, FHeight, FWidth, mAngle, ItemNumber, mShxDefineData);         //西文字体转化为图形坐标
            //x2=FHeight*FWidth+FHeight*0.00785;
            if (mFontType == 0)
            {
                x2 = FHeight * FWidth + FHeight * 0.00785;
            }
            else if (mFontType == 1)
            {
                x2 = FHeight * FWidth + FHeight * 0.00785;
            }
            else if (mFontType == 2)
            {
                x2 = FHeight * FWidth + FHeight * 0.00785;
            }
            else if (mFontType == 3)
            {
                x2 = FHeight * FWidth;
            }
            else if (mFontType == 4)
            {
                x2 = FHeight * FWidth + FHeight * 0.00785;
            }

            if (temp == 'i') x2 -= 0.6668 * FHeight * FWidth;
            else if (temp == 'I' || temp == '1') x2 -= 0.3334 * FHeight * FWidth;
            else if (temp == 'W') x2 += 0.3353 * FHeight * FWidth;
            else if (temp == 'V') x2 += 0.3325 * FHeight * FWidth;
            else if (temp == 'j' || temp == '0') x2 -= 0.1668 * FHeight * FWidth;
            else if (temp == 'l') x2 -= 0.5005 * FHeight * FWidth;
            else if (temp == 'b') x2 -= 0.0045 * FHeight * FWidth;
            else if (temp == '|') x2 -= 0.6745 * FHeight * FWidth;

            if (temp >= 0x21 && temp <= 0x2f) x2 -= 0.5008 * FHeight * FWidth;
            else if (temp >= 0x3a && temp <= 0x3f) x2 -= 0.5008 * FHeight * FWidth;

            if (temp == 0x2e || temp == 0x3a) x2 -= 0.1663 * FHeight * FWidth;
            else if (temp == '"') x2 += 0.1608 * FHeight * FWidth;
            else if (temp == '?' || temp == '<' || temp == '>') x2 += 0.3328 * FHeight * FWidth;
            else if (temp == '+') x2 += 0.5048 * FHeight * FWidth;
            else if (temp == '-') x2 += 0.4988 * FHeight * FWidth;
            else if (temp == '!') x2 -= 0.1736 * FHeight * FWidth;
            else if (temp == 0x60) x2 -= 0.5076 * FHeight * FWidth;
            else if (temp == '~') x2 -= 0.0084 * FHeight * FWidth;
            else if (temp == '$') x2 += 0.4980 * FHeight * FWidth;
            else if (temp == '%') x2 += 0.4948 * FHeight * FWidth;
            else if (temp == '#') x2 += 0.5002 * FHeight * FWidth;
            else if (temp == '&') x2 += 0.5028 * FHeight * FWidth;
            else if (temp == '*') x2 += 0.4916 * FHeight * FWidth;
            else if (temp == '{' || temp == '}') x2 -= 0.3412 * FHeight * FWidth;
            else if (temp == '[' || temp == ']') x2 -= 0.3412 * FHeight * FWidth;
        }
    }
    if (mPlsList.size() <= 0) return nullptr;
    dxf_TextPLine* mTextPLine = new dxf_TextPLine;

    mTextPLine->PlineCount = mPlsList.size();
    mTextPLine->m_dxf_PLine = new dxf_PLine[mPlsList.size()];
    int nk = 0;
    dxf_PLine* mPline;
    for (int h = 0; h < mPlsList.size(); h++)
    {
        mPline = mPlsList[h];//GetAt
        nk = mPline->count;
        mTextPLine->m_dxf_PLine[h].count = 0;
        mTextPLine->m_dxf_PLine[h].AddPoint(nk, mPline->dp);
    }
    mPlsList.pop_back();
    return mTextPLine;
}

//===========================================================
//<<功能及用途>>:取出字的形定义数据
//<<返回值>>:成功--返回读出的字节数   错误--返回错误号 -1
             //-2 找不到文件
             //-3 不是SHX文件
             //-4 不是大字体SHX文件
             //-5 未知

//<<参数说明>>:

//char BigFont[];             字体的形编号
//unsigned char *mFontData ;  字体的形定义数据

int CShxRead::GetShxDefineData(char BigFont[])
{
    int k = 0;
    std::list<std::string> stl;
    std::string Str;
    std::string mark = "AutoCAD-86";  // shapes 1.1\x0D\x0A\x1A";

    FILE* SHX;

    unsigned short nchars;
    unsigned short nrangers;
    unsigned short bn, en;
    unsigned short shape_number;
    unsigned short name_bytes;
    unsigned short def_bytes;
    unsigned long data_pointer;
    unsigned long hash_pointer;
    unsigned short number;
    unsigned short shapes = 0;
    unsigned char DATA[4096];
    unsigned short i, j;
    unsigned long iBigFont = 0;
    //==================================
     //strupr(shx_file_name);
    LPSTR dot = nullptr;
    //dot=strchr(shx_file_name,'.');
    dot = (char*)(shx_file_name, '.');
    //==============================================================
    unsigned long temp = 0, temp1;
    int kk = strlen(BigFont);
    for (k = 0; k < kk; k++)
    {
        temp <<= 8 * k;
        temp1 = (unsigned char)BigFont[k];
        temp |= temp1;
    }
    iBigFont = temp;
    if (dot != nullptr)
    {
        SHX = fopen(shx_file_name.c_str(), "r+b");
        if (!SHX)
        {
            //AfxMessageBox("SHX文件没有发现！");
            return -2;
        }
        fread(&DATA, 25, 1, SHX);
        if (strncmp((char*)DATA, mark.c_str(), 10))
        {
            //AfxMessageBox("非SHX文件或文件错误！");
            return -3;
        }
        fread(&i, 2, 1, SHX);
        if (i != 8)
        {
            //AfxMessageBox("非SHX大字体文件！");
            return -4;
        }
        fread(&nchars, 2, 1, SHX);
        fread(&nrangers, 2, 1, SHX);

        for (j = 0; j < nrangers; j++)
        {
            fread(&bn, 2, 1, SHX); fread(&en, 2, 1, SHX);
        }
        number = nchars;
        //=====================================         //提取字体形定义数据
        for (j = 0; j < nchars; j++)
        {
            fread(&shape_number, 2, 1, SHX);
            fread(&def_bytes, 2, 1, SHX);
            fread(&data_pointer, 4, 1, SHX);
            if (def_bytes > 0x2ff)
            {
                hash_pointer = ftell(SHX);
                fseek(SHX, hash_pointer, SEEK_SET);
                continue;
            }
            if (def_bytes > 0)
            {
                shapes++;
                hash_pointer = ftell(SHX);
                fseek(SHX, data_pointer, SEEK_SET);
                fread(&DATA, def_bytes, 1, SHX);
                name_bytes = strlen((char*)DATA) + 1;

                if (shape_number == iBigFont) //对照形文件中形编码取出形定义数据和字节数
                {
                    mShxDefineData = DATA;
                    fclose(SHX);
                    return def_bytes;
                }
                fseek(SHX, hash_pointer, SEEK_SET);
            }
            //	===============================================
        }
        fclose(SHX);
        return -1;
    }
    else return -5;
}
//=========================================================
//<<功能及用途>>:特殊线转化为弧线坐标(已知弧上两点和凸度)
//<<返回值>>:
///<参数说明>:
//double a0;弧起始点横坐标
//double b0;弧起始点纵坐标
//double a1;弧起终点横坐标
//double b1;弧起终点纵坐标
//double c1;弧的凸度
void CShxRead::LineToArc(double a0, double b0, double a1, double b1, double c1)
{
    double  x1, y1, x2, y2, x3, y3;  //圆上三点坐标
    double  x0, y0;            //圆心坐标、半径
    double  xs1, ys1, xs2, ys2;    //1-2、2-3的中点坐标
    double  A1, B1, C1, A2, B2, C2;  //
    double  AA, CC;
    double deg, r, D, beAng = 0, cosbeAng, sinbeAng, degd;
    double arc = 0;
    dxf_Point* ArcPoint;
    dxf_Point cendp;
    //dxf_Point *drawpoint;
    int  smpar = 17, i = 16, k;
    x1 = a0;
    y1 = b0;
    x2 = x1 + a1;
    y2 = y1 + b1;
    x3 = (x1 + a1 / 2 - (c1 * b1) / (2 * 127));
    y3 = (y1 + b1 / 2 + (c1 * a1) / (2 * 127));
    xs1 = (x1 + x2) / 2.00;     //计算连线中点
    ys1 = (y1 + y2) / 2.00;
    xs2 = (x2 + x3) / 2.00;
    ys2 = (y2 + y3) / 2.00;
    A1 = x2 - x1;          //计算1-2连线垂线的直线方程系数
    B1 = y2 - y1;
    C1 = ys1 * (y2 - y1) + xs1 * (x2 - x1);
    A2 = x3 - x2;          //计算2-3连线垂线的直线方程系数
    B2 = y3 - y2;
    C2 = ys2 * (y3 - y2) + xs2 * (x3 - x2);
    AA = A1 * B2 - A2 * B1;       //计算圆心坐标x0的求解系数
    CC = B2 * C1 - B1 * C2;
    x0 = CC / AA;
    CC = A2 * C1 - A1 * C2;   //计算圆心坐标y0的求解系数
    y0 = -CC / AA;
    arc = pi / 4.0;
    degd = (pi - 2 * arc) / 8.0;
    D = sqrt((b1 * b1)
        + (a1 * a1));
    //弧所在的圆的半径
    //	c1=-127;
    r = ((c1 * c1 + 127 * 127) * D) / (c1 * 2 * 2 * 127);
    cosbeAng = ((x1 - x0) / r);
    sinbeAng = ((y1 - y0) / r);
    if (sinbeAng == 0)
    {
        if (cosbeAng == -1)
        {
            beAng = pi;
        }
        else
        {
            beAng = 0;
        }
    }
    deg = beAng;
    cendp.px = x0;
    cendp.py = y0;
    ArcPoint = new dxf_Point[smpar];
    if (beAng == 0)
    {
        for (k = 0; k < 16; k++)
        {
            ArcPoint[k].px = cendp.px + r * cos(deg);
            ArcPoint[k].py = cendp.py + r * sin(deg);
            deg -= degd;
        }
    }
    else
    {
        for (k = 0; k < 16; k++)
        {
            ArcPoint[k].px = cendp.px + r * cos(deg);
            ArcPoint[k].py = cendp.py + r * sin(deg);
            deg -= degd;
        }
    }
    for (i = 0; i < 16; i++)
    {
        Arc[i].px = ArcPoint[i].px;
        Arc[i].py = ArcPoint[i].py;
    }
}
//===========================================================
//<<功能及用途>>:检索txt.shx文件取出西文字的形定义数据
//<<返回值>>:    形定义数据长度
//<<参数说明>>:

//char BigFont[];             字体的形编号
//unsigned char *mFontData ;  字体的形定义数据
int CShxRead::FindExtendedStandardFont(char BigFont[])
{
    int k = 0;
    std::list<std::string> stl;
    std::string Str;

    std::string mark = "AutoCAD-86";  // bigfont 1.0\x0D\x0A\x1A";

    FILE* SHX;

    unsigned short nchars;
    unsigned short shape_number;
    unsigned short def_bytes;
    unsigned char DATA[4096];
    unsigned char nrangers[256];
    unsigned short i, j;
    //=========================
    unsigned long iBigFont = 0;
    //==================================
    //strupr(txt_file_name);
    LPSTR dot = nullptr;
    //dot=strchr(txt_file_name,'.');
    dot = (char*)(shx_file_name, '.');

    //==============================================================

    iBigFont = (unsigned char)BigFont[0];
    //iBigFont=97;

    if (iBigFont < 256)
    {
        if (dot != nullptr)
        {
            SHX = fopen(txt_file_name.c_str(), "r+b");

            if (!SHX)
            {
                //AfxMessageBox("SHX文件没有发现！");
                return -2;
            }
            fread(DATA, 25, 1, SHX);

            if (strncmp((char*)DATA, mark.c_str(), 10))
            {
                //AfxMessageBox("非SHX文件或文件错误！");
                return -3;
            }
            fread(&i, 2, 1, SHX);

            if (i != 284)
            {
                //AfxMessageBox("非SHX大字体文件！");
                //return -4;
            }

            fread(&nchars, 2, 1, SHX);                        //读取形文件头
            fread(&nrangers, 48, 1, SHX);                   //读取形文件头

            //=====================================
            for (j = 0; j < 177; j++)		                     //确定检索范围提取字体形定义数据
            {
                fread(&shape_number, 2, 1, SHX);            //读取形编号
                fread(&def_bytes, 2, 1, SHX);               //读取形定义数据长度
                fread(&DATA, def_bytes, 1, SHX);
                if (shape_number == iBigFont)                 //对照形编号提取形定义数据
                {
                    mShxDefineData = DATA;              		//输出形定数据
                    k = (int)def_bytes;	                    //输出形定数据长度
                    break;
                }
                else {}
            }
            fclose(SHX);
        }
        else return -5;
    }
    return k;
}
//=========================================================
//==================================================================================
//解析西文字符
/*<参数说明>:
double a;     字体插入点的X坐标
double b;     字体插入点的Y坐标
double c,     字体对齐点的X坐标
double d,     字体对齐点的Y坐标
float w ,     字体宽度因子
float h,      字体高度
float scale   全局比例系数
int LNum,     描述字体形的数据字节的数目
unsigned char FData []  描述字体的形定义数据
*/
void CShxRead::GetTxtFontLines(double a, double b, double c, double d, double h, double w, double mAng, int LNum, unsigned char FData[])
{
    int n = 0;
    int k = 0;
    int f = 0;
    double L = 0;
    double g = 1.41421356;
    double angle = 0;
    double excx = 0, excy = 0;
    dxf_PLine* pls, Tpls;    //组成字体的折线
    double X = 0, Y = 0;
    dxf_Point Sp;              //组成字体的折线
    // s_Point Ap[16];         //字体中弧上坐标点
    ftl.x = 0;
    ftl.y = 0;

    //=================

    for (int i = 0; i < LNum;)         //解析形定义字节
    {
        switch (FData[i])         //解析形定义字节转换为坐标点，将坐标点组合成描述字的折线
        {
        case 0:

            X = a + h * d;                                //将字始终点数据转换为坐标
            Y = b - h * c;					 	                                                                        //...
            Sp.px = X;
            Sp.py = Y;                                 //将点坐标加入点结构
            // Tpls.AddPoint(Sp) ;
            i++;
            break;
        case 5:
        case 6:
        case 14:

            if (FData[i + 1] == 8)
            {
                i += 4;
            }
            else if (FData[i + 1] == 3)  //新改
            {
                i += 3;
            }
            else if (FData[i + 1] == 4)
            {
                i += 3;
                if (FData[i] > 15)
                {
                    L = ((char)FData[i] & 0xf0) >> 4;    //读取字模中的矢量方向长度值
                    k = ((char)FData[i] & 0x0f);		//读取字模中的矢量方向的方向值
                    angle = k * pi / 8;
                    excx = cos(angle);
                    excy = sin(angle);
                    //{
                    if (k == 8)                          //判断矢量方向
                    {
                        excx = -1;
                        excy = 0;
                    }
                    else if (k == 4)
                    {
                        excx = 0;
                        excy = 1;
                    }
                    else if (k == 12)
                    {
                        excx = 0;
                        excy = -1;
                    }
                    else if (k == 2 || k == 6 || k == 10 || k == 14)
                    {
                        L = g * L;
                    }
                    else if (k == 1 || k == 5 || k == 9 || k == 13)
                    {
                        excx = 1;
                        excy = 0.5; //处理特殊方向值
                        if (k > 4)
                        {
                            excx = 1 * cos((k - 1) * pi / 8) - 0.5 * sin((k - 1) * pi / 8);
                            excy = 1 * sin((k - 1) * pi / 8) + 0.5 * cos((k - 1) * pi / 8);
                        }
                    }
                    else if (k == 3 || k == 7 || k == 11 || k == 15)
                    {
                        excx = 0.5;
                        excy = 1;
                        if (k > 4)
                        {
                            excx = 0.5 * cos((k - 3) * pi / 8) - 1 * sin((k - 3) * pi / 8);
                            excy = 0.5 * sin((k - 3) * pi / 8) + 1 * cos((k - 3) * pi / 8);
                        }
                    }
                    //}
                    ftl.x += (double)(excx * L);                   // 解析矢量方向为坐标值
                    ftl.y += (double)(excy * L);
                    //X=(ftl.x*c-ftl.y*d)*w*h/6.0+a+h*d;    //将字模数据转换为坐标
                    //Y=(ftl.x*d+ftl.y*c)*h/6.0+b-h*c;	  //本字模为6*6点阵				 	                                                                        //...
                    X = ftl.x * w * h / 6.0;       //将字模数据转换为坐标
                    Y = ftl.y * h / 6.0 - h;
                    CalculateRoundCoord(0, 0, X, Y, mAng);
                    X += a;
                    Y += b;

                    Sp.px = X;
                    Sp.py = Y;                                 //将点坐标加入点结构
                    //Tpls.AddPoint(Sp) ;                     //将点存到线上
                    //n++;
                    i++;
                }
                f = ((double)FData[i] - 15);				   //判断并读取矢量方向
                for (f; f >= 0;)
                {
                    L = ((char)FData[i] & 0xf0) >> 4;
                    k = ((char)FData[i] & 0x0f);
                    angle = k * pi / 8;
                    excx = cos(angle);
                    excy = sin(angle);
                    {
                        if (k == 8)                          //判断矢量方向
                        {
                            excx = -1;
                            excy = 0;
                        }
                        else if (k == 4)
                        {
                            excx = 0;
                            excy = 1;
                        }
                        else if (k == 12)
                        {
                            excx = 0;
                            excy = -1;
                        }
                        else if (k == 2 || k == 6 || k == 10 || k == 14)
                        {
                            L = g * L;
                        }
                        else if (k == 1 || k == 5 || k == 9 || k == 13)
                        {
                            excx = 1;
                            excy = 0.5;
                            if (k > 4)
                            {
                                excx = 1 * cos((k - 1) * pi / 8) - 0.5 * sin((k - 1) * pi / 8);
                                excy = 1 * sin((k - 1) * pi / 8) + 0.5 * cos((k - 1) * pi / 8);
                            }
                        }
                        else if (k == 3 || k == 7 || k == 11 || k == 15)
                        {
                            excx = 0.5;
                            excy = 1;
                            if (k > 4)
                            {
                                excx = 0.5 * cos((k - 3) * pi / 8) - 1 * sin((k - 3) * pi / 8);
                                excy = 0.5 * sin((k - 3) * pi / 8) + 1 * cos((k - 3) * pi / 8);
                            }
                        }
                    }
                    ftl.x += (double)(excx * L);
                    ftl.y += (double)(excy * L);
                    X = ftl.x * w * h / 6.0;       //将字模数据转换为坐标
                    Y = ftl.y * h / 6.0 - h;
                    CalculateRoundCoord(0, 0, X, Y, mAng);
                    X += a;
                    Y += b;

                    Sp.px = X;
                    Sp.py = Y;                                 //将点坐标加入点结构
                    //Tpls.AddPoint(Sp) ;                     //将点存到线上
                    //n++;
                    i++;
                    f = ((double)FData[i] - 15);               //判断是否为矢量方向
                }
            }
            else if (FData[i + 1] > 15)
            {
                i++;
            }
            break;
        case 1:

            X = ftl.x * w * h / 6.0;       //将字模数据转换为坐标
            Y = ftl.y * h / 6.0 - h;
            CalculateRoundCoord(0, 0, X, Y, mAng);
            X += a;
            Y += b;

            Sp.px = X;
            Sp.py = Y;                                 //将点坐标加入点结构
            Tpls.AddPoint(Sp);
            if (FData[i + 1] == 8)
            {
                //X=(ftl.x*c-ftl.y*d)*w*h*scale/6+a+h*d;    //将字模数据转换为坐标
                //Y=(ftl.x*d+ftl.y*c)*h*scale/6+b-h*c;
                X = ftl.x * w * h / 6.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 6.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;
                Sp.py = Y;                                 //将点坐标加入点结构
                Tpls.AddPoint(Sp);

                ftl.x += (char)FData[i + 2];             //读取字模中的点值                                       //提取横坐标
                ftl.y += (char)FData[i + 3];                                                    //提取纵坐标
                //X=(ftl.x*c-ftl.y*d)*w*h/6.0+a+h*d;  //将字模数据转换为坐标
                //Y=(ftl.x*d+ftl.y*c)*h/6.0+b-h*c;
                X = ftl.x * w * h / 6.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 6.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;										 	                                                                        //...

                Sp.px = X;                                                                    //将点坐标加入点结构
                Sp.py = Y;                                                                    //...
                Tpls.AddPoint(Sp);        //将点存到线上                                                 //将点结构加入折线结构
                n++;
                i += 4;
            }
            else if (FData[i + 1] == 9)
            {
                i += 2;
                for (int m = 0; m < LNum; m++)
                {
                    if (FData[i] == 0 && FData[i + 1] == 0)
                    {
                        break;
                    }

                    ftl.x += (char)FData[i];             //读取字模中的点值                                       //提取横坐标
                    ftl.y += (char)FData[i + 1];                                                    //提取纵坐标
                    //X=(ftl.x*c-ftl.y*d)*w*h*scale/6+a+h*d;  //将字模数据转换为坐标
                    //Y=(ftl.x*d+ftl.y*c)*h*scale/6+b-h*c;
                    X = ftl.x * w * h / 6.0;       //将字模数据转换为坐标
                    Y = ftl.y * h / 6.0 - h;
                    CalculateRoundCoord(0, 0, X, Y, mAng);
                    X += a;
                    Y += b;

                    Sp.px = X;                                                                    //将点坐标加入点结构
                    Sp.py = Y;                                                                    //...
                    Tpls.AddPoint(Sp);
                    n++;
                    i += 2;
                }
            }
            else if (FData[i + 1] > 15)
            {
                L = ((char)FData[i + 1] & 0xf0) >> 4;    //读取字模中的矢量方向长度值
                k = ((char)FData[i + 1] & 0x0f);		//读取字模中的矢量方向的方向值
                angle = k * pi / 8;
                excx = cos(angle);
                excy = sin(angle);
                //{
                if (k == 8)                          //判断矢量方向
                {
                    excx = -1;
                    excy = 0;
                }
                else if (k == 4)
                {
                    excx = 0;
                    excy = 1;
                }
                else if (k == 12)
                {
                    excx = 0;
                    excy = -1;
                }
                else if (k == 2 || k == 6 || k == 10 || k == 14)
                {
                    L = g * L;
                }
                else if (k == 1 || k == 5 || k == 9 || k == 13)
                {
                    excx = 1;
                    excy = 0.5; //处理特殊方向值
                    if (k > 4)
                    {
                        excx = 1 * cos((k - 1) * pi / 8) - 0.5 * sin((k - 1) * pi / 8);
                        excy = 1 * sin((k - 1) * pi / 8) + 0.5 * cos((k - 1) * pi / 8);
                    }
                }
                else if (k == 3 || k == 7 || k == 11 || k == 15)
                {
                    excx = 0.5;
                    excy = 1;
                    if (k > 4)
                    {
                        excx = 0.5 * cos((k - 3) * pi / 8) - 1 * sin((k - 3) * pi / 8);
                        excy = 0.5 * sin((k - 3) * pi / 8) + 1 * cos((k - 3) * pi / 8);
                    }
                }
                //}
                //X=(ftl.x*c-ftl.y*d)*w*h/6.0+a+h*d;    //将字模数据转换为坐标
                //Y=(ftl.x*d+ftl.y*c)*h/6.0+b-h*c;					 	                                                                        //...
                X = ftl.x * w * h / 6.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 6.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;
                Sp.py = Y;                                 //将点坐标加入点结构
                Tpls.AddPoint(Sp);

                ftl.x += (double)(excx * L);                   // 解析矢量方向为坐标值
                ftl.y += (double)(excy * L);
                //X=(ftl.x*c-ftl.y*d)*w*h/6.0+a+h*d;    //将字模数据转换为坐标
                //Y=(ftl.x*d+ftl.y*c)*h/6.0+b-h*c;					 	                                                                        //...
                X = ftl.x * w * h / 6.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 6.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;
                Sp.py = Y;                                 //将点坐标加入点结构
                Tpls.AddPoint(Sp);                     //将点存到线上
                n++;
                i += 2;
            }
            f = ((double)FData[i] - 15);				   //判断并读取矢量方向
            for (f; f >= 0;)
            {
                L = ((char)FData[i] & 0xf0) >> 4;
                k = ((char)FData[i] & 0x0f);
                angle = k * pi / 8;
                excx = cos(angle);
                excy = sin(angle);
                //{
                if (k == 8)                          //判断矢量方向
                {
                    excx = -1;
                    excy = 0;
                }
                else if (k == 4)
                {
                    excx = 0;
                    excy = 1;
                }
                else if (k == 12)
                {
                    excx = 0;
                    excy = -1;
                }
                else if (k == 2 || k == 6 || k == 10 || k == 14)
                {
                    L = g * L;
                }
                else if (k == 1 || k == 5 || k == 9 || k == 13)
                {
                    excx = 1;
                    excy = 0.5;
                    if (k > 4)
                    {
                        excx = 1 * cos((k - 1) * pi / 8) - 0.5 * sin((k - 1) * pi / 8);
                        excy = 1 * sin((k - 1) * pi / 8) + 0.5 * cos((k - 1) * pi / 8);
                    }
                }
                else if (k == 3 || k == 7 || k == 11 || k == 15)
                {
                    excx = 0.5;
                    excy = 1;
                    if (k > 4)
                    {
                        excx = 0.5 * cos((k - 3) * pi / 8) - 1 * sin((k - 3) * pi / 8);
                        excy = 0.5 * sin((k - 3) * pi / 8) + 1 * cos((k - 3) * pi / 8);
                    }
                }
                //}
                ftl.x += (double)(excx * L);
                ftl.y += (double)(excy * L);
                //X=(ftl.x*c-ftl.y*d)*w*h/6.0+a+h*d;
                //Y=(ftl.x*d+ftl.y*c)*h/6.0+b-h*c;					 	                                                                        //...
                X = ftl.x * w * h / 6.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 6.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;                                                                    //将点坐标加入点结构
                Sp.py = Y;                                                                    //...
                Tpls.AddPoint(Sp);                                                         //将点结构加入折线结构
                n++;
                i++;
                f = ((double)FData[i] - 15);               //判断是否为矢量方向
            }
            break;
        case 2:
            if (n > 0)                                   //判断折线的终点
            {
                std::string str, str1;
                pls = new dxf_PLine();
                mPlsList.push_back(pls);                  //将折线结构加入链表
                pls->AddPoint(Tpls.count, Tpls.dp);
                Tpls.count = 0;
            }
            n = 0;                                     //判断折线的起点
            if (FData[i + 1] == 14)
            {
                if (FData[i + 2] == 8)
                {
                    i += 5;
                    f = ((double)FData[i] - 15);
                    for (f; f >= 0;)
                    {
                        L = ((char)FData[i] & 0xf0) >> 4;              //读取字模中的矢量方向长度值
                        k = ((char)FData[i] & 0x0f);
                        angle = k * pi / 8;
                        excx = cos(angle);
                        excy = sin(angle);
                        //{
                        if (k == 8)
                        {
                            excx = -1;
                            excy = 0;
                        }
                        else if (k == 4)
                        {
                            excx = 0;
                            excy = 1;
                        }
                        else if (k == 12)
                        {
                            excx = 0;
                            excy = -1;
                        }

                        else if (k == 2 || k == 6 || k == 10 || k == 14)
                        {
                            L = g * L;
                        }
                        else if (k == 1 || k == 5 || k == 9 || k == 13)
                        {
                            excx = 1;
                            excy = 0.5;
                            if (k > 4)
                            {
                                excx = 1 * cos((k - 1) * pi / 8) - 0.5 * sin((k - 1) * pi / 8);
                                excy = 1 * sin((k - 1) * pi / 8) + 0.5 * cos((k - 1) * pi / 8);
                            }
                        }
                        else if (k == 3 || k == 7 || k == 11 || k == 15)
                        {
                            excx = 0.5;
                            excy = 1;
                            if (k > 4)
                            {
                                excx = 0.5 * cos((k - 3) * pi / 8) - 1 * sin((k - 3) * pi / 8);
                                excy = 0.5 * sin((k - 3) * pi / 8) + 1 * cos((k - 3) * pi / 8);
                            }
                        }
                        //}

                        ftl.x += (double)(excx * L);
                        ftl.y += (double)(excy * L);
                        //X=(ftl.x*c-ftl.y*d)*w*h/6.0+a+h*d;
                        //Y=(ftl.x*d+ftl.y*c)*h/6.0+b-h*c;					 	                                                                        //...
                        X = ftl.x * w * h / 6.0;       //将字模数据转换为坐标
                        Y = ftl.y * h / 6.0 - h;
                        CalculateRoundCoord(0, 0, X, Y, mAng);
                        X += a;
                        Y += b;

                        Sp.px = X;                                                                    //将点坐标加入点结构
                        Sp.py = Y;                                                                    //...
                        //	Tpls.AddPoint(Sp) ;                                                         //将点结构加入折线结构
                        n++;
                        i++;
                        f = ((double)FData[i] - 15);
                    }
                }
                else if (FData[i + 2] == 3)
                {
                    i += 4;
                }
                else if (FData[i + 2] > 15)
                {
                    i += 3;
                    f = ((double)FData[i] - 15);
                    for (f; f >= 0;)
                    {
                        L = ((char)FData[i] & 0xf0) >> 4;              //读取字模中的矢量方向长度值
                        k = ((char)FData[i] & 0x0f);
                        angle = k * pi / 8;
                        excx = cos(angle);
                        excy = sin(angle);
                        //{
                        if (k == 8)
                        {
                            excx = -1;
                            excy = 0;
                        }
                        else if (k == 4)
                        {
                            excx = 0;
                            excy = 1;
                        }
                        else if (k == 12)
                        {
                            excx = 0;
                            excy = -1;
                        }

                        else if (k == 2 || k == 6 || k == 10 || k == 14)
                        {
                            L = g * L;
                        }
                        else if (k == 1 || k == 5 || k == 9 || k == 13)
                        {
                            excx = 1;
                            excy = 0.5;
                            if (k > 4)
                            {
                                excx = 1 * cos((k - 1) * pi / 8) - 0.5 * sin((k - 1) * pi / 8);
                                excy = 1 * sin((k - 1) * pi / 8) + 0.5 * cos((k - 1) * pi / 8);
                            }
                        }
                        else if (k == 3 || k == 7 || k == 11 || k == 15)
                        {
                            excx = 0.5;
                            excy = 1;
                            if (k > 4)
                            {
                                excx = 0.5 * cos((k - 3) * pi / 8) - 1 * sin((k - 3) * pi / 8);
                                excy = 0.5 * sin((k - 3) * pi / 8) + 1 * cos((k - 3) * pi / 8);
                            }
                        }
                        //}

                        ftl.x += (double)(excx * L);
                        ftl.y += (double)(excy * L);
                        //X=(ftl.x*c-ftl.y*d)*w*h/6.0+a+h*d;
                        //Y=(ftl.x*d+ftl.y*c)*h/6.0+b-h*c;
                        X = ftl.x * w * h / 6.0;       //将字模数据转换为坐标
                        Y = ftl.y * h / 6.0 - h;
                        CalculateRoundCoord(0, 0, X, Y, mAng);
                        X += a;
                        Y += b;

                        Sp.px = X;                                                                    //将点坐标加入点结构
                        Sp.py = Y;                                                                    //...
                        Tpls.AddPoint(Sp);                                                         //将点结构加入折线结构
                        n++;
                        i++;
                        f = ((double)FData[i] - 15);
                    }
                }
            }

            else
            {
                if (FData[i + 1] > 15)
                {
                    L = ((char)FData[i + 1] & 0xf0) >> 4;    //读取字模中的矢量方向长度值
                    k = ((char)FData[i + 1] & 0x0f);	   //读取字模中的矢量方向的方向值
                    angle = k * pi / 8;
                    excx = cos(angle);
                    excy = sin(angle);
                    {
                        if (k == 8)                       //判断矢量方向
                        {
                            excx = -1;
                            excy = 0;
                        }
                        else if (k == 4)
                        {
                            excx = 0;
                            excy = 1;
                        }
                        else if (k == 12)
                        {
                            excx = 0;
                            excy = -1;
                        }
                        else if (k == 2 || k == 6 || k == 10 || k == 14) { L = g * L; }    //处理特殊方向值
                        else if (k == 1 || k == 5 || k == 9 || k == 13)
                        {
                            excx = 1;
                            excy = 0.5;
                            if (k > 4)
                            {
                                excx = 1 * cos((k - 1) * pi / 8) - 0.5 * sin((k - 1) * pi / 8);
                                excy = 1 * sin((k - 1) * pi / 8) + 0.5 * cos((k - 1) * pi / 8);
                            }
                        }
                        else if (k == 3 || k == 7 || k == 11 || k == 15)
                        {
                            excx = 0.5;
                            excy = 1;
                            if (k > 4)
                            {
                                excx = 0.5 * cos((k - 3) * pi / 8) - 1 * sin((k - 3) * pi / 8);
                                excy = 0.5 * sin((k - 3) * pi / 8) + 1 * cos((k - 3) * pi / 8);
                            }
                        }
                    }
                    ftl.x += (double)(excx * L);                          // 解析矢量方向为坐标值
                    ftl.y += (double)(excy * L);
                    //X=(ftl.x*c-ftl.y*d)*w*h/6.0+a+h*d;                //将字模数据转换为坐标
                    //Y=(ftl.x*d+ftl.y*c)*h/6.0+b-h*c;

                    X = ftl.x * w * h / 6.0;       //将字模数据转换为坐标
                    Y = ftl.y * h / 6.0 - h;
                    CalculateRoundCoord(0, 0, X, Y, mAng);
                    X += a;
                    Y += b;

                    Sp.px = X;                                                         //将点坐标加入点结构
                    Sp.py = Y;                                                          //...
                    Tpls.AddPoint(Sp);                                //将点结构加入折线结构
                    n++;
                    i += 2;
                }
                f = ((double)FData[i] - 15);
                for (f; f >= 0;)
                {
                    L = ((char)FData[i] & 0xf0) >> 4;              //读取字模中的矢量方向长度值
                    k = ((char)FData[i] & 0x0f);
                    angle = k * pi / 8;
                    excx = cos(angle);
                    excy = sin(angle);
                    //{
                    if (k == 8)
                    {
                        excx = -1;
                        excy = 0;
                    }
                    else if (k == 4)
                    {
                        excx = 0;
                        excy = 1;
                    }
                    else if (k == 12)
                    {
                        excx = 0;
                        excy = -1;
                    }

                    else if (k == 2 || k == 6 || k == 10 || k == 14)
                    {
                        L = g * L;
                    }
                    else if (k == 1 || k == 5 || k == 9 || k == 13)
                    {
                        excx = 1;
                        excy = 0.5;
                        if (k > 4)
                        {
                            excx = 1 * cos((k - 1) * pi / 8) - 0.5 * sin((k - 1) * pi / 8);
                            excy = 1 * sin((k - 1) * pi / 8) + 0.5 * cos((k - 1) * pi / 8);
                        }
                    }
                    else if (k == 3 || k == 7 || k == 11 || k == 15)
                    {
                        excx = 0.5;
                        excy = 1;
                        if (k > 4)
                        {
                            excx = 0.5 * cos((k - 1) * pi / 8) - 1 * sin((k - 1) * pi / 8);
                            excy = 0.5 * sin((k - 1) * pi / 8) + 1 * cos((k - 1) * pi / 8);
                        }
                    }
                    //}

                    ftl.x += (double)(excx * L);
                    ftl.y += (double)(excy * L);
                    //X=(ftl.x*c-ftl.y*d)*w*h/6.0+a+h*d;
                    //Y=(ftl.x*d+ftl.y*c)*h/6.0+b-h*c;					 	                                                                        //...
                    X = ftl.x * w * h / 6.0;       //将字模数据转换为坐标
                    Y = ftl.y * h / 6.0 - h;
                    CalculateRoundCoord(0, 0, X, Y, mAng);
                    X += a;
                    Y += b;

                    Sp.px = X;                                                                    //将点坐标加入点结构
                    Sp.py = Y;                                                                    //...
                    Tpls.AddPoint(Sp);                                                         //将点结构加入折线结构
                    n++;
                    i++;
                    f = ((double)FData[i] - 15);
                }
            }
            break;
        case 3:
        case 4:
        case 7:
        case 8:
            ftl.x += (char)FData[i + 1];                       //读取字模中的点值
            ftl.y += (char)FData[i + 2];
            //X=(ftl.x*c-ftl.y*d)*w*h/6.0+a+h*d;           //将字模数据转换为坐标
            //Y=(ftl.x*d+ftl.y*c)*h/6.0+b-h*c;
            X = ftl.x * w * h / 6.0;       //将字模数据转换为坐标
            Y = ftl.y * h / 6.0 - h;
            CalculateRoundCoord(0, 0, X, Y, mAng);
            X += a;
            Y += b;

            Sp.px = X;
            Sp.py = Y;
            Tpls.AddPoint(Sp);                            //将点存到线上
            n++;
            i += 3;
            f = ((double)FData[i] - 15);
            for (f; f >= 0;)
            {
                L = ((char)FData[i] & 0xf0) >> 4;              //读取字模中的矢量方向长度值
                k = ((char)FData[i] & 0x0f);
                angle = k * pi / 8;
                excx = cos(angle);
                excy = sin(angle);
                //{
                if (k == 8)
                {
                    excx = -1;
                    excy = 0;
                }
                else if (k == 4)
                {
                    excx = 0;
                    excy = 1;
                }
                else if (k == 12)
                {
                    excx = 0;
                    excy = -1;
                }

                else if (k == 2 || k == 6 || k == 10 || k == 14)
                {
                    L = g * L;
                }
                else if (k == 1 || k == 5 || k == 9 || k == 13)
                {
                    excx = 1;
                    excy = 0.5;
                    if (k > 4)
                    {
                        excx = 1 * cos((k - 1) * pi / 8) - 0.5 * sin((k - 1) * pi / 8);
                        excy = 1 * sin((k - 1) * pi / 8) + 0.5 * cos((k - 1) * pi / 8);
                    }
                }
                else if (k == 3 || k == 7 || k == 11 || k == 15)
                {
                    excx = 0.5;
                    excy = 1;
                    if (k > 4)
                    {
                        excx = 0.5 * cos((k - 1) * pi / 8) - 1 * sin((k - 1) * pi / 8);
                        excy = 0.5 * sin((k - 1) * pi / 8) + 1 * cos((k - 1) * pi / 8);
                    }
                }
                //}

                ftl.x += (double)(excx * L);
                ftl.y += (double)(excy * L);
                //X=(ftl.x*c-ftl.y*d)*w*h/6.0+a+h*d;
                //Y=(ftl.x*d+ftl.y*c)*h/6.0+b-h*c;
                X = ftl.x * w * h / 6.0;       //将字模数据转换为坐标
                Y = ftl.y * h / 6.0 - h;
                CalculateRoundCoord(0, 0, X, Y, mAng);
                X += a;
                Y += b;

                Sp.px = X;                                                                    //将点坐标加入点结构
                Sp.py = Y;                                                                    //...
                Tpls.AddPoint(Sp);                                                         //将点结构加入折线结构
                n++;
                i++;
                f = ((double)FData[i] - 15);
            }
            break;

        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        default:
            i++;
            break;
        }
    }
}
//=============================================================================
 //<<功能及用途>>:特殊线转化为弧线坐标(已知弧的起点坐标，圆心坐标，半径，方向)
 //<<返回值>>:
 //<参数说明>:
//double cent0_x             弧的起点坐标
//double cent0_y
//double x_1                 圆心坐标
//double y_1
//int c1                      弧方向
//int r_0                     弧半径
void CShxRead::LineToArc(double x_1, double y_1, double cent0_x, double cent0_y, int c1, int r_0)
{
    double  x1, y1;
    double deg, r, beAng = 0, cosbeAng, sinbeAng, degd;
    //double pi =3.1415926;
    s_Point* ArcPoint;
    s_Point cendp;
    int  smpar = 17, i = 16, k;
    int c_0 = 1;
    //=============================
    if (c1 == 127)      //是否设置方向
    {
        c_0 = -1;
    }
    x1 = x_1;
    y1 = y_1;
    cendp.px = cent0_x;
    cendp.py = cent0_y;
    r = r_0;
    cosbeAng = ((x1 - cendp.px) / r);
    sinbeAng = ((y1 - cendp.py) / r);
    degd = pi / 8;
    //=================================
    if (sinbeAng == 0)
    {
        if (cosbeAng == -1)
        {
            beAng = pi;
        }
        else
        {
            beAng = 0;
        }
    }
    deg = beAng;

    ArcPoint = new s_Point[smpar];
    if (beAng == 0)
    {
        for (k = 0; k <= 16; k++)
        {
            ArcPoint[k].px = cendp.px + r * cos(deg);
            ArcPoint[k].py = cendp.py + r * sin(deg);
            deg -= degd;
        }
    }
    else
    {
        for (k = 0; k <= 16; k++)
        {
            ArcPoint[k].px = cendp.px + r * cos(deg);
            ArcPoint[k].py = cendp.py + r * sin(deg) * c_0;
            deg -= degd;
        }
    }
    //=====================================================
    for (i = 0; i <= 16; i++)
    {
        Arc[i].px = ArcPoint[i].px;
        Arc[i].py = ArcPoint[i].py;
    }
}

//======================================================================
void CShxRead::LineToArc(double a0, double b0, double a1, double b1, double c1, int& be, int en)
{
    int		k = 0;
    double	r, beAng = 0, enAng = 0;
    double	degd;
    dxf_Point cendp;
    //dxf_shx_Arc a_rc;
    double eps = 1.0E-3;
    //分圆的个数
    degd = 0.0625 * pi;
    //圆或半圆
    r = sqrt((b0 - b1) * (b0 - b1) + (a0 - a1) * (a0 - a1)) * 0.5;
    cendp.px = (a0 + a1) * 0.5;
    cendp.py = (b0 + b1) * 0.5;
    if (c1 == 127)
    {
        beAng = 4 * be * degd;
        enAng = 4 * (be - en) * degd;
        for (k = 0; k <= 32; k++)
        {
            Arc[k].px = cendp.px + r * cos(beAng);
            Arc[k].py = cendp.py + r * sin(beAng);
            if ((enAng - beAng) * (enAng - beAng) < eps)
                break;
            beAng -= degd;
        }
    }
    else if (c1 == -127)
    {
        beAng = 4 * be * degd;
        enAng = 4 * (be + en) * degd;
        for (k = 0; k <= 32; k++)
        {
            Arc[k].px = cendp.px + r * cos(beAng);
            Arc[k].py = cendp.py + r * sin(beAng);
            if ((enAng - beAng) * (enAng - beAng) < eps)
                break;
            beAng += degd;
        }
    }
    be = k;
}
//======================================================================