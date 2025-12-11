/**
 * @file first_follow.cpp
 * @brief First集和Follow集计算器实现
 * @version 1.0.0
 * @author 何华锐
 * @date 2025年11月
 */

#include "first_follow.h"

FirstFollowCalculator::FirstFollowCalculator(QObject *parent) : QObject(parent)
{
}

void FirstFollowCalculator::compute(const QVector<Production>& productions)
{
    m_productions = productions;
    m_firstSets.clear();
    m_followSets.clear();
    m_nonTerminals.clear();
    m_terminals.clear();
    
    // 收集非终结符和终结符
    for (const Production& prod : productions) {
        m_nonTerminals.insert(prod.left.name);
        for (const GrammarSymbol& sym : prod.right) {
            if (sym.isTerminal) {
                m_terminals.insert(sym.name);
            } else {
                m_nonTerminals.insert(sym.name);
            }
        }
    }
    
    // 设置开始符号（增广文法的开始符号）
    if (!productions.isEmpty()) {
        m_startSymbol = productions[0].left.name;
    }
    
    computeFirstSets();
    computeFollowSets();
}

void FirstFollowCalculator::computeFirstSets()
{
    // 初始化
    for (const QString& nt : m_nonTerminals) {
        m_firstSets[nt] = QSet<QString>();
    }
    
    // 迭代计算直到不再变化
    bool changed = true;
    while (changed) {
        changed = false;
        
        for (const Production& prod : m_productions) {
            QString left = prod.left.name;
            int oldSize = m_firstSets[left].size();
            
            if (prod.right.isEmpty()) {
                // 空产生式
                m_firstSets[left].insert("#");
            } else {
                // 计算右部的First集
                bool allCanBeEmpty = true;
                
                for (const GrammarSymbol& sym : prod.right) {
                    if (sym.isTerminal) {
                        m_firstSets[left].insert(sym.name);
                        allCanBeEmpty = false;
                        break;
                    } else {
                        // 非终结符
                        QSet<QString> symFirst = m_firstSets[sym.name];
                        
                        // 添加除#外的所有符号
                        for (const QString& s : symFirst) {
                            if (s != "#") {
                                m_firstSets[left].insert(s);
                            }
                        }
                        
                        if (!symFirst.contains("#")) {
                            allCanBeEmpty = false;
                            break;
                        }
                    }
                }
                
                if (allCanBeEmpty) {
                    m_firstSets[left].insert("#");
                }
            }
            
            if (m_firstSets[left].size() > oldSize) {
                changed = true;
            }
        }
    }
}

void FirstFollowCalculator::computeFollowSets()
{
    // 初始化
    for (const QString& nt : m_nonTerminals) {
        m_followSets[nt] = QSet<QString>();
    }
    
    // 将$加入开始符号的Follow集
    m_followSets[m_startSymbol].insert("$");
    
    // 迭代计算直到不再变化
    bool changed = true;
    while (changed) {
        changed = false;
        
        for (const Production& prod : m_productions) {
            QString left = prod.left.name;
            
            for (int i = 0; i < prod.right.size(); ++i) {
                const GrammarSymbol& sym = prod.right[i];
                
                if (!sym.isTerminal) {
                    int oldSize = m_followSets[sym.name].size();
                    
                    // 计算β的First集（sym后面的符号串）
                    bool betaCanBeEmpty = true;
                    
                    for (int j = i + 1; j < prod.right.size(); ++j) {
                        const GrammarSymbol& beta = prod.right[j];
                        
                        if (beta.isTerminal) {
                            m_followSets[sym.name].insert(beta.name);
                            betaCanBeEmpty = false;
                            break;
                        } else {
                            // 添加First(beta) - {#}
                            for (const QString& s : m_firstSets[beta.name]) {
                                if (s != "#") {
                                    m_followSets[sym.name].insert(s);
                                }
                            }
                            
                            if (!m_firstSets[beta.name].contains("#")) {
                                betaCanBeEmpty = false;
                                break;
                            }
                        }
                    }
                    
                    // 如果β可以推导出空串，或者sym在产生式末尾
                    if (betaCanBeEmpty || i == prod.right.size() - 1) {
                        // 将Follow(left)加入Follow(sym)
                        for (const QString& s : m_followSets[left]) {
                            m_followSets[sym.name].insert(s);
                        }
                    }
                    
                    if (m_followSets[sym.name].size() > oldSize) {
                        changed = true;
                    }
                }
            }
        }
    }
}

QSet<QString> FirstFollowCalculator::computeFirstOfString(const QVector<GrammarSymbol>& symbols)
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

QSet<QString> FirstFollowCalculator::computeFirst(const QString& symbol)
{
    if (m_terminals.contains(symbol)) {
        QSet<QString> result;
        result.insert(symbol);
        return result;
    }
    return m_firstSets.value(symbol);
}
