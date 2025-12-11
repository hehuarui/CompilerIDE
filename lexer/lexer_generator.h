/**
 * @file lexer_generator.h
 * @brief 词法分析程序生成器头文件
 * @version 1.0.0
 * @author 何华锐
 * @date 2025年11月
 * 
 * 功能说明:
 *   将最小化DFA转换为C++词法分析程序
 */

#ifndef LEXER_GENERATOR_H
#define LEXER_GENERATOR_H

#include <QObject>
#include "common/types.h"

/**
 * @class LexerGenerator
 * @brief 词法分析程序生成器类
 */
class LexerGenerator : public QObject
{
    Q_OBJECT

public:
    explicit LexerGenerator(QObject *parent = nullptr);
    
    /**
     * @brief 生成C++词法分析程序代码
     * @param dfa 最小化DFA
     * @param regexDefs 正则表达式定义（用于获取单词信息）
     * @return 生成的C++代码
     */
    QString generate(const DFAGraph& dfa, const QVector<RegexDef>& regexDefs);
    
    /**
     * @brief 使用DFA进行词法分析（内置分析器）
     * @param dfa 最小化DFA
     * @param source 源程序
     * @return 词法单元列表
     */
    QVector<Token> analyze(const DFAGraph& dfa, const QString& source);

private:
    /**
     * @brief 生成状态转换表代码
     */
    QString generateTransitionTable(const DFAGraph& dfa);
    
    /**
     * @brief 生成接受状态信息代码
     */
    QString generateAcceptInfo(const DFAGraph& dfa);
    
    /**
     * @brief 生成主分析函数代码
     */
    QString generateMainFunction();
};

#endif // LEXER_GENERATOR_H
