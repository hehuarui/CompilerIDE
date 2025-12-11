/**
 * @file dfa_minimizer.h
 * @brief DFA最小化器头文件
 * @version 1.0.0
 * @author 何华锐
 * @date 2025年11月
 * 
 * 功能说明:
 *   使用Hopcroft算法最小化DFA
 */

#ifndef DFA_MINIMIZER_H
#define DFA_MINIMIZER_H

#include <QObject>
#include "common/types.h"

/**
 * @class DFAMinimizer
 * @brief DFA最小化器类
 */
class DFAMinimizer : public QObject
{
    Q_OBJECT

public:
    explicit DFAMinimizer(QObject *parent = nullptr);
    
    /**
     * @brief 最小化DFA
     * @param dfa 输入的DFA图
     * @return 最小化后的DFA图
     */
    DFAGraph minimize(const DFAGraph& dfa);

private:
    /**
     * @brief 初始划分：接受状态和非接受状态
     * @param dfa DFA图
     * @return 初始划分
     */
    QVector<QSet<int>> initialPartition(const DFAGraph& dfa);
    
    /**
     * @brief 细化划分
     * @param dfa DFA图
     * @param partition 当前划分
     * @return 是否有变化
     */
    bool refinePartition(const DFAGraph& dfa, QVector<QSet<int>>& partition);
    
    /**
     * @brief 查找状态所属的组
     * @param partition 划分
     * @param state 状态ID
     * @return 组索引
     */
    int findGroup(const QVector<QSet<int>>& partition, int state);
};

#endif // DFA_MINIMIZER_H
