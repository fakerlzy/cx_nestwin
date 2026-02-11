#ifndef COMMONHEADER_H
#define COMMONHEADER_H

#include <QPen>
#include <QBrush>
#include <QTransform>
#include <QPoint>
#include <QDebug>
#include <QList>
#include <QVector>
#include <QMutex>
#include "CadMath.h"
#include "ColorInit.h"

#include "BaseStruct_global.h"

//CAD模块工作状态标志
#define VIEWTYPE_SEL            0			//选择模式
#define VIEWTYPE_DRAW           1			//绘图模式
#define VIEWTYPE_VIEW           2			//拖动画布模式
#define VIEWTYPE_PTEDIT         3			//节点编辑
#define VIEWTYPE_VISION         4           //视觉模板操作模式
#define VIEWTYPE_ORDER          5			//手动排序
#define VIEWTYPE_DRAWCUTIN      6			//手动引线
#define VIEWTYPE_MODIFYCUTIN	7           //修改引线

#define VIEWTYPE_DRAW_POLYLINE  0
#define VIEWTYPE_DRAW_SPLINE    1
#define VIEWTYPE_DRAW_RECT      2
#define VIEWTYPE_DRAW_SQUARE    3
#define VIEWTYPE_DRAW_ELLIPSE   4
#define VIEWTYPE_DRAW_CIRCLE    5
#define VIEWTYPE_DRAW_ARC       6
#define VIEWTYPE_DRAW_POINT     7
#define VIEWTYPE_DRAW_LINE      8

#define UNIT    10000    //表示单位为0.1um
#define RUNIT   0.0001	//从逻辑单位转MM单位

struct CadPaintPara  //主要记录一些全局的参数变量
{
    CadPaintPara(QString id) {}

    // 单例模式
    static CadPaintPara* get_instance() { return m_instance; }

    // 全局绘制参数
    QPen          m_pen;                 //绘笔，所有输入通过此笔绘制
    QBrush        m_brush;               //画刷
    QTransform    m_transform;           //记录基板的移动矩阵
    double        m_scale;               //记录基板的缩放率
    QPoint        m_prevPoint;          //记录鼠标按下的上一个点
    int           m_nDrawIndex;      //记录当前绘制图形的序号，根据QList索引赋值给CDraw类
    int           m_mirror = 0;            //镜像类型，决定原点位置 0：左上角； 1：右上角； 2：右下角； 3：左下角

    //幅面
    double        machine_width_mm = 800;    //毫米为单位的幅面
    double        machine_height_mm = 600;
    int           machine_width_um = 800000;    //微米为单位的幅面
    int           machine_height_um = 600000;
    int           machine_width_dev = 0;
    int           machine_height_dev = 0;//设备坐标

    int           m_nCreatBmp = 0;
    int           m_nLineWidth = 1;
    void WriteDataFile(QDataStream& dFile) {
        dFile << m_pen << m_brush << m_transform << m_scale << m_prevPoint << m_nDrawIndex << m_mirror;
    }
    void ReadDataFile(QDataStream& dFile) {
        dFile >> m_pen >> m_brush >> m_transform >> m_scale >> m_prevPoint >> m_nDrawIndex >> m_mirror;
    }
private:
    CadPaintPara();
    static CadPaintPara* m_instance;
};






#endif // COMMONHEADER_H
