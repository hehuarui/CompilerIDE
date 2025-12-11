/**
 * @file dfa.h
 * @brief DFA构建器头文件
 * @version 1.0.0
 * @author 何华锐
 * @date 2025年11月
 * 
 * 功能说明:
 *   使用子集构造法将NFA转换为DFA
 */

#ifndef DFA_H
#define DFA_H

#include <QObject>
#include "common/types.h"

/**
 * @class DFABuilder
 * @brief DFA构建器类，使用子集构造法
 */
class DFABuilder : public QObject
{
    Q_OBJECT

public:
    explicit DFABuilder(QObject *parent = nullptr);
    
    /**
     * @brief 从NFA构建DFA
     * @param nfa 输入的NFA图
     * @return 构建的DFA图
     */
    DFAGraph build(const NFAGraph& nfa);

private:
    /**
     * @brief 计算ε闭包
     * @param nfa NFA图
     * @param states 状态集合
     * @return ε闭包
     */
    QSet<int> epsilonClosure(const NFAGraph& nfa, const QSet<int>& states);
    
    /**
     * @brief 计算move操作
     * @param nfa NFA图
     * @param states 状态集合
     * @param symbol 输入符号
     * @return 转换后的状态集合
     */
    QSet<int> move(const NFAGraph& nfa, const QSet<int>& states, QChar symbol);
    
    /**
     * @brief 检查状态集合是否包含接受状态
     * @param nfa NFA图
     * @param states 状态集合
     * @param tokenName 输出的单词名称
     * @param tokenCode 输出的单词编码
     * @return 是否为接受状态
     */
    bool isAcceptState(const NFAGraph& nfa, const QSet<int>& states,
                       QString& tokenName, int& tokenCode);
};

#endif // DFA_H
