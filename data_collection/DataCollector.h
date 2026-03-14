#ifndef DATA_COLLECTOR_H
#define DATA_COLLECTOR_H

#include <iostream>
#include <thread>
#include <future>
#include "PerceptionDeviceManager.h"
#include "CameraThreadManager.h"
#include "Audio.h"
#include "Imu.h"
class DataCollector
{
public:
    //声明一个静态成员函数，用于创建并返回一个新的 DataCollector 对象的 std::unique_ptr 智能指针。
    static std::unique_ptr<DataCollector> createNew();
    
    DataCollector();//默认构造函数
    ~DataCollector();//析构函数
    //声明一个成员函数，用于启动数据采集循环，返回一个布尔值表示启动是否成功。
    bool DataCollectorLoopStart(void );

private:
    //声明一个std::unique_ptr 智能指针，用于管理 PerceptionDeviceManager 对象的生命周期。  感知设备的管理
    std::unique_ptr<PerceptionDeviceManager> m_PDmanager;
    //声明一个std::unique_ptr 智能指针，用于管理 CameraThreadManager 对象的生命周期。  相机线程的管理
    std::unique_ptr<CameraThreadManager> m_threadManager;

};


#endif // DATA_COLLECTOR_H