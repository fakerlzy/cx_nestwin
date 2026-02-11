#ifndef QMLSIGNAL_H
#define QMLSIGNAL_H

#include <QDebug>

#include "BaseApplication_global.h"

class BASEAPPLICATION_EXPORT QmlSignal : public QObject
{
    Q_OBJECT

        /************************ 需要后续拓展部分 ************************/
signals:
    //运动控制消息
    void qml_test(QString str);
    void qml_fresh_parameter();
    void updata_cardOpen_state(bool bOpenStd);//卡连接状态
    void updata_cameraOpen_state(bool bOpenStd);//0.未连接 1.连接  相机连接状态
    void updata_camera_visible(bool bStd);//0.隐藏 1.显示
    void update_connetbtn_state(bool bStd);//更新显示联机按钮
    void update_connetbtn_state_withoutWaitPage(bool bStd);//更新显示联机按钮,不带转圈
    void update_output_state(QVariantList nState, int num);//输出口状态
    void update_input_state(QVariantList nState, int num);//输入口状态
    void update_axis_state(QVariantList nState, int num);//电机轴状态
    void update_axis_cmdPos(QVariantList nState, int num);//电机轴指令位置
    void update_coor_space(QVariantList nspace);//缓冲区空间
    void update_axis_actPos(int* nState, int num);//电机轴实际位置
    void update_axis_followerr(int* nState, int num);//电机轴跟随误差
    void update_scaner_state(short* nState, int num);//打标轴状态
    void update_scaner_cmdPos(int* nState, int num);//振镜轴状态
    void update_axislimitPosi_state(short* nState, int num);//正限位状态
    void update_axislimitNega_state(short* nState, int num);//负限位状态
    void update_scanlimitPosi_state(short* nState, int num);//正限位状态
    void update_scanlimitNega_state(short* nState, int num);//负限位状态
    void updata_analogIn_state(int* nAnalogNum, int num);//模拟量输入状态
    void update_alarm_state(int nAlarmIndex);//报警状态
    void update_firstlaser_state(char isChecked, int nFreq, int nDuty);//Yag激光状态
    void update_secondlaser_state(char isChecked, int nFreq, int nDuty);//2号Yag激光输出状态
    void update_fiberlaser_state(char isChecked, int nFreq, int nDuty, int nPower);//光纤激光输出状态

    //图层参数消息
    //由CAD module传输cad数据到图层模块qml
    void update_penlist_toTechlib(QVariantList nlayer, QVariantList tcolor, int num);//传输图层号与颜色到图层参数界面
    //cad module从techlib module获取到图层编号对应的图层参数，此函数跟techlib绑定
    void GetFillPara_fromTechlib(QString strTexture, QVariantList strTechName, QVariantList nLayer, int num);
    //techlib应答cad向它发送获取参数消息，此函数跟cad绑定
    void SendFillPara_toCadMgr2D(QVariantList tList);

    //文件传送相关
    void add_scan_result(QString name);  //返回扫描到的设备名
    void update_file_trans_progress(double value); //更新文件传送进度
    void update_file_trans_progress_blue(double value); //更新文件传送进度
    void update_machine_para_trans_progress(double value);//更新机器参数进度条
    void update_tech_para_trans_progress(double value);//更新图层参数进度条
    void update_takephoto_trans_progress(double value);//拍照进度
    void update_SendBtnStd();
    //图层参数相关消息
    void updata_layerInfo_fromfile(QVariantList packList, int packIndex, QVariantList textureList, int textureIndex,
        QVariantList techList, int techIndex);
    void open_modify_layerqml();//打开修改图层参数qml界面
    void update_color(QString color);
    //dxf预览图功能
    void updata_preview_dxf();
    void updata_progress_dxf(double dgress);//0~1之间

    //yzt预览图功能
    void updata_preview_jht();
    void updata_progress_jht(double dgress);//0~1之间

    //鼠标状态
    void update_mouse_std(QVariant nStd);

    //c++通知qml 加工状态
    void update_working_std(QVariant nStd);//0.停止状态  1.启动状态 2.暂停状态

    //外部按钮启动
    void update_start();
    //启动打标定点，标记启动flag
    void update_runcalibpoint(int nStd); //0 停止  1启动
    //外部按钮停止
    void update_stop();//也算恢复加工按钮UI初始状态
    //外部按钮排胶
    void update_outglue(QVariant nStd);

    //响应门被打开
    void update_opendoor();
    //响应门被关上
    void update_closedoor();

    //接收到上位机传下来的文件路径和名称
    void update_runjht(QString strFile, QString strName);

    //更新材质类型选择
    void update_texturename(QString strName);
    // 更新当前 材质厚度到 偏移值调整qml
    void update_VisionOffset(double MaterialThick);

    void update_toDesinger();
    //暂停后在加工界面不能点【设计】    防止修改参数影响加工
    void update_LockDesignbtn();

    //登录检查
    void update_login_result(int nResult, QString strInfo);

    //实时监控上位机是否连接下位机
    void update_computer_std(int nStd);

    //下位机收到发送下来的文件
    void update_recv_jhtfile();

    //通知加工界面灰掉拉动条
    void update_slider_gray();
    //C++上传切割和雕刻的拉动条数据给加工界面，解除灰掉状态
    void update_slider_data(QVariantList engList, QVariantList cutList);
    void update_slider_tech(int nTech);
    void check_closeQml();
    //刷新操作消息
    void update_operatInfo(QString strInfo);//JGDK里边的qml文件
    //标签识别失败，显示新增材质
    void update_addnewtexture();
    void update_chosematerial();

    //实时根据运行状态控制qml控件enable为false
    void update_enable(int nRun);

    /************************* CAM功能 ***************************/
    void update_work_path_len(double dLen);
    void update_fastmove_path_len(double dLen);

    /************************* 喷胶点功能 ***************************/
    void update_totalpoint(int nNum);
    void reset_headup();//通知QML气缸下压按钮要抬起
    void update_platmove();
    //回退上一点功能
    void update_pt_index(QString nIndex);
    void enableShowMoveKeyBoard(int nShow);//标记是否点编辑框弹出输入界面
    /************************* 回零模块 ***************************/
    void update_home_std(int nStd);
    void update_home_lock();
    void update_lock_closesoft(bool block); //关闭软件时候锁屏，  防止 鼠标报错
    void update_piece_showtype(int nType);//0.显示图形管理  1.显示图形属性
    /************************* 锁机模块 ***************************/
    void update_date_lock(int nLock);//1.锁定  0.解锁
    void update_algorithm_std(int nStd);//1.算法正在运行 0.算法运行完成
    void update_button_lock(int nLock);//1.锁定按钮区域  0.解锁（只遮挡按钮，不遮挡画布）
    /************************* 运动控制模块 ***************************/
    void update_pause();
    void update_finish();
    void update_stop_pos_std(int nStd);
    //急停按钮
    void update_emergency(int nStd);
    //加工计时功能
    void updata_product_info(QVariantList tlist);
    void updata_product_time(QVariantList tlist);
    void updata_cur_time(QVariantList tlist);
    void update_outputState_ini();
    void update_file_process_progress(double value);//加工进度条
    void update_function_progress(double value);//进度值0~1.0
    /************************* 固高卡状态 ***************************/
    void update_Ledstd();//更新卡的链接状态

    /************************* 锁机功能 ***************************/
    void update_unlock_faild_info();

    /************************* 报警信息状态 ***************************/
    void update_alarm_info(int nStd, QString strInfo);//

    /************************* 串口通信模块 ***************************/
    void update_tportstate(int nisOpen);   //更新打开串口状态
    void update_tportname(QStringList slist);   //更新串口号
    void qml_serial_recv(QString str); //cpp接收的信息传递到qml，显示16进制格式的数据
    void qml_serial_recv_text(QString str);//让串口接收框显示文本格式的数据
    void qml_serial_recv_size(QString str);//显示接受的字符数
    void update_sendtext(QString str); //显示发送的字符串
    // grbl
    void qml_serial_recv_grbl(QString str);
    void qml_serial_recv_state(QString str);
    void qml_serial_recv_MPos(QStringList strList);
    void qml_serial_set_MPos(double dlist[]);
    void qml_serial_recv_limit(QString str);
    void qml_serial_recv_errorNumber(int num);
    void qml_gCode_text(QString str);
    void qml_gCode_numSended(int num);
    void qml_gCode_SendInfo(int num, int nCurPos, int nGcodeSize);
    void qml_gCode_getOK();

    void qml_serial_recv_GPos(QString str);//发送G代码时，同时显示坐标值

    void open_import_manage_yzt();//导入界面，打开yzt模式
    /************************* 机型选择相关 *************************/
    void update_MachineType(int nType);

    /************************* 固定的代码部分 *************************/

    // QML默认具备的信号
    void qml_vlog(QString str);  //QML界面打印 Normal Log
    void qml_elog(QString str);  //QML界面打印 Error  Log
    void qml_dlog(QString str);  //QML界面打印 Debug  Log

    ///***********************窗口交互************************
    void qml_FinishDraw();
    void qml_enable_cad_viewtype();//激活画布移动模式
    void property_type(QString ttype);  //vector矢量 text文本 bitmap位图 null没有选中任何图形
    void open_file_input_page(int); //区分不同导入界面
    ///***********************窗口交互************************
    void set_selectsize_by_cpp(double dWidth, double dHeight, double dCenX, double dCenY, int nfill);
    void set_selectsize_by_qml(double dWidth, double dHeight, double dCenX, double dCenY);
    void set_new_pos_by_cpp(double dCenX, double dCenY);

    /**
     * @brief mouse_right_btn_click
     * @param nXpos
     * @param nYpos
     * @param nType 0.未选中图形  1.选中图形  2.绘制多线段
     */
    void mouse_right_btn_click(int nXpos, int nYpos, int nType);
    void mouse_left_btn_click(int nXpos, int nYpos, int nType);
    ///***********************文字***************************
    void qml_edit_text();
    void qml_edit_text_tmp();
    void set_text_by_cpp(QStringList  textList);

    ///***********************图层管理***************************
    void layer_clearall();
    void layer_clearall_select();//图层管理页面清空选中状态
    void layer_add(int nlayer, QString tcolor, QString strTechName, int nTechIndex, int nSort, bool bSelect, int nVisible, int tindex = -1); //add也可以当做modify来使用
    void layer_delete(int tindex);
    void layer_select_by_qml(QVariantList tindex); //QML的回馈信号，告诉C++，用户当前选中哪个图元
    void moveLayerPosition(int nPType, QVariantList tindex);
    void layer_setTechName(int nIndex, int nType, int nVisible);

    void template_clearall();
    void template_add(int nEnableProcess, int nEnableAllMirror, int nMustMirror, int nChangeShape, QString strTemplateName, int nTemplateIndex, int nLimitAngle, bool bSelect, int tindex = -1); //add也可以当做modify来使用
    void template_delete(int tindex);
    void template_setName(int nEnableProcess, int nTemplateIndex, int nEnableAllMirror, int nMustMirror, int nChangeShape, int nLimitAngle, QString strTemplateName, QString strSize, bool bSelect);
    void template_select_by_qml(QVariantList tindex); //QML的回馈信号，告诉C++，用户当前选中哪个图元
    void move_template_position(int nPType, QVariantList tindex);

    void template_sel_all();//全选零件
    void template_sel_null();//全不选零件
    void template_sel_reverse();//反选零件
    void template_delete_sel();//删除选中零件
    void template_delete_all();//删除全部零件
    void template_show_scale(int nPix);

    void part_clearall();
    void part_add(int nNestTotalNum, int nNestRemainNum, int nPartIndex, QString strPartName, QString strSize, bool bSelect, int tindex = -1); //add也可以当做modify来使用
    void part_delete(int tindex);
    void part_setName(int nPartIndex, int nNestTotalNum, int nNestRemainNum, QString strPartName, QString strSize, bool bSelect);
    void part_select_by_qml(QVariantList tindex); //QML的回馈信号，告诉C++，用户当前选中哪个图元
    void move_part_position(int nPType, QVariantList tindex);

    void part_sel_all();//全选零件
    void part_sel_null();//全不选零件
    void part_sel_reverse();//反选零件
    void part_delete_sel();//删除选中零件
    void part_delete_all();//删除全部零件

    void board_clearall();
    void board_add(int nNestTotalNum, int nNestRemainNum, int nBoardIndex, QString strBoardName, QString strSize, bool bSelect, int tindex = -1); //add也可以当做modify来使用
    void board_delete(int tindex);
    void board_setName(int nBoardIndex, int nNestTotalNum, int nNestRemainNum, QString strBoardName, QString strSize, bool bSelect);
    void board_select_by_qml(QVariantList tindex); //QML的回馈信号，告诉C++，用户当前选中哪个图元
    void move_board_position(int nPType, QVariantList tindex);

    void board_sel_all();//全选零件
    void board_sel_null();//全不选零件
    void board_sel_reverse();//反选零件
    void board_delete_sel();//删除选中零件
    void board_delete_all();//删除全部零件

    void result_clearall();
    void result_add(int nNestExportTimes, int nNestRemainNum, int nResultIndex, QString strResultName, QString strSize, bool bSelect, int tindex = -1); //add也可以当做modify来使用
    void result_delete(int tindex);
    void result_setName(int nResultIndex, int nNestExportTimes, int nNestRemainNum, QString strResultName, QString strSize, bool bSelect);
    void result_select_by_qml(QVariantList tindex); //QML的回馈信号，告诉C++，用户当前选中哪个图元
    void move_result_position(int nPType, QVariantList tindex);

    void result_sel_all();//全选零件
    void result_sel_null();//全不选零件
    void result_sel_reverse();//反选零件
    void result_delete_sel();//删除选中零件
    void result_delete_all();//删除全部零件

    void curve_clearall();
    void curve_add(int ttype, int nlayer, QString tcolor, QString strTechName, int nSort, int nFillStd, int nDrawType = 3, int nTechIndex = 0, int tindex = -1);//); //add也可以当做modify来使用
    void curve_delete(int tindex);

    void edit_point_tech(int nValue,int nIndex);//节点工艺编辑
public:
    QmlSignal();
    ~QmlSignal();
    static QmlSignal* get_instance();
    void set_image(QImage image);

private:
    //static QmlSignal* m_instance;
    QImage* m_image; //相机获取图像的image
};

#endif // QMLSIGNAL_H
