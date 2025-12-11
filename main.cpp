/**
 * @file main.cpp
 * @brief 程序入口文件
 * @version 1.0.0
 * @author 何华锐
 * @date 2025年11月
 * 
 * 版本历史:
 *   v1.0.0 - 初始版本
 * 
 * 功能说明:
 *   编译原理课程设计主程序入口
 *   包含词法分析器生成器和LR(1)语法分析器
 */

#include "mainwindow.h"
#include <QApplication>

/**
 * @brief 程序主入口函数
 * @param argc 命令行参数个数
 * @param argv 命令行参数数组
 * @return 程序退出码
 */
int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    
    // 设置应用程序信息
    QApplication::setApplicationName("编译原理课程设计");
    QApplication::setApplicationVersion("1.0.0");
    QApplication::setOrganizationName("CompilerProject");
    
    // 创建并显示主窗口
    MainWindow w;
    w.show();
    
    return a.exec();
}
