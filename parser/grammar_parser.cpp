/**
 * @file grammar_parser.cpp
 * @brief 文法解析器实现 (修正多行解析与空产生式支持)
 * @version 1.0.2
 * @author 何华锐
 * @date 2025年11月
 */

#include "grammar_parser.h"
#include <QRegularExpression>
#include <QDebug>

GrammarParser::GrammarParser(QObject *parent) : QObject(parent)
{
}

QVector<Production> GrammarParser::parse(const QString& text)
{
    QVector<Production> productions;
    m_nonTerminals.clear();
    m_terminals.clear();
    m_startSymbol.clear();

    int nextId = 0;
    QStringList rawLines = text.split('\n', Qt::SkipEmptyParts);
    QStringList mergedLines;
    QString currentRuleBuffer;

    // --- 第一步：预处理，合并多行产生式 ---
    for (const QString& rawLine : rawLines) {
        QString trimmed = rawLine.trimmed();

        // 跳过空行
        if (trimmed.isEmpty()) continue;

        // 处理注释：
        // 1. "//" 开头的是注释
        // 2. "#" 开头但长度大于1的（如 # Mini-C）是注释
        // 3. 只有单独的 "#" 是空串符号，必须保留
        if (trimmed.startsWith("//")) continue;
        if (trimmed.startsWith("#") && trimmed.length() > 1 && trimmed != "#") continue;

        // 检查是否是新的一条规则（包含 ->）
        if (trimmed.contains("->")) {
            // 如果缓冲区有上一条规则，先保存
            if (!currentRuleBuffer.isEmpty()) {
                mergedLines.append(currentRuleBuffer);
            }
            currentRuleBuffer = trimmed;
        } else {
            // 如果没有 ->，说明是上一条规则的换行（或者是单独的 #）
            // 将其拼接到上一条规则后面，用空格隔开
            if (!currentRuleBuffer.isEmpty()) {
                currentRuleBuffer += " " + trimmed;
            }
        }
    }
    // 保存最后一条规则
    if (!currentRuleBuffer.isEmpty()) {
        mergedLines.append(currentRuleBuffer);
    }

    // --- 第二步：收集所有非终结符（产生式左部） ---
    for (const QString& line : mergedLines) {
        int arrowPos = line.indexOf("->");
        if (arrowPos > 0) {
            QString left = line.left(arrowPos).trimmed();
            m_nonTerminals.insert(left);

            if (m_startSymbol.isEmpty()) {
                m_startSymbol = left;
            }
        }
    }

    // 添加增广文法的开始符号
    Production augmented;
    augmented.id = nextId++;
    augmented.left = GrammarSymbol(m_startSymbol + "'", false);
    augmented.right.append(GrammarSymbol(m_startSymbol, false));
    productions.append(augmented);
    m_nonTerminals.insert(m_startSymbol + "'");

    // --- 第三步：解析所有产生式 ---
    for (const QString& line : mergedLines) {
        parseLine(line, productions, nextId);
    }

    // 收集终结符
    for (const Production& prod : productions) {
        for (const GrammarSymbol& sym : prod.right) {
            if (sym.isTerminal && sym.name != "#") {
                m_terminals.insert(sym.name);
            }
        }
    }

    return productions;
}

void GrammarParser::parseLine(const QString& line, QVector<Production>& productions, int& nextId)
{
    int arrowPos = line.indexOf("->");
    if (arrowPos <= 0) return;

    QString leftStr = line.left(arrowPos).trimmed();
    QString rightStr = line.mid(arrowPos + 2).trimmed();

    GrammarSymbol left(leftStr, false);  // 左部一定是非终结符

    // 处理多个候选式（用|分隔）
    QStringList alternatives = rightStr.split('|');

    for (const QString& alt : alternatives) {
        Production prod;
        prod.id = nextId++;
        prod.left = left;
        prod.right = parseRight(alt.trimmed());

        // 【关键修改】
        // 即使 prod.right 为空（表示 Epsilon 产生式），也必须添加到产生式列表中！
        // 之前的代码 if (!prod.right.isEmpty()) 导致了空产生式丢失。
        productions.append(prod);
    }
}

QVector<GrammarSymbol> GrammarParser::parseRight(const QString& rightStr)
{
    QVector<GrammarSymbol> symbols;

    if (rightStr.isEmpty()) {
        return symbols;
    }

    // 按空格分割
    QString str = rightStr.trimmed();

    // 始终按空格分割（文法格式要求符号之间用空格分隔）
    QStringList parts = str.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    for (const QString& part : parts) {
        if (part == "#") {
            // 空串，不添加任何符号，返回空列表表示 Epsilon
            continue;
        }
        bool terminal = isTerminal(part);
        symbols.append(GrammarSymbol(part, terminal));
    }

    return symbols;
}

bool GrammarParser::isTerminal(const QString& symbol)
{
    // 如果在非终结符集合中，则不是终结符
    if (m_nonTerminals.contains(symbol)) {
        return false;
    }

    // 否则是终结符
    return true;
}
