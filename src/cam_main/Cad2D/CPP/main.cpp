#include <QApplication>
#include <QQmlApplicationEngine>

#include <QDateTime>
#include <QMessageBox>
//#include "write_log.h"  // 文件不存在，暂时注释
#include <QTextCodec>

#include "Tools/acppmain.h"

#ifdef Q_OS_WIN
#include <Windows.h>
#include <DbgHelp.h>
// 进行程序异常捕获
LONG ApplicationCrashHandler(EXCEPTION_POINTERS *pException){//程式异常捕获
    //创建 Dump 文件
    QString filename = QDateTime::currentDateTime().toString("yyyy年MM月dd日HH时mm分ss秒") + ".dmp";
    HANDLE hDumpFile = CreateFile(filename.toStdWString().c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hDumpFile != INVALID_HANDLE_VALUE) {
        //Dump信息
        MINIDUMP_EXCEPTION_INFORMATION dumpInfo;
        dumpInfo.ExceptionPointers = pException;
        dumpInfo.ThreadId = GetCurrentThreadId();
        dumpInfo.ClientPointers = TRUE;
        //写入Dump文件内容
        MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), hDumpFile, MiniDumpNormal, &dumpInfo, NULL, NULL);
    }
    //这里弹出一个错误对话框并退出程序
    EXCEPTION_RECORD* record = pException->ExceptionRecord;
    QString errCode(QString::number(record->ExceptionCode, 16));
    QString errAdr(QString::number(reinterpret_cast<quintptr>(record->ExceptionAddress), 16));
    QString errMod;
    QMessageBox::critical(NULL, "程式崩溃", "<FONT size=4><div><b>对于发生的错误，表示诚挚的歉意</b><br/></div>" +
                          QString("<div>错误代码：%1</div><div>错误地址：%2</div></FONT>").arg(errCode).arg(errAdr)+
                          QString("<div>错误日志文件：%1 </div>").arg(filename)+
                          QString("<div>请把日志文件提交给技术员分析处理，谢谢！</div>"),
                          QMessageBox::Ok);
    return EXCEPTION_EXECUTE_HANDLER;
}
#endif

int main(int argc, char *argv[])
{
#ifdef Q_OS_WIN // 记录软件崩溃日志
    SetUnhandledExceptionFilter((LPTOP_LEVEL_EXCEPTION_FILTER)ApplicationCrashHandler);//注冊异常捕获函数
#endif

    // 生成LOG日志
    //qInstallMessageHandler(outputMessage);

    // 软件环境配置
    QApplication app(argc, argv);
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QTextCodec::setCodecForLocale(QTextCodec::codecForName("UTF-8"));

    GlobalPara* para = GlobalPara::get_instance();
    para->init_parameters();//初始化全局参数配置文件
    // 进入架构部分
    ACppMain cpp_main;
    cpp_main.init_all();

    return app.exec();
}
