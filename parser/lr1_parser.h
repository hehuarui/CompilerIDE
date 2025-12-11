/**
 * @file lr1_parser.h
 * @brief LR(1)语法分析器头文件
 * @version 1.0.0
 * @author 何华锐
 * @date 2025年11月
 */

#ifndef LR1_PARSER_H
#define LR1_PARSER_H

#include <QObject>
#include "common/types.h"

/**
 * @class LR1Parser
 * @brief LR(1)语法分析器类
 */
class LR1Parser : public QObject
{
    Q_OBJECT

public:
    explicit LR1Parser(QObject *parent = nullptr);
    
    /**
     * @brief 设置分析表
     */
    void setParseTable(const QMap<QPair<int, QString>, LRAction>& actionTable,
                       const QMap<QPair<int, QString>, int>& gotoTable);
    
    /**
     * @brief 设置产生式
     */
    void setProductions(const QVector<Production>& productions);
    
    /**
     * @brief 进行语法分析
     * @param tokens 词法单元列表
     * @param steps 输出的分析步骤
     * @param tree 输出的语法树根节点
     * @return 是否分析成功
     */
    bool parse(const QVector<Token>& tokens,
               QVector<ParseStep>& steps,
               SyntaxTreeNodePtr& tree);

private:
    QMap<QPair<int, QString>, LRAction> m_actionTable;
    QMap<QPair<int, QString>, int> m_gotoTable;
    QVector<Production> m_productions;
    
    /**
     * @brief 获取Token对应的文法符号
     */
    QString getSymbolFromToken(const Token& token);
};

#endif // LR1_PARSER_H
