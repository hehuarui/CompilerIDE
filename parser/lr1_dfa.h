/**
 * @file lr1_dfa.h
 * @brief LR(1) DFA构建器头文件
 * @version 1.0.0
 * @author 何华锐
 * @date 2025年11月
 */

#ifndef LR1_DFA_H
#define LR1_DFA_H

#include <QObject>
#include "common/types.h"

/**
 * @class LR1DFABuilder
 * @brief LR(1) DFA构建器类
 */
class LR1DFABuilder : public QObject
{
    Q_OBJECT

public:
    explicit LR1DFABuilder(QObject *parent = nullptr);
    
    /**
     * @brief 构建LR(1) DFA
     * @param productions 产生式列表
     * @param firstSets First集
     * @return LR(1)状态列表
     */
    QVector<LR1State> build(const QVector<Production>& productions,
                            const QMap<QString, QSet<QString>>& firstSets);
    
    /**
     * @brief 构建LR(1)分析表
     * @param states LR(1)状态列表
     * @param productions 产生式列表
     * @param actionTable 输出的ACTION表
     * @param gotoTable 输出的GOTO表
     */
    void buildParseTable(const QVector<LR1State>& states,
                         const QVector<Production>& productions,
                         QMap<QPair<int, QString>, LRAction>& actionTable,
                         QMap<QPair<int, QString>, int>& gotoTable);

private:
    QVector<Production> m_productions;
    QMap<QString, QSet<QString>> m_firstSets;
    
    /**
     * @brief 计算LR(1)项目集闭包
     */
    QSet<LR1Item> closure(const QSet<LR1Item>& items);
    
    /**
     * @brief 计算GOTO函数
     */
    QSet<LR1Item> goTo(const QSet<LR1Item>& items, const QString& symbol);
    
    /**
     * @brief 获取点后面的符号
     */
    QString getSymbolAfterDot(const LR1Item& item);
    
    /**
     * @brief 计算符号串的First集
     */
    QSet<QString> computeFirst(const QVector<GrammarSymbol>& symbols);
};

#endif // LR1_DFA_H
