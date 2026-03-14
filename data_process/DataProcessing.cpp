#include "DataProcessing.h"
#include "../shared/SharedQueue.h" // 假设 SharedQueue.h 包含在主项目中
#include <regex>
#include <iostream>
#include <sstream>


DataProcessing::DataProcessing() {}

DataProcessing::~DataProcessing() {}

std::unique_ptr<DataProcessing> DataProcessing::createNew()
{
    return std::make_unique<DataProcessing>();
}
/*
* 将传感器数据文件根据时间戳和传感器类型进行分类存储，并将处理后的文件夹路径推送到发送队列
一.持续循环，直到 cKeepRunning 变为 false。
    2.等待队列中有新的目录路径到来。
    3.从队列中取出一个传感器数据项。
    4.解析数据中的时间戳，生成时间窗口字符串和存储键值。
    5.根据时间窗口和传感器类型创建目标文件夹。
    6.将传感器数据文件移动到相应的目标文件夹。
    7.将处理后的文件夹路径推送到 processingToSendingQueue 队列，以供后续发送操作使用
*/
bool DataProcessing::processDirectories()
{
    while (cKeepRunning)
    {
        std::unique_lock<std::mutex> lock(captureToProcessingQueueMutex);//互斥锁进行加锁，保证线程安全

        // 等待新目录路径的到来 
        captureToProcessingQueueCondition.wait(lock, []
                                               { return !captureToProcessingQueue.empty() || !cKeepRunning; });

        if (!cKeepRunning && captureToProcessingQueue.empty())
        {
            return true; // 正常退出时返回true
        }

        // 从队列中获取目录路径
        SensorData tempData = captureToProcessingQueue.front();
        captureToProcessingQueue.pop();//将该数据项从队列中移除。
        lock.unlock();//释放互斥锁，允许其他线程访问队列。

        // 解析时间戳，假设时间戳格式为 "YYYY-MM-DD HH-MM-SS-sss"，便于分类
        std::string date = tempData.readable_timestamp.substr(0, 10); // "YYYY-MM-DD"
        std::string time = tempData.readable_timestamp.substr(11);    // "HH-MM-SS-sss"
        int milliseconds = std::stoi(time.substr(9, 3));
        int timeWindowIndex = milliseconds / TIME_WINDOW_MS * TIME_WINDOW_MS;//计算时间戳中的毫秒数，进而得到时间窗口索引。
        // 生成时间窗口字符串（例如 "HH-MM-SS-000"）
        std::string timeWindowStr = time.substr(0, 8) + "-" + std::to_string(timeWindowIndex).insert(0, 3 - std::to_string(timeWindowIndex).length(), '0');

        // 生成数据存储的键值（"YYYY-MM-DD HH-MM-SS-000"）
        std::string key = date + " " + timeWindowStr;

        // 创建目标文件夹并将文件移动到相应的文件夹
        std::string basePath = "Dataset/Car0001/" + date + "/" + timeWindowStr;
        // fs::create_directories(basePath);
        // 检查时间窗口文件夹是否存在，如果不存在则创建
        if (!fs::exists(basePath))
        {
            fs::create_directories(basePath);

            // 对每个传感器类型创建子文件夹（如果子文件夹不存在）
            // 这里假设传感器类型保存在tempData.sensor_type
            std::vector<std::string> sensorTypes = {"audio", "camera", "imu"}; // 假设有这些传感器类型，你可以根据实际情况替换
            for (const auto& sensorType : sensorTypes)
            {
                std::string sensorFolderPath = basePath + "/" + sensorType;
                if (!fs::exists(sensorFolderPath)) {
                    fs::create_directories(sensorFolderPath);
                }
            }
        }

        // 对每个传感器类型创建子文件夹并移动文件
        std::string sensorFolderPath = basePath + "/" + tempData.sensor_type;
        // fs::create_directories(sensorFolderPath);
        // 确保目标文件夹存在
        if (!fs::exists(sensorFolderPath)) {
            fs::create_directories(sensorFolderPath);
        }

        // 生成目标文件路径
        fs::path sourceFilePath(tempData.file_path);//源文件夹
        fs::path destinationFilePath = fs::path(sensorFolderPath) / sourceFilePath.filename();
        //尝试将源文件移动到目标文件夹，若出现异常则输出错误信息
        try {
            fs::rename(sourceFilePath, destinationFilePath);
            // std::cout << "Moved " << tempData.sensor_type << " file to " << destinationFilePath << "\n";
        } catch (const fs::filesystem_error &e) {
            std::cerr << "Error moving file: " << e.what() << "\n";
        }
        //  将对齐后的文件夹路径推送到发送队列
        {
             std::lock_guard<std::mutex> lock(processingToSendingQueueMutex);
             processingToSendingQueue.push(basePath);
             processingToSendingQueueCondition.notify_one();
        }
    }
    return true; // 处理正常完成，返回true
}
