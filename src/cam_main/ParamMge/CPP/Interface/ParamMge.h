#ifndef PARAMMGE_H
#define PARAMMGE_H

#include "BaseModule.h"

class ParamMge : public BaseModule
{
    Q_OBJECT

public:
    ParamMge(QString name = "param_mge");
    ~ParamMge();

    virtual void init() override;

    //module间通信
    virtual void handle_cmd(QString cmd) override;
    void TcpFileTransfer_cmd(QString cmd);
    void ComTcpClient_cmd(QString cmd);
    void HalconDKJ_cmd(QString cmd);
    void Qml_cmd(QString cmd);

    //########################QML接口函数######################
    Q_INVOKABLE QVariant  get_time() { return QTime::currentTime().toString("hh:mm:ss "); }
    Q_INVOKABLE QVariant  get_time_z() { return QTime::currentTime().toString("hh:mm:ss.zzz "); }

    Q_INVOKABLE QVariantList  get_laser_tech();//获取激光切割工艺

    //单个格式
    Q_INVOKABLE QStringList get_all_file(QString path, QString filter = "*");
    //多种格式
    Q_INVOKABLE QStringList get_all_files(QString path, QString filter = "*", int nAndDir = 0);
    Q_INVOKABLE QVariantList get_all_dirs(QString path);

    Q_INVOKABLE QVariantList get_dest_dirs(QString para_name);
    Q_INVOKABLE QVariantList get_all_pack_dirs();
    Q_INVOKABLE QVariantList get_all_material_dirs();
    Q_INVOKABLE QVariantList get_all_tech_dirs();

    Q_INVOKABLE QVariantList get_para_selector(QString paratile);
    Q_INVOKABLE QVariant get_foldernum(QString title);//获取目录编号

    Q_INVOKABLE void importFile(QString strPath = "");
    Q_INVOKABLE void exportFile(QString strPath = "");
    Q_INVOKABLE void tranFileToArm();//下载参数到终端
    Q_INVOKABLE void tranRestoreSettingsToArm();//下载出厂配置参数到终端
    Q_INVOKABLE void getFileFromArm();//从终端读取参数

    Q_INVOKABLE void importTechFile(QString strPath = "");
    Q_INVOKABLE void exportTechFile(QString strPath = "");
    Q_INVOKABLE void tranTechFileToArm();
    Q_INVOKABLE void getTechFileFromArm();

    Q_INVOKABLE void importLockFile(QString strPath = "");
    Q_INVOKABLE void exportLockFile(QString strPath = "");

    Q_INVOKABLE QVariantList get_curTextureValue();
    Q_INVOKABLE QVariant get_curTextureIndex();

    Q_INVOKABLE void refresh_para();

    Q_INVOKABLE void reload_para_pack();
    Q_INVOKABLE void updateCameraVisible(bool bStd);

    Q_INVOKABLE QVariant get_config_path(); //用于qml获取config文件夹路径

    Q_INVOKABLE QVariant try_get_path_para(QString configPath, QString pathName, QString foldername, QString filename, QString para, QVariant value);
    Q_INVOKABLE void set_path_para(QString configPath, QString pathName, QString foldername, QString filename, QString para, QVariant value);

    //自动使用Config路径，不需要外部传入
    Q_INVOKABLE QVariant try_get_path_para(QString pathName, QString foldername, QString filename, QString para, QVariant value);
    Q_INVOKABLE void set_path_para(QString pathName, QString foldername, QString filename, QString para, QVariant value);

public:
    void set_cur_module(QString strModuleID);//设置当前接收参数的module
    void send_para(QString strParaName, QVariant varValue);//通过写对应module的ini文件实现参数传递

    void exportSubFile(QString ini_file, QSettings* pSet);
    void importSubFile(QString ini_file, QSettings* pSet);
    void importSubFile_para(QString ini_file, QSettings* pSet);

    void deleteMaterial(QString strPack, QString strMaterial);
    void AddNewMaterial(QString strMaterialPath, QString strMaterialName, int nUseLayerSelfParam);
    void modifyMaterial(QString strMaterialPath, QString strMaterialName, int nUseLayerSelfParam);

    void deleteMaterial_Glue(QString strPack, QString strMaterial);
    void AddNewMaterial_Glue(QString strMaterialPath, QString strMaterialName, int nUseLayerSelfParam);
    void modifyMaterial_Glue(QString strMaterialPath, QString strMaterialName, int nUseLayerSelfParam);

    bool delete_file(QString strPath); //删除对应路径的文件或者文件夹
    bool _clearDir(QString path);

    QFileInfoList ergodic_compression_my(QDataStream& t_stream, QString rootPath, QString filePath);
    //压缩文件
    void compression_file_my(QString srcPath, QString destPath, QString strSuffix = ".yszip");
    //解压文件
    void decompression_file_my(QString srcPathAndName, QString destPath);
    void ergodic_decompression_my(QDataStream& t_stream, QString rootPath, QString filePath);

signals:
    void qml_recvlog(QString str);
    void update_paralist();
private:
    QString    m_strTechPath = QString("%1/Config/TechLibrary/").arg(STR_MACRO(PRO_PATH));//工艺参数相关文件存放目录
    QString    m_strParaPath = QString("%1/Config/").arg(STR_MACRO(PRO_PATH));//工艺参数相关文件存放目录
    QString    m_strRootPath = QString("%1/").arg(STR_MACRO(PRO_PATH));//软件根目录
    QString    m_strVisionPath = QString("%1/Vision/").arg(STR_MACRO(PRO_PATH));//vision相关文件存放目录

    QString m_strCurModuleID;

    double m_dLastMaterialThick = 0;//记录上次一的材质厚度。
    double m_dLastThcikOffset = 0.0;//记录上次材质偏移值
};

#endif // PARAMMGE_H
