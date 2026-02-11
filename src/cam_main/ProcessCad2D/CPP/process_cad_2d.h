#ifndef PROCESSCAD2D_H
#define PROCESSCAD2D_H

#include "BaseModule.h"
#include "QmlShow/process_qmlcad_2d.h"
#include "DataSource/process_source_2d.h"
#include "DataOperate/process_operate_2d.h"
#include <QTime>

constexpr const int CAD_OP_ADD_LEAD = 1;
constexpr const int CAD_OP_SMOOTH = 2;
constexpr const int CAD_OP_MICRO_CONNECT = 3;
constexpr const int CAD_OP_REMOVE_DUPLICATED = 4;
constexpr const int CAD_OP_REMOVE_TINY = 5;
constexpr const int CAD_OP_COMBINE = 6;
constexpr const int CAD_OP_SIMPLYFY = 7;
constexpr const int CAD_OP_STRAGHTEN = 8;
constexpr const int CAD_OP_SORT = 9;
constexpr const int CAD_OP_FLY_CUT = 10;

class ProcessCad2D : public BaseModule
{
    Q_OBJECT
public:
    ProcessCad2D(QString name = "ProcessCad2D");
    ~ProcessCad2D();

    virtual void init() override;
    void handle_cmd(QString cmd) override;
    void craftexpress_cmd(QString cmd);
    void Qml_cmd(QString cmd);
    void ParamMge_cmd(QString cmd);
    void FileMgeCad2D_cmd(QString cmd);
    void NestCad2D_cmd(QString cmd);
    void VisionCad2D_cmd(QString cmd);
    /*********************** 对外数据接口 ***********************/
public:
    void init_qmlcad(ProcessQmlCad2d* qmlcad, QString name);    //对刚产生的QML CAD进行初始化
    void release_qmlcad(ProcessQmlCad2d* qmlcad, QString name); //刚刚CAD的界面被析构了
    void refresh_fill(QString strCurCadName, LayerInfo* tLayerInfo);

    void append_draw(QString strCurCadName, CDraw* pDraw);
    void input_clip_list(QString strCurCadName);
    void init_paint_para(DataSource* pSource);
    void import_file(QString strfile);
    void import_file_cover(QString strfile);
    void import_nest_file(QString strfile, QString strName);
    void import_vision_file(QString strfile, QString strName);
    void SetDefaultColor(int nType);

    void clearDiretory(QString strPath);
    void sendCommand(int32_t cmd, const QStringList& params);
    void createData();
    void createCutDataSlot(int EntyId, int elemId, int NodeId, int xpos, int ypos, bool bStart);
    void createCutDataWithCurveListSlot(const QList<Curve*>& curveList, int startElemId, int startNodeId, int xpos, int ypos, bool bStart);
    void deleteYztFilesWithIterator(const QString &directoryPath, bool recursive = true);

    void saveData();

    void auto_save_file();
    void auto_read_file();
    // 鼠标操作
    void mousePressEvent(QMouseEvent* event);
    void mouseDoubleClickEvent(QMouseEvent* event);
    void mouseMoveEvent(QMouseEvent* event);
    void mouseReleaseEvent(QMouseEvent* event);
    void hoverMoveEvent(QHoverEvent* event);
    void hoverEnterEvent(QHoverEvent* event);
    void hoverLeaveEvent(QHoverEvent* event);
    void wheelEvent(QWheelEvent* event);
    //键盘操作
    void keyPressEvent(QKeyEvent* event);
    void keyReleaseEvent(QKeyEvent* event);
    // 触摸屏操作
    void touch_pressed(double x, double y);      //单指按下
    void touch_release(double x, double y);      //触摸松开
    void touch_move(double x, double y);         //单指移动
    void touch_double_pressed();                 //双指按下
    void touch_double_move(double x, double y);  //双指移动
    void touch_scale(double distance, double x, double y); //双指缩放

    static ImageProviderNest* get_nest_img_provider();
    static ImageProviderTemplate* get_vision_img_provider();
    static ImageProviderThumbnali * get_thumbnali_img_provider();
    static void set_nest_img_provider(ImageProviderNest* pImageProviderNest);
    static void set_vision_img_provider(ImageProviderTemplate* pImageProviderTemplate);
    static void set_thumbnali_img_provider(ImageProviderThumbnali* pImageProviderThumbnali);


    void creat_mid_data_double_crd(unsigned char cType, unsigned char cCreatGcode);

    void PartListData(QList<CDraw*>& tRunList, CRectEx& rect, QList<CDraw*>& tLastList, QList<CDraw*>& tLeftList, QList<CDraw*>& tRightList);

    void clear_all_coolPt();

    void update_location();
    void update_location_default();  // 使用默认坐标(0,0)，不从注册表读取
    void update_current_pos(int * pCurrentPos, int nAxisNum);
    //轨迹跟踪功能
    int SetCurrentProcessStd(unsigned char cCrdIndex,unsigned int nCurrentPointIndex,int * pCurrentPos,int nAxisNum);
    void SetSystemProcessStd(int nSystemProcessStd);
    int GetSystemProcessStd();

private:
    void addLeadEdges(QList<CDraw*>& drawings, int leadMode, bool onlyWhenHasLead = false);

private:
    void _edit_point(QString strType);
    void _chamfer(QString strType);
    void _clear_tech(QString strType);
    void _micro_connect(QString strType);
    void _text(QString strType);
    void _show(QString strType);
    void _sort(QString strType);
    void _leader_line(QString strType);
    void _align(QString strType);
    void _mirror(QString strType);
    void _rotate(QString strType);
    void _moveto(QString strType);
    void _size_align(QString strType);
    void _make_array(QString strType);
    void _curve_optimize(QString strType);
    void _flycut(QString strType);
    void _coedge(QString strType);
    bool _coedge_type_c(QList<CDraw*>& selList, QList<CDraw*>& paths);
    void _operator_dir(QString strType);
    void _interface_cut(QString strType);
    void _ring_cut(QString strType);
    void _bridge(QString strType);
    void _modify(QString strType);
    void _cool_point(QString strType);
    void _location(QString strType);
    void _simulate(QString strType);
    void _select(QString strType);
    void _nesting(QString strType);
    void _template(QString strType);
    void _compensation(QString strType);
    void _keyRespond(const QString &__message, const QString& __log);
    /*********************** 私有对象存储 ***********************/
public: //private:
    QHash<QString, LayerInfo*> _Layer;
    //QList<CDraw*>   m_ClipList;

public:
    QHash<QString, ProcessDataOperate*> _operates;    //记录键鼠操作对象
    QHash<QString, DataDraw*>    _draws;       //记录数据绘图对象
    QHash<QString, ProcessDataSource*>  _sources;     //记录数据操作源头对象

    QHash<QString, ProcessQmlCad2d*> _qmlcad_hash;
    //CadTool* cad_tool;    //CAD的工具
    QString    m_strYztPath = QString("%1/Project/").arg(STR_MACRO(PRO_PATH));//yzt相关文件存放目录

    QString m_strCurSelCadId = "";//当前活动的CAD窗口ID名称
    QString m_strMainSelCadId = "";//记录CAD主界面活动的CAD窗口ID

    //    static ProcessImageProvider2d* image_provider;

    QString  m_strConfigPath = QString("%1/Config/").arg(STR_MACRO(PRO_PATH));//config相关文件存放目录
    QString  m_strYstPath = QString("%1/Project/").arg(STR_MACRO(PRO_PATH));//yzt相关文件存放目录
    QString  m_strVisionPath = QString("%1/Vision/").arg(STR_MACRO(PRO_PATH));//视觉相关文件存放目录
    QString  m_strLibPath = QString("%1/Libs/").arg(STR_MACRO(PRI_PATH));//yzt相关文件存放目录

    int m_nOpenWatch = 1;//值为1时，根据参数m_nImportFileType决定导入文件的模式 2.强制覆盖原图
    double m_dPageX;
    double m_dPageY;
    double m_dPageZ;
    double m_nOrigin = 1;
    uint64_t m_entsPtr = 0;
    QTimer* m_smoothTimer = nullptr;
    uint8_t m_straightenProcessAlive = 0;
    QTimer* m_simulateProgressTimer = nullptr; //模拟进度更新定时器
    QTime m_simulateStartTime; //模拟开始时间
    QList<CDraw*> m_tDrawList;
    uint8_t m_processType = CAD_OP_SMOOTH;
    std::vector<int> m_ids;
    QList<CDraw*> m_withLeadDrawings;
    QList<CDraw*> m_paths;

    unsigned int m_nCurrentPointIndex=0;
public slots:
    void add_new_do();

    void checkProcess();
    void straightenProcess();
    void updateSimulateProgress(); //更新模拟进度
    void startSimulateProgressMonitor(); //启动模拟进度监控
    void setFinishSaveFile(QString strCurSelCadId, int nFinishSaveFile);
    void update_work_path_len(double dCurveLen);
    void update_fastmove_path_len(double dFastMoveLen);
    void update_cur_filename(QString strCurFileName_bk);
    void layer_clearall();
    void layer_add(int nlayer, QString tcolor, QString strTechName, int nTechIndex, int nSort, bool bSelect, int nVisible, int tindex = -1); //add也可以当做modify来使用
    void updata_progress_dxf(double dProcess);
    void set_text_by_cpp(QStringList textList);
    void set_image(QImage image);
    void property_type(QString strPropertyType);
    void qml_edit_text();
    void setStopPos(QString strCurSelCadId, QString strStopPosX, QString strStopPosY);
    void setMovePos(QString strCurSelCadId, QString strMovePosX, QString strMovePosY);
    void finish_draw_ellipse();
    void finish_draw_text();
    void qml_FinishDraw();
    void qml_fresh_parameter();
    void measure_dist_result(QString strLength, QString strSide1, QString strSide2, QString strAngle);
    void measure_curve_result(QString strLength);
    void operate_leader_line(std::vector<CDraw*> drawings);
    void SetAlgorithmRunStd(int nStd);
    void SetButtonLockStd(int nStd);  // 新增：只锁定按钮区域，不锁定画布
    void template_clearall();
    void template_add(int nEnableProcess, int nEnableAllMirror, int nMustMirror, int nChangeShape, QString strTemplateName, int nTemplateIndex, int nLimitAngle, bool bSelect, int tindex = -1); //add也可以当做modify来使用
    void template_delete(int tindex);
    void template_setName(int nEnableProcess, int nTemplateIndex, int nEnableAllMirror, int nMustMirror, int nChangeShape, int nLimitAngle, QString strTemplateName, QString strSize, bool bSelect);

    void part_clearall();
    void part_add(int nNestTotalNum, int nNestRemainNum, int nPartIndex, QString strPartName, QString strSize, bool bSelect, int tindex = -1); //add也可以当做modify来使用
    void part_delete(int tindex);
    void part_setName(int nPartIndex, int nNestTotalNum, int nNestRemainNum, QString strPartName, QString strSize, bool bSelect);

    void board_clearall();
    void board_add(int nNestTotalNum, int nNestRemainNum, int nBoardIndex, QString strBoardName, QString strSize, bool bSelect, int tindex = -1); //add也可以当做modify来使用
    void board_delete(int tindex);
    void board_setName(int nBoardIndex, int nNestTotalNum, int nNestRemainNum, QString strBoardName, QString strSize, bool bSelect);

    void result_clearall();
    void result_add(int nNestExportTimes, int nNestRemainNum, int nResultIndex, QString strResultName, QString strSize, bool bSelect, int tindex = -1); //add也可以当做modify来使用
    void result_delete(int tindex);
    void result_setName(int nResultIndex, int nNestExportTimes, int nNestRemainNum, QString strResultName, QString strSize, bool bSelect);
};

#endif // PROCESSCAD2D_H
