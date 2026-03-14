#include "DataCollectionTask.h"
#include <iostream>
#include <thread>

/*
创建一个数据采集器对象，启动数据采集循环，
并在 cKeepRunning 标志为 true 时持续运行，等待程序结束信号。
*/

// 采集模块线程执行的函数
void dataCollectionTask()
{   //智能指针创建一个 DataCollector 对象    类的静态成员函数，用于创建并返回一个新的 DataCollector 对象的指针。
    std::unique_ptr<DataCollector> data_collector = DataCollector::createNew();
    //尝试启动数据采集循环
    if (!data_collector->DataCollectorLoopStart())
    { //失败
        std::cerr << "Error: DataCollector failed." << std::endl;
        return;
    }
    while (cKeepRunning)
    {
    }

    // 采集模块的其他逻辑可以放在这里
}
 