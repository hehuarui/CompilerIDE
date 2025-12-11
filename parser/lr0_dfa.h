/**
 * @file lr0_dfa.h
 * @brief LR(0) DFA构建器头文件
 * @version 1.0.0
 * @author 何华锐
 * @date 2025年11月
 */

#ifndef LR0_DFA_H
#define LR0_DFA_H

#include <QObject>
#include "common/types.h"

/**
 * @class LR0DFABuilder
 * @brief LR(0) DFA构建器类
 */
class LR0DFABuilder : public QObject
{
    Q_OBJECT

public:
    explicit LR0DFABuilder(QObject *parent = nullptr);
    
    /**
     * @brief 构建LR(0) DFA
     * @param productions 产生式列表
     * @return LR(0)状态列表
     */
    QVector<LR0State> build(const QVector<Production>& productions);
    
    /**
     * @brief 检查是否为SLR(1)文法
     * @param states LR(0)状态列表
     * @param productions 产生式列表
     * @param followSets Follow集
     * @param result 输出的检查结果说明
     * @return 是否为SLR(1)文法
     */
    bool checkSLR1(const QVector<LR0State>& states,
                   const QVector<Production>& productions,
                   const QMap<QString, QSet<QString>>& followSets,
                   QString& result);

private:
    QVector<Production> m_productions;
    
    /**
     * @brief 计算项目集闭包
     * @param items 初始项目集
     * @return 闭包
     */
    QSet<LR0Item> closure(const QSet<LR0Item>& items);
    
    /**
     * @brief 计算GOTO函数
     * @param items 项目集
     * @param symbol 文法符号
     * @return 转换后的项目集
     */
    QSet<LR0Item> goTo(const QSet<LR0Item>& items, const QString& symbol);
    
    /**
     * @brief 获取点后面的符号
     * @param item 项目
     * @return 符号名称，如果点在末尾返回空
     */
    QString getSymbolAfterDot(const LR0Item& item);
};

#endif // LR0_DFA_H
