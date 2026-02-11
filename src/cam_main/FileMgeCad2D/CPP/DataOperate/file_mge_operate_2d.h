#ifndef FILEMGEDATAOPERATE
#define FILEMGEDATAOPERATE

#include "BaseModule.h"
#include "data_draw.h"
#include "data_source.h"
#include "data_operate.h"

class FileMgeDataOperate : public DataOperate
{
    Q_OBJECT
public:
    FileMgeDataOperate(QString id, QString module_id = "do_"); //do代表data_operate，需要和前面的id拼接
    ~FileMgeDataOperate();

    /******************************** 初始化部分 **********************************/
public:
    void handle_cmd(QString cmd);
    void init();
};

#endif // PROCESSDATAOPERATE
