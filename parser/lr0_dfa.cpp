/**
 * @file lr0_dfa.cpp
 * @brief LR(0) DFA构建器实现
 * @version 1.0.0
 * @author 何华锐
 * @date 2025年11月
 */

#include "lr0_dfa.h"
#include <QQueue>
#include <QStack>

LR0DFABuilder::LR0DFABuilder(QObject *parent) : QObject(parent)
{
}

// 辅助函数：将QSet<LR0Item>转换为字符串键
static QString lr0SetToKey(const QSet<LR0Item>& s) {
    QList<LR0Item> list = s.values();
    std::sort(list.begin(), list.end());
    QStringList strList;
    for (const LR0Item& item : list) {
        strList << QString("%1:%2").arg(item.productionId).arg(item.dotPos);
    }
    return strList.join(";");
}

QVector<LR0State> LR0DFABuilder::build(const QVector<Production>& productions)
{
    m_productions = productions;
    QVector<LR0State> states;
    
    if (productions.isEmpty()) return states;
    
    // 初始项目：S' -> .S
    QSet<LR0Item> startItems;
    startItems.insert(LR0Item(0, 0));  // 增广文法的第一条产生式
    
    QSet<LR0Item> startClosure = closure(startItems);
    
    // 状态映射（使用字符串键）
    QMap<QString, int> stateMap;
    QQueue<QSet<LR0Item>> workList;
    
    stateMap[lr0SetToKey(startClosure)] = 0;
    workList.enqueue(startClosure);
    
    LR0State startState(0);
    startState.items = startClosure;
    states.append(startState);
    
    // 构建DFA
    while (!workList.isEmpty()) {
        QSet<LR0Item> current = workList.dequeue();
        int currentId = stateMap[lr0SetToKey(current)];
        
        // 收集所有可能的转换符号
        QSet<QString> symbols;
        for (const LR0Item& item : current) {
            QString sym = getSymbolAfterDot(item);
            if (!sym.isEmpty()) {
                symbols.insert(sym);
            }
        }
        
        // 对每个符号计算GOTO
        for (const QString& symbol : symbols) {
            QSet<LR0Item> nextItems = goTo(current, symbol);
            if (nextItems.isEmpty()) continue;
            
            QSet<LR0Item> nextClosure = closure(nextItems);
            QString nextKey = lr0SetToKey(nextClosure);
            
            int targetId;
            if (!stateMap.contains(nextKey)) {
                targetId = states.size();
                stateMap[nextKey] = targetId;
                workList.enqueue(nextClosure);
                
                LR0State newState(targetId);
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

QSet<LR0Item> LR0DFABuilder::closure(const QSet<LR0Item>& items)
{
    QSet<LR0Item> result = items;
    QQueue<LR0Item> workList;
    
    for (const LR0Item& item : items) {
        workList.enqueue(item);
    }
    
    while (!workList.isEmpty()) {
        LR0Item item = workList.dequeue();
        QString symbol = getSymbolAfterDot(item);
        
        if (symbol.isEmpty()) continue;
        
        // 如果点后面是非终结符，添加该非终结符的所有产生式
        for (int i = 0; i < m_productions.size(); ++i) {
            if (m_productions[i].left.name == symbol) {
                LR0Item newItem(i, 0);
                if (!result.contains(newItem)) {
                    result.insert(newItem);
                    workList.enqueue(newItem);
                }
            }
        }
    }
    
    return result;
}

QSet<LR0Item> LR0DFABuilder::goTo(const QSet<LR0Item>& items, const QString& symbol)
{
    QSet<LR0Item> result;
    
    for (const LR0Item& item : items) {
        QString sym = getSymbolAfterDot(item);
        if (sym == symbol) {
            result.insert(LR0Item(item.productionId, item.dotPos + 1));
        }
    }
    
    return result;
}

QString LR0DFABuilder::getSymbolAfterDot(const LR0Item& item)
{
    if (item.productionId < 0 || item.productionId >= m_productions.size()) {
        return QString();
    }
    
    const Production& prod = m_productions[item.productionId];
    if (item.dotPos >= prod.right.size()) {
        return QString();  // 点在末尾
    }
    
    return prod.right[item.dotPos].name;
}

/**
 * @brief 将产生式格式化为字符串
 */
static QString formatProduction(const Production& prod) {
    QString result = prod.left.name + " → ";
    if (prod.right.isEmpty()) {
        result += "ε";
    } else {
        QStringList rightParts;
        for (const GrammarSymbol& sym : prod.right) {
            rightParts << sym.name;
        }
        result += rightParts.join(" ");
    }
    return result;
}

/**
 * @brief 将LR(0)项目格式化为字符串
 */
static QString formatItem(const LR0Item& item, const QVector<Production>& productions) {
    if (item.productionId < 0 || item.productionId >= productions.size()) {
        return QString();
    }
    
    const Production& prod = productions[item.productionId];
    QString result = prod.left.name + " → ";
    
    for (int i = 0; i < prod.right.size(); ++i) {
        if (i == item.dotPos) result += "• ";
        result += prod.right[i].name + " ";
    }
    if (item.dotPos >= prod.right.size()) {
        result += "•";
    }
    
    return result.trimmed();
}

bool LR0DFABuilder::checkSLR1(const QVector<LR0State>& states,
                              const QVector<Production>& productions,
                              const QMap<QString, QSet<QString>>& followSets,
                              QString& result)
{
    result.clear();
    bool isSLR1 = true;
    int conflictCount = 0;
    
    for (const LR0State& state : states) {
        // 收集移进项目和归约项目的详细信息
        QMap<QString, QVector<LR0Item>> shiftItems;  // 符号 -> 移进项目列表
        QVector<QPair<int, LR0Item>> reduceItems;    // (产生式ID, 项目)
        
        for (const LR0Item& item : state.items) {
            if (item.productionId < 0 || item.productionId >= productions.size()) continue;
            
            const Production& prod = productions[item.productionId];
            
            if (item.dotPos >= prod.right.size()) {
                // 归约项目（点在末尾）
                reduceItems.append(qMakePair(item.productionId, item));
            } else {
                // 移进项目
                if (prod.right[item.dotPos].isTerminal) {
                    QString sym = prod.right[item.dotPos].name;
                    shiftItems[sym].append(item);
                }
            }
        }
        
        // 检查移进-归约冲突
        for (const auto& reducePair : reduceItems) {
            int prodId = reducePair.first;
            const LR0Item& reduceItem = reducePair.second;
            const Production& reduceProd = productions[prodId];
            QSet<QString> follow = followSets.value(reduceProd.left.name);
            
            for (const QString& sym : follow) {
                if (shiftItems.contains(sym)) {
                    conflictCount++;
                    result += QString("═══════════════════════════════════════════\n");
                    result += QString("【冲突 #%1】移进-归约冲突\n").arg(conflictCount);
                    result += QString("═══════════════════════════════════════════\n\n");
                    
                    result += QString("▶ 状态 ID: %1\n\n").arg(state.id);
                    
                    // 显示该状态的项目集
                    result += QString("▶ 该状态的项目集:\n");
                    for (const LR0Item& item : state.items) {
                        result += QString("    %1\n").arg(formatItem(item, productions));
                    }
                    result += "\n";
                    
                    result += QString("▶ 冲突输入符号: '%1'\n\n").arg(sym);
                    
                    result += QString("▶ 冲突详情:\n");
                    result += QString("  【移进动作】\n");
                    for (const LR0Item& shiftItem : shiftItems[sym]) {
                        result += QString("    项目: %1\n").arg(formatItem(shiftItem, productions));
                        result += QString("    动作: 读入 '%1' 后移进到下一状态\n").arg(sym);
                    }
                    result += "\n";
                    
                    result += QString("  【归约动作】\n");
                    result += QString("    项目: %1\n").arg(formatItem(reduceItem, productions));
                    result += QString("    产生式 #%1: %2\n").arg(prodId).arg(formatProduction(reduceProd));
                    result += QString("    动作: 遇到 '%1' 时按此产生式归约\n").arg(sym);
                    result += QString("    原因: '%1' ∈ FOLLOW(%2) = { %3 }\n\n")
                              .arg(sym)
                              .arg(reduceProd.left.name)
                              .arg(follow.values().join(", "));
                    
                    isSLR1 = false;
                }
            }
        }
        
        // 检查归约-归约冲突
        for (int i = 0; i < reduceItems.size(); ++i) {
            for (int j = i + 1; j < reduceItems.size(); ++j) {
                int prodId1 = reduceItems[i].first;
                int prodId2 = reduceItems[j].first;
                const LR0Item& item1 = reduceItems[i].second;
                const LR0Item& item2 = reduceItems[j].second;
                const Production& prod1 = productions[prodId1];
                const Production& prod2 = productions[prodId2];
                
                QSet<QString> follow1 = followSets.value(prod1.left.name);
                QSet<QString> follow2 = followSets.value(prod2.left.name);
                
                QSet<QString> intersection = follow1 & follow2;
                if (!intersection.isEmpty()) {
                    conflictCount++;
                    result += QString("═══════════════════════════════════════════\n");
                    result += QString("【冲突 #%1】归约-归约冲突\n").arg(conflictCount);
                    result += QString("═══════════════════════════════════════════\n\n");
                    
                    result += QString("▶ 状态 ID: %1\n\n").arg(state.id);
                    
                    // 显示该状态的项目集
                    result += QString("▶ 该状态的项目集:\n");
                    for (const LR0Item& item : state.items) {
                        result += QString("    %1\n").arg(formatItem(item, productions));
                    }
                    result += "\n";
                    
                    QStringList conflictSyms = intersection.values();
                    std::sort(conflictSyms.begin(), conflictSyms.end());
                    result += QString("▶ 冲突输入符号: { %1 }\n\n").arg(conflictSyms.join(", "));
                    
                    result += QString("▶ 冲突详情:\n");
                    result += QString("  【归约动作 1】\n");
                    result += QString("    项目: %1\n").arg(formatItem(item1, productions));
                    result += QString("    产生式 #%1: %2\n").arg(prodId1).arg(formatProduction(prod1));
                    result += QString("    FOLLOW(%1) = { %2 }\n\n")
                              .arg(prod1.left.name)
                              .arg(follow1.values().join(", "));
                    
                    result += QString("  【归约动作 2】\n");
                    result += QString("    项目: %1\n").arg(formatItem(item2, productions));
                    result += QString("    产生式 #%1: %2\n").arg(prodId2).arg(formatProduction(prod2));
                    result += QString("    FOLLOW(%1) = { %2 }\n\n")
                              .arg(prod2.left.name)
                              .arg(follow2.values().join(", "));
                    
                    result += QString("  【冲突原因】\n");
                    result += QString("    两个产生式的FOLLOW集有交集: { %1 }\n")
                              .arg(conflictSyms.join(", "));
                    result += QString("    遇到这些符号时无法确定使用哪条产生式归约\n\n");
                    
                    isSLR1 = false;
                }
            }
        }
    }
    
    if (isSLR1) {
        result = "═══════════════════════════════════════════\n";
        result += "✓ 该文法是 SLR(1) 文法\n";
        result += "═══════════════════════════════════════════\n\n";
        result += "分析结果:\n";
        result += QString("  • 共检查 %1 个状态\n").arg(states.size());
        result += "  • 未发现移进-归约冲突\n";
        result += "  • 未发现归约-归约冲突\n\n";
        result += "该文法可以使用 SLR(1) 分析方法进行语法分析。\n";
    } else {
        QString header = "═══════════════════════════════════════════\n";
        header += "✗ 该文法不是 SLR(1) 文法\n";
        header += "═══════════════════════════════════════════\n\n";
        header += QString("共发现 %1 个冲突:\n\n").arg(conflictCount);
        result = header + result;
    }
    
    return isSLR1;
}
