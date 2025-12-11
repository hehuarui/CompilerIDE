/**
 * @file grammar_parser.h
 * @brief 文法解析器头文件
 * @version 1.0.0
 * @author 何华锐
 * @date 2025年11月
 * 
 * 功能说明:
 *   解析BNF文法定义
 */

#ifndef GRAMMAR_PARSER_H
#define GRAMMAR_PARSER_H

#include <QObject>
#include "common/types.h"

/**
 * @class GrammarParser
 * @brief 文法解析器类
 */
class GrammarParser : public QObject
{
    Q_OBJECT

public:
    explicit GrammarParser(QObject *parent = nullptr);
    
    /**
     * @brief 解析BNF文法文本
     * @param text 输入文本
     * @return 产生式列表
     */
    QVector<Production> parse(const QString& text);
    
    /**
     * @brief 获取所有非终结符
     */
    QSet<QString> getNonTerminals() const { return m_nonTerminals; }
    
    /**
     * @brief 获取所有终结符
     */
    QSet<QString> getTerminals() const { return m_terminals; }
    
    /**
     * @brief 获取开始符号
     */
    QString getStartSymbol() const { return m_startSymbol; }

private:
    QSet<QString> m_nonTerminals;   // 非终结符集合
    QSet<QString> m_terminals;      // 终结符集合
    QString m_startSymbol;          // 开始符号
    
    /**
     * @brief 解析单条产生式
     * @param line 输入行
     * @param productions 输出的产生式列表
     * @param nextId 下一个产生式ID
     */
    void parseLine(const QString& line, QVector<Production>& productions, int& nextId);
    
    /**
     * @brief 解析产生式右部
     * @param rightStr 右部字符串
     * @return 符号列表
     */
    QVector<GrammarSymbol> parseRight(const QString& rightStr);
    
    /**
     * @brief 判断符号是否为终结符
     */
    bool isTerminal(const QString& symbol);
};

#endif // GRAMMAR_PARSER_H
