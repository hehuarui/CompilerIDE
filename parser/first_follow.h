/**
 * @file first_follow.h
 * @brief First集和Follow集计算器头文件
 * @version 1.0.0
 * @author 何华锐
 * @date 2025年11月
 */

#ifndef FIRST_FOLLOW_H
#define FIRST_FOLLOW_H

#include <QObject>
#include "common/types.h"

/**
 * @class FirstFollowCalculator
 * @brief First集和Follow集计算器类
 */
class FirstFollowCalculator : public QObject
{
    Q_OBJECT

public:
    explicit FirstFollowCalculator(QObject *parent = nullptr);
    
    /**
     * @brief 计算First集和Follow集
     * @param productions 产生式列表
     */
    void compute(const QVector<Production>& productions);
    
    /**
     * @brief 获取First集
     */
    QMap<QString, QSet<QString>> getFirstSets() const { return m_firstSets; }
    
    /**
     * @brief 获取Follow集
     */
    QMap<QString, QSet<QString>> getFollowSets() const { return m_followSets; }
    
    /**
     * @brief 计算符号串的First集
     * @param symbols 符号串
     * @return First集
     */
    QSet<QString> computeFirstOfString(const QVector<GrammarSymbol>& symbols);

private:
    QVector<Production> m_productions;
    QMap<QString, QSet<QString>> m_firstSets;
    QMap<QString, QSet<QString>> m_followSets;
    QSet<QString> m_nonTerminals;
    QSet<QString> m_terminals;
    QString m_startSymbol;
    
    /**
     * @brief 计算所有First集
     */
    void computeFirstSets();
    
    /**
     * @brief 计算所有Follow集
     */
    void computeFollowSets();
    
    /**
     * @brief 计算单个符号的First集
     */
    QSet<QString> computeFirst(const QString& symbol);
};

#endif // FIRST_FOLLOW_H
