/**
 * @file nfa.h
 * @brief NFA构建器头文件
 * @version 1.0.0
 * @author 何华锐
 * @date 2025年11月
 * 
 * 功能说明:
 *   使用Thompson构造法将正则表达式转换为NFA
 */

#ifndef NFA_H
#define NFA_H

#include <QObject>
#include <QString>
#include <QStack>
#include "common/types.h"

/**
 * @class NFABuilder
 * @brief NFA构建器类，使用Thompson构造法
 */
class NFABuilder : public QObject
{
    Q_OBJECT

public:
    explicit NFABuilder(QObject *parent = nullptr);
    
    /**
     * @brief 设置字符类定义
     * @param charClasses 字符类映射
     */
    void setCharClasses(const QMap<QString, CharClass>& charClasses);
    
    /**
     * @brief 从正则表达式定义列表构建合并的NFA
     * @param regexDefs 正则表达式定义列表
     * @return 构建的NFA图
     */
    NFAGraph build(const QVector<RegexDef>& regexDefs);
    
    /**
     * @brief 从单个正则表达式构建NFA
     * @param pattern 正则表达式模式
     * @param tokenName 单词名称
     * @param tokenCode 单词编码
     * @return 构建的NFA图
     */
    NFAGraph buildSingle(const QString& pattern, 
                         const QString& tokenName, 
                         int tokenCode);

private:
    int m_stateCounter;  // 状态计数器
    QMap<QString, CharClass> m_charClasses;  // 字符类定义
    
    /**
     * @brief 创建新状态
     * @return 新状态ID
     */
    int newState();
    
    /**
     * @brief 将正则表达式转换为后缀表达式
     * @param pattern 中缀正则表达式
     * @return 后缀表达式
     */
    QString toPostfix(const QString& pattern);
    
    /**
     * @brief 添加显式连接符
     * @param pattern 原始模式
     * @return 添加连接符后的模式
     */
    QString addConcatOperator(const QString& pattern);
    
    /**
     * @brief 获取运算符优先级
     * @param op 运算符
     * @return 优先级值
     */
    int precedence(QChar op);
    
    /**
     * @brief 构建单字符NFA
     */
    NFAGraph buildChar(QChar c);
    
    /**
     * @brief 构建字符类NFA（如letter, digit）
     * @param className 字符类名称
     */
    NFAGraph buildCharClass(const QString& className);
    
    /**
     * @brief 构建连接NFA
     */
    NFAGraph buildConcat(NFAGraph& a, NFAGraph& b);
    
    /**
     * @brief 构建选择NFA
     */
    NFAGraph buildUnion(NFAGraph& a, NFAGraph& b);
    
    /**
     * @brief 构建闭包NFA
     */
    NFAGraph buildClosure(NFAGraph& a);
    
    /**
     * @brief 构建正闭包NFA
     */
    NFAGraph buildPositiveClosure(NFAGraph& a);
    
    /**
     * @brief 构建可选NFA
     */
    NFAGraph buildOptional(NFAGraph& a);
    
    /**
     * @brief 合并多个NFA
     */
    NFAGraph mergeNFAs(QVector<NFAGraph>& nfas);
    
    /**
     * @brief 按顶层选择符(|)拆分正则表达式
     * @param pattern 正则表达式模式
     * @return 拆分后的子表达式列表
     * @note 会正确处理括号嵌套，避免错误拆分
     */
    QStringList splitByTopLevelOr(const QString& pattern);
    
    /**
     * @brief 构建多Token的NFA（处理S后缀）
     * @param def 正则表达式定义
     * @return 构建的NFA图列表
     */
    QVector<NFAGraph> buildMultiToken(const RegexDef& def);
};

#endif // NFA_H
