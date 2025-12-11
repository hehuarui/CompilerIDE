/**
 * @file lr1_dfa.cpp
 * @brief LR(1) DFA构建器实现
 * @version 1.0.0
 * @author 何华锐
 * @date 2025年11月
 */

#include "lr1_dfa.h"
#include <QQueue>
#include <QStack>

LR1DFABuilder::LR1DFABuilder(QObject *parent) : QObject(parent)
{
}

// 辅助函数：将QSet<LR1Item>转换为字符串键
static QString lr1SetToKey(const QSet<LR1Item>& s) {
    QList<LR1Item> list = s.values();
    std::sort(list.begin(), list.end());
    QStringList strList;
    for (const LR1Item& item : list) {
        strList << QString("%1:%2:%3").arg(item.productionId).arg(item.dotPos).arg(item.lookahead);
    }
    return strList.join(";");
}

QVector<LR1State> LR1DFABuilder::build(const QVector<Production>& productions,
                                        const QMap<QString, QSet<QString>>& firstSets)
{
    m_productions = productions;
    m_firstSets = firstSets;
    QVector<LR1State> states;
    
    if (productions.isEmpty()) return states;
    
    // 初始项目：[S' -> .S, $]
    QSet<LR1Item> startItems;
    startItems.insert(LR1Item(0, 0, "$"));
    
    QSet<LR1Item> startClosure = closure(startItems);
    
    // 状态映射（使用字符串键）
    QMap<QString, int> stateMap;
    QQueue<QSet<LR1Item>> workList;
    
    stateMap[lr1SetToKey(startClosure)] = 0;
    workList.enqueue(startClosure);
    
    LR1State startState(0);
    startState.items = startClosure;
    states.append(startState);
    
    // 构建DFA
    while (!workList.isEmpty()) {
        QSet<LR1Item> current = workList.dequeue();
        int currentId = stateMap[lr1SetToKey(current)];
        
        // 收集所有可能的转换符号
        QSet<QString> symbols;
        for (const LR1Item& item : current) {
            QString sym = getSymbolAfterDot(item);
            if (!sym.isEmpty()) {
                symbols.insert(sym);
            }
        }
        
        // 对每个符号计算GOTO
        for (const QString& symbol : symbols) {
            QSet<LR1Item> nextItems = goTo(current, symbol);
            if (nextItems.isEmpty()) continue;
            
            QSet<LR1Item> nextClosure = closure(nextItems);
            QString nextKey = lr1SetToKey(nextClosure);
            
            int targetId;
            if (!stateMap.contains(nextKey)) {
                targetId = states.size();
                stateMap[nextKey] = targetId;
                workList.enqueue(nextClosure);
                
                LR1State newState(targetId);
                newState.items = nextClosure;
                states.append(newState);
            } else {
                targetId = stateMap[nextKey];
            }
            
            states[currentId].transitions[symbol] = targetId;
        }
    }
    
    return states;
}

QSet<LR1Item> LR1DFABuilder::closure(const QSet<LR1Item>& items)
{
    QSet<LR1Item> result = items;
    QQueue<LR1Item> workList;
    
    for (const LR1Item& item : items) {
        workList.enqueue(item);
    }
    
    while (!workList.isEmpty()) {
        LR1Item item = workList.dequeue();
        
        if (item.productionId < 0 || item.productionId >= m_productions.size()) continue;
        
        const Production& prod = m_productions[item.productionId];
        
        if (item.dotPos >= prod.right.size()) continue;
        
        QString B = prod.right[item.dotPos].name;
        
        // 如果B是非终结符
        bool isNonTerminal = false;
        for (const Production& p : m_productions) {
            if (p.left.name == B) {
                isNonTerminal = true;
                break;
            }
        }
        
        if (!isNonTerminal) continue;
        
        // 计算βa的First集
        QVector<GrammarSymbol> betaA;
        for (int i = item.dotPos + 1; i < prod.right.size(); ++i) {
            betaA.append(prod.right[i]);
        }
        // 添加向前看符号
        betaA.append(GrammarSymbol(item.lookahead, true));
        
        QSet<QString> firstBetaA = computeFirst(betaA);
        
        // 对B的每个产生式
        for (int i = 0; i < m_productions.size(); ++i) {
            if (m_productions[i].left.name == B) {
                for (const QString& b : firstBetaA) {
                    if (b != "#") {
                        LR1Item newItem(i, 0, b);
                        if (!result.contains(newItem)) {
                            result.insert(newItem);
                            workList.enqueue(newItem);
                        }
                    }
                }
            }
        }
    }
    
    return result;
}

QSet<LR1Item> LR1DFABuilder::goTo(const QSet<LR1Item>& items, const QString& symbol)
{
    QSet<LR1Item> result;
    
    for (const LR1Item& item : items) {
        QString sym = getSymbolAfterDot(item);
        if (sym == symbol) {
            result.insert(LR1Item(item.productionId, item.dotPos + 1, item.lookahead));
        }
    }
    
    return result;
}

QString LR1DFABuilder::getSymbolAfterDot(const LR1Item& item)
{
    if (item.productionId < 0 || item.productionId >= m_productions.size()) {
        return QString();
    }
    
    const Production& prod = m_productions[item.productionId];
    if (item.dotPos >= prod.right.size()) {
        return QString();
    }
    
    return prod.right[item.dotPos].name;
}

QSet<QString> LR1DFABuilder::computeFirst(const QVector<GrammarSymbol>& symbols)
{
    QSet<QString> result;
    
    if (symbols.isEmpty()) {
        result.insert("#");
        return result;
    }
    
    bool allCanBeEmpty = true;
    
    for (const GrammarSymbol& sym : symbols) {
        if (sym.isTerminal) {
            result.insert(sym.name);
            allCanBeEmpty = false;
            break;
        } else {
            QSet<QString> symFirst = m_firstSets.value(sym.name);
            
            for (const QString& s : symFirst) {
                if (s != "#") {
                    result.insert(s);
                }
            }
            
            if (!symFirst.contains("#")) {
                allCanBeEmpty = false;
                break;
            }
        }
    }
    
    if (allCanBeEmpty) {
        result.insert("#");
    }
    
    return result;
}

void LR1DFABuilder::buildParseTable(const QVector<LR1State>& states,
                                     const QVector<Production>& productions,
                                     QMap<QPair<int, QString>, LRAction>& actionTable,
                                     QMap<QPair<int, QString>, int>& gotoTable)
{
    actionTable.clear();
    gotoTable.clear();
    
    // 收集终结符和非终结符
    QSet<QString> terminals, nonTerminals;
    for (const Production& prod : productions) {
        nonTerminals.insert(prod.left.name);
        for (const GrammarSymbol& sym : prod.right) {
            if (sym.isTerminal) {
                terminals.insert(sym.name);
            } else {
                nonTerminals.insert(sym.name);
            }
        }
    }
    
    for (const LR1State& state : states) {
        for (const LR1Item& item : state.items) {
            if (item.productionId < 0 || item.productionId >= productions.size()) continue;
            
            const Production& prod = productions[item.productionId];
            
            if (item.dotPos < prod.right.size()) {
                // 点不在末尾
                QString symbol = prod.right[item.dotPos].name;
                
                if (terminals.contains(symbol) || symbol == "$") {
                    // 移进动作
                    if (state.transitions.contains(symbol)) {
                        QPair<int, QString> key(state.id, symbol);
                        actionTable[key] = LRAction(ActionType::SHIFT, state.transitions[symbol]);
                    }
                }
            } else {
                // 点在末尾，归约
                if (item.productionId == 0) {
                    // 接受
                    QPair<int, QString> key(state.id, "$");
                    actionTable[key] = LRAction(ActionType::ACCEPT);
                } else {
                    // 归约
                    QPair<int, QString> key(state.id, item.lookahead);
                    actionTable[key] = LRAction(ActionType::REDUCE, item.productionId);
                }
            }
        }
        
        // GOTO表
        for (auto it = state.transitions.begin(); it != state.transitions.end(); ++it) {
            if (nonTerminals.contains(it.key())) {
                QPair<int, QString> key(state.id, it.key());
                gotoTable[key] = it.value();
            }
        }
    }
}
