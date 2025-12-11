/**
 * @file file_utils.h
 * @brief 文件工具类头文件
 * @version 1.0.0
 * @author 何华锐
 * @date 2025年11月
 */

#ifndef FILE_UTILS_H
#define FILE_UTILS_H

#include <QString>

/**
 * @class FileUtils
 * @brief 文件操作工具类
 */
class FileUtils
{
public:
    /**
     * @brief 读取文件内容
     * @param filePath 文件路径
     * @return 文件内容
     */
    static QString readFile(const QString& filePath);
    
    /**
     * @brief 写入文件
     * @param filePath 文件路径
     * @param content 内容
     * @return 是否成功
     */
    static bool writeFile(const QString& filePath, const QString& content);
};

#endif // FILE_UTILS_H
