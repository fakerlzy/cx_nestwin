#ifndef MOTIONMIDDATA_H
#define MOTIONMIDDATA_H

#include <QPointF>
#include <QTextStream>
#include <QList>
#include <QVector>
#include <QLinkedList>
#include <QRectF>
#include <QMutex>
#include "CircleList.h"
#include "BaseApplication_global.h"



#define AXIS_NUM  8
#define CRD_NUM 2
#define NODE_NULL  0
#define NODE_MOTION 1
#define NODE_LAYER 2
#define NODE_PIECE 3
#define NODE_GROUP 9
#define NODE_CURVE 4
#define NODE_ELEMENT_POLYLINE 5
#define NODE_ELEMENT_ARC 6
#define NODE_ELEMENT_CIRCLE 7
#define NODE_ELEMENT_POINT 8

#define COOR_AXIS_X 0
#define COOR_AXIS_Y 1
#define COOR_AXIS_Z 2
#define COOR_AXIS_W 3
#define COOR_AXIS_U 4
#define COOR_AXIS_V 5
#define COOR_AXIS_A 6
#define COOR_AXIS_B 7
extern bool m_bEnableCoorValue[CRD_NUM][AXIS_NUM];

class BASEAPPLICATION_EXPORT LayerPara{
public:
    LayerPara();
    ~LayerPara();

    int m_nLayerIndex=0;
    void read_layer_value(QString strPath, QString strPackName, QString strMaterialName,QString strTechIndex,QString strfile);
    void read_layer_tech_value(QString strPath, QString strPackName, QString strMaterialName,QString strTechIndex);
    QVariant get_para_value(QString strParaName);
    QVariant try_get_para_value(QString strParaName,QString strDefault);
private:
    QString _strPath;
    QString _strPackName;
    QString _strMaterialName;
    QString _strTechIndex;
    QString _strLayerIndex;
    QHash<QString,QVariant> _hashParaName;
};

class BASEAPPLICATION_EXPORT TechPara{
public:
    TechPara();
    ~TechPara();
    void read_tech_value(QString strPath, QString strPackName, QString strMaterialName,QString strTechIndex,int nUseLayerSelfParam);
    LayerPara * get_layer(QString strLayerIndex);
private:
    QString _strPath;
    QString _strPackName;
    QString _strMaterialName;
    QString _strTechIndex;
    QString _strLayerIndex;
    LayerPara * _creat_layer_value(QString strPath, QString strPackName, QString strMaterialName, QString strTechIndex, QString strfile,  int nUseLayerSelfParam);
private:
    QHash<QString,LayerPara*> _hashLayerName;
};

class BASEAPPLICATION_EXPORT MaterialPara{
public:
    MaterialPara();
    ~MaterialPara();
    void set_material_name(QString strMaterialName);
    void set_tech_index(QString strTechIndex);
    void read_material_value(QString strPath,QString strPackName,QString strMaterialName,int nUseLayerSelfParam);
    TechPara * get_tech(QString strTechIndex);
private:
    TechPara * _creat_tech_value(QString strPath, QString strPackName, QString strMaterialName,QString strTechIndex,int nUseLayerSelfParam);
private:
    QString _strPath;
    QString _strPackName;
    QString _strMaterialName;
    QString _strTechIndex;
    QHash<QString,TechPara*> _hashTechName;
};

class BASEAPPLICATION_EXPORT PackPara{
public:
    PackPara();
    ~PackPara();
    void clear_data();
    void read_pack_value(QString strPath,QString strPackName,int nUseLayerSelfParam=0);
    void set_root_path(QString strPath);
    void set_pack_name(QString strPackName);
    void set_material_name(QString strMaterialName);
    void set_tech_index(QString strTechIndex);
    int get_tech_index();
    void set_layer_index(QString strLayerIndex);
    QVariant get_para_value(QString strParaName);
    QVariant try_get_para_value(QString strParaName,QString strDefault);
private:
    MaterialPara * _creat_material_value(QString strPath, QString strPackName, QString strMaterialName, int nUseLayerSelfParam);

private:
    QString _strPath;
    QString _strPackName;
    QString _strMaterialName;
    QString _strTechIndex;
    QString _strLayerIndex;
    QHash<QString,MaterialPara*> _hashPackName;
};

class BASEAPPLICATION_EXPORT MotionBaseNode {
public:
    MotionBaseNode();
    virtual ~MotionBaseNode();
    virtual void WriteDataFile(QDataStream& dFile);
    virtual void ReadDataFile(QDataStream& dFile);

    virtual void creat_gcode_file(QTextStream& fileOut, int nCrdIndex)=0;

public:
    unsigned char get_node_type();
    void set_node_type(unsigned char cNodeType);
    int get_line_index();
    void set_line_index(int nLineIndex);
    static void set_work_acc(double dWorkAcc,int nArcLmtSpeed);
    static double get_work_acc();
    static int get_arc_lmt_speed();
    static double _dWorkAcc;
    static int _nArcLmtSpeed;
private:
    unsigned char _cNodeType;
    int _nLineIndex;

};
class BASEAPPLICATION_EXPORT MotionLayerNode : MotionBaseNode {
public:
    MotionLayerNode();
    ~MotionLayerNode();
    virtual void WriteDataFile(QDataStream& dFile) override;
    virtual void ReadDataFile(QDataStream& dFile) override;

    int get_layer_index();
    void set_layer_index(int nLayerIndex);
    unsigned char get_layer_type();
    void set_layer_type(unsigned char cLayerType);
    unsigned char get_enable_fram();
    void set_enable_fram(unsigned char cEnableFram);
    unsigned char get_enable_fill();
    void set_enable_fill(unsigned char cEnableFill);
    void set_layer_rect(QRectF trc);
    QRectF get_layer_rect();

    void creat_gcode_file(QTextStream& fileOut, int nCrdIndex) override;
private:
    int _nLayerIndex;
    unsigned char _cLayerType;
    unsigned char _cEnableFill;
    unsigned char _cEnableFram;
    QRectF _rcLayerRect;

};
class BASEAPPLICATION_EXPORT MotionPieceNode : public MotionBaseNode {
public:
    MotionPieceNode();
    ~MotionPieceNode();
    virtual void WriteDataFile(QDataStream& dFile) override;
    virtual void ReadDataFile(QDataStream& dFile) override;

    int get_piece_index();
    void set_piece_index(int nLayerIndex);
    unsigned char get_piece_type();
    void set_piece_type(unsigned char cLayerType);
    unsigned char get_enable_fram();
    void set_enable_fram(unsigned char cEnableFram);
    void set_piece_rect(QRectF trc);
    QRectF get_piece_rect();
    void creat_gcode_file(QTextStream& fileOut, int nCrdIndex) override;

private:
    int _nPieceIndex;
    unsigned char _cPieceType;
    unsigned char _cEnableFram;
    QRectF _rcPieceRect;
    QPoint _ptPieceStart;
    QPoint _ptPieceEnd;
};
class BASEAPPLICATION_EXPORT MotionCurveNode : public MotionBaseNode {
public:
    MotionCurveNode();
    ~MotionCurveNode();
    virtual void WriteDataFile(QDataStream& dFile) override;
    virtual void ReadDataFile(QDataStream& dFile) override;

    int get_curve_index();
    void set_curve_index(int nLayerIndex);
    unsigned char get_curve_type();
    void set_curve_type(unsigned char cLayerType);
    void set_curve_rect(QRectF trc);
    QRectF get_curve_rect();
    unsigned char get_enable_process();
    void set_enable_process(unsigned char cEnableProcess);

    void creat_gcode_file(QTextStream& fileOut, int nCrdIndex) override;

private:
    int _nCurveIndex;
    unsigned char _cCurveType;
    unsigned char _cEnableProcess;
    QRectF _rcCurveRect;
};

class BASEAPPLICATION_EXPORT MotionCoorBaseNode : public MotionBaseNode {
public:
    MotionCoorBaseNode();
    ~MotionCoorBaseNode();
    virtual void WriteDataFile(QDataStream& dFile) override;
    virtual void ReadDataFile(QDataStream& dFile) override;

    int get_coor_value(int nIndex, double& dCoorValue);

    int set_coor_value(int nIndex, double dCoorValue);

    int set_dest_speed(double dDestSpeed);
    double get_dest_speed();
    int set_crd_num(unsigned char cCrdNum);
    unsigned char get_crd_num();
    int append_compare_pos(QPointF pt);
    int clear_compare_pos();
    int set_compare_pt(int nIndex, QPointF pt);
    int get_compare_pt(int nIndex, QPointF& pt);
    int get_compare_list(QList<QPointF>& ptComparePos);

    int append_g_code(unsigned short sValue);
    int clear_g_code();
    int set_g_code(int nIndex, unsigned short sValue);
    int get_g_code(int nIndex, unsigned short& sValue);
    int get_g_code_list(QList<unsigned short>& cGcodeList);

    int append_m_code(unsigned short sValue);
    int clear_m_code();
    int set_m_code(int nIndex, unsigned short sValue);
    int get_m_code(int nIndex, unsigned short& sValue);
    int get_m_code_list(QList<unsigned short>& _cMcodeList);

    int append_s_code(unsigned short sValue);
    int clear_s_code();
    int set_s_code(int nIndex, unsigned short sValue);
    int get_s_code(int nIndex, unsigned short& sValue);
    int get_s_code_list(QList<unsigned short>& _cScodeList);

    int append_t_code(unsigned short sValue);
    int clear_t_code();
    int set_t_code(int nIndex, unsigned short sValue);
    int get_t_code(int nIndex, unsigned short& sValue);
    int get_t_code_list(QList<unsigned short>& _cTcodeList);

    int append_p_code(unsigned short sValue);
    int clear_p_code();
    int set_p_code(int nIndex, unsigned short sValue);
    int get_p_code(int nIndex, unsigned short& sValue);
    int get_p_code_list(QList<unsigned short>& _cPcodeList);

    unsigned char get_enable_process();
    void set_enable_process(unsigned char cEnableProcess);
    unsigned char get_enable_output();
    void set_enable_output(unsigned char cEnableOutput);
    unsigned char get_fast_move_std();
    void set_fast_move_std(unsigned char cFastMoveStd);

protected:
    double _dCoorValue[AXIS_NUM];
    unsigned char _cEnableProcess;
    unsigned char _cEnableOutput;
    unsigned char _cFastMoveStd;
    double _dDestSpeed;
    unsigned char _cCrdNum;
    QList<QPointF> _ptComparePos;
    QList<unsigned short> _cGcodeList;
    QList<unsigned short> _cMcodeList;
    QList<unsigned short> _cScodeList;
    QList<unsigned short> _cTcodeList;
    QList<unsigned short> _cPcodeList;
};
class BASEAPPLICATION_EXPORT MotionCoorPolylineNode : public MotionCoorBaseNode {
public:
    MotionCoorPolylineNode();
    ~MotionCoorPolylineNode();
    virtual void WriteDataFile(QDataStream& dFile) override;
    virtual void ReadDataFile(QDataStream& dFile) override;
    void set_radius(double dRadius);
    double get_radius();

    void creat_gcode_file(QTextStream& fileOut, int nCrdIndex) override;

private:
    double _dRadius;

};

class BASEAPPLICATION_EXPORT MotionCoorPointNode : public MotionCoorBaseNode {
public:
    MotionCoorPointNode();
    ~MotionCoorPointNode();
    virtual void WriteDataFile(QDataStream& dFile) override;
    virtual void ReadDataFile(QDataStream& dFile) override;

    void creat_gcode_file(QTextStream& fileOut, int nCrdIndex) override;

};

class BASEAPPLICATION_EXPORT MotionCoorArcNode : public MotionCoorBaseNode {
public:
    MotionCoorArcNode();
    ~MotionCoorArcNode();
    virtual void WriteDataFile(QDataStream& dFile) override;
    virtual void ReadDataFile(QDataStream& dFile) override;
    int get_center_pos_value(int nIndex, double& dCoorValue);
    int get_end_pos_value(int nIndex, double& dCoorValue);

    int set_center_pos_value(int nIndex, double dCoorValue);
    int set_end_pos_value(int nIndex, double dCoorValue);
    void creat_gcode_file(QTextStream& fileOut, int nCrdIndex) override;

private:
    double _dCenterPosValue[AXIS_NUM];
    double _dEndPosValue[AXIS_NUM];

};
class BASEAPPLICATION_EXPORT MotionCoorCircleNode : public MotionCoorBaseNode {
public:
    MotionCoorCircleNode();
    ~MotionCoorCircleNode();
    virtual void WriteDataFile(QDataStream& dFile) override;
    virtual void ReadDataFile(QDataStream& dFile) override;


    int get_center_pos_value(int nIndex, double& dCoorValue);
    int set_center_pos_value(int nIndex, double dCoorValue);
    int set_radius_value( double dRadius);

    void creat_gcode_file(QTextStream& fileOut, int nCrdIndex) override;

private:
    double _dCenterPosValue[AXIS_NUM];
    double _dRadius;
};
class BASEAPPLICATION_EXPORT MotionMidData {
public:
    MotionMidData();
    ~MotionMidData();
    void WriteDataFile(QDataStream& dFile);
    void ReadDataFile(QDataStream& dFile);


    static bool check_coor_enable(int nIndex, unsigned char nCrd = 0);
    static int set_coor_enable(int nIndex, unsigned char nCrd, bool bEnable);
    static void clear_coor_enable(unsigned char nCrd = 0);

    static MotionMidData* get_instance();

    void clear_bk_node_list();
    void clear_ps_node_list();
    void clear_motion_node_list();
    void clear_finish_node_list();
    void prepare_process_data();

    void reset_gcode_std_vec(int nGcodeLineNum);
    unsigned char get_gcode_std_vec(int nLineIndex,int nCrdIndex);
    void set_cur_download_index(int nCrdIndex,int nStardIndex,int nEndIndex);
    void set_cur_run_index(int nCrdIndex,int nCurCmdIndex);

    void append_bk_node(MotionBaseNode * pBaseNode);
    int creat_gcode_file(QString strPath,int nCrdIndex=0);
    int get_curve(int& nCurveIndex, int& nStartLineIndex,int nCrdIndex=0);
    int get_piece(int& nPieceIndex, int nCrdIndex=0);
    int get_group(int& nGroupIndex, int nCrdIndex=0);
    int get_bk_polyline_NPoint(int nIndex, QPointF &PointF, int nCrdIndex=0);

    int get_download_data(QList<MotionBaseNode*> &tDownloadBufNodeList,int nCrdIndex=0);

    PackPara m_PackPara;
private:
    QMutex _mutex;
    CircleList<MotionBaseNode*> m_MotionNodeList[CRD_NUM];  //正在运行加工的数据链表
    CircleList<MotionBaseNode*> m_FinishNodeList[CRD_NUM];  //运动结束，加工完成的数据链表
    QList<MotionBaseNode*> m_DownloadBufNodeList[CRD_NUM];  //等待下载的数据链表
    QList<MotionBaseNode*> m_BackUpNodeList[CRD_NUM];   //存放不同坐标系中间数据备份的链表
    QVector<unsigned char> m_cGcodeLineRunStdList[CRD_NUM];
    int _nGcodeLineTotalNum = 0;


};

#endif // MOTIONMIDDATA_H











