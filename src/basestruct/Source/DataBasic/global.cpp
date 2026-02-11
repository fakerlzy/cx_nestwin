#include "./DataBasic/global.h"

CadColor g_CadColor;
PartsLibrary g_PartsLibrary;
BoardLibrary g_BoardLibrary;
NestResult g_NestResult;
TemplateLibrary g_TemplateLibrary;
ImageProviderNest* g_pImageNest = new ImageProviderNest();;
ImageProviderTemplate* g_pImageVision = new ImageProviderTemplate();
ImageProviderThumbnali* g_pImageThumbnali = new ImageProviderThumbnali();

unsigned int g_nWriteVersion = DATA_VERSION;//数据结构发生变化时，为了避免读取旧的二进制文件出现内存冲突，每变化一次数据结构此变量值递增
unsigned int g_nReadVersion = DATA_VERSION;//数据结构发生变化时，为了避免读取旧的二进制文件出现内存冲突，每变化一次数据结构此变量值递增

unsigned char g_sShowStart = 0;              //显示起点
unsigned char g_sShowCurvePath = 0;          //显示方向
unsigned char g_sShowRect = 0;				//是否显示外框
unsigned char g_sShowNoClose = 0;			//是否红色显示不闭合图形
unsigned char g_sShowNode = 0;				//显示节点
unsigned char g_sShowNum = 0;
unsigned char g_sShowCurveNum = 0;       //按图形显示序号
unsigned char g_sShowPieceNum = 0;       //显示零件、群组内部序号

unsigned char g_sShowPiece = 0;  //显示裁片外观
unsigned char g_sShowEquidisPoint = 0;//显示喷胶点
unsigned char g_bEnableEditPoint = 0;//启用节点编辑

unsigned int g_nCurveNumIndex = 0;       //按图形显示序号
unsigned int g_nPieceNumIndex = 0;       //显示零件、群组内部序号

unsigned int g_nCurveNumIndex_sort = 0;       //手动排序时显示按图形显示序号
unsigned int g_nPieceNumIndex_sort = 0;       //手动排序时显示零件、群组内部序号

unsigned char g_bKeyboardCtrl = 0;        //记录键盘Ctrl是否按下 0.抬起 1.按下
unsigned char g_bKeyboardShift = 0;        //记录键盘Shift是否按下

int g_nCurRunGluePointIndex = 0;//当前已经运行完成的节点编号
int g_nCalCompareIndex = 0;//绘制节点图形时对次变量进行递增，该节点所在的值小于g_nCurRunGluePointIndex则把节点变成实心
QList<int> g_CurRunLayerList;

double g_dScale = 0.0000021;//记录不显示序号的缩放值
int    g_nOrigin = 0;//0.左上 1.右上 2.右下 3.左下
double g_dSmallSize = 25;//小图尺寸,单位毫米

QColor g_clrCompensation = QColor(230, 230, 230);//补偿颜色
QColor g_clrLeaderLine = QColor(230, 230, 230);//引线颜色
QColor g_clrOvercut = QColor(200, 200, 200);//过切颜色
QColor g_clrGapcut = QColor(0, 0, 0, 0);//缺口颜色
QColor g_clrUnCloseBorder = QColor(255, 0, 0);//未闭合加亮显示
QColor g_clrStartPoint = QColor(255, 255, 255);//起点加亮显示
QColor g_clrRingCut = QColor(128, 128, 128);//环切线
QColor g_clrFastMove = QColor(255, 255, 0);//空移线
QColor g_clrFlycutOff = QColor(255, 255, 0);//飞切关光线
QColor g_clrMicro = QColor(0, 0, 0);//微连线
QColor g_clrTemporary = QColor(255, 0, 255);//临时线颜色
QColor g_clrMeasureDist = QColor(255, 255, 255);//测量直线
QColor g_clrMeasureCurve = QColor(255, 255, 255);//测量曲线
QColor g_clrCadBk = QColor(0, 0, 0);//CAD背景色
QColor g_clrCadBkFram = QColor(0, 0, 0);//CAD背景色
QColor g_clrCadGrid = QColor(230, 230, 230);//网格线颜色
QColor g_clrRulerBk = QColor(0, 0, 0);//刻度尺背景颜色
QColor g_clrRulerBkFram = QColor(0, 0, 0);//刻度尺背景颜色
QColor g_clrRulerText = QColor(255, 255, 255);//刻度尺字体颜色
QColor g_clrFinishProcess = QColor(255, 255, 0);//完成加工曲线颜色
QColor g_clrSimulateProcess = QColor(200, 200, 0);//模拟加工过程曲线颜色
QColor g_clrGridCatch = QColor(255, 255, 255);//网格节点颜色
QColor g_clrDrawCatch = QColor(255, 255, 255);//图形节点颜色
QColor g_clrAxisLine = QColor(255, 255, 255);//极轴提示线颜色
QColor g_clrCadInfo = QColor(255, 255, 255);//cad页面提示信息字体颜色
QColor g_clrCadWorkFrame = QColor(255, 255, 255);//cad幅面外框颜色

//Element坐标转MotionData
//或者单独生成用于加工过程中高亮显示
int g_nMotionLineIndex = 0;//生成Motion数据时，给DataStruct的Element数据进行赋值
unsigned char g_cDataSourceType = 0;//0.坐标数据从每个Element原始数据获取 1.坐标数据从等间距点获取

//模拟功能
int g_nCurPointIndex = 0;//计时器更新当前高亮显示的索引值
int g_nAppendPointIndex = 0;//喷焦点每增加一个节点，此处数值会递加1
int g_nSimulateState = 0;//0.停止模拟  1.正在模拟
QList<MPoint> g_ptSimulate;//存放专用于模拟刷新轨迹光标的数据

//轨迹原数据，加工轨迹显示
unsigned int g_nPointCurrentIndex[2] = {0};//从控制器读取上来的当前段号
int g_nCurrentPos[2][10]={{0}};//从控制器读取上来的当前实时坐标，um单位
int g_nSystemProcessStd = 0;
unsigned char g_cOrigin = 0;//0.左上 1.右上 2.右下 3.左下

unsigned char g_cShowJumpPath = false;
unsigned char g_cEnableAvoidLine = 0;
unsigned char g_cAvoidLayer = 11;
QVector<unsigned char> g_cGcodeLineRunStdList[4];//用于标记G代码行当前运行状态 0.未使用 1.已下载 2.已跑完
int _nGcodeLineTotalNum = 0;

int g_nAlgorithmRuning = 0;//0.算法未运行  1.算法正在运行
