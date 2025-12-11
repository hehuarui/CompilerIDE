/**
 * @file dfa.cpp
 * @brief DFA构建器实现 (修复字符类被误判为ε边的问题)
 * @version 2.0.1
 * @author 何华锐
 * @date 2025年11月
 */

#include "dfa.h"
#include <QQueue>
#include <QStack>
#include <QDebug>

DFABuilder::DFABuilder(QObject *parent) : QObject(parent)
{
}

// 辅助函数：将QSet<int>转换为字符串键
static QString setToKey(const QSet<int>& s) {
    QList<int> list = s.values();
    std::sort(list.begin(), list.end());
    QStringList strList;
    for (int i : list) strList << QString::number(i);
    return strList.join(",");
}

DFAGraph DFABuilder::build(const NFAGraph& nfa)
{
    DFAGraph dfa;
    dfa.alphabet = nfa.alphabet;
    dfa.charClasses = nfa.charClasses;  // 传递字符类定义

    // 状态集合到DFA状态ID的映射（使用字符串键）
    QMap<QString, int> stateMap;
    QQueue<QSet<int>> workList;

    // 初始状态：起始状态的ε闭包
    QSet<int> startSet;
    startSet.insert(nfa.startState);
    QSet<int> startClosure = epsilonClosure(nfa, startSet);

    stateMap[setToKey(startClosure)] = 0;
    workList.enqueue(startClosure);

    DFAState startState(0);
    startState.nfaStates = startClosure;
    startState.isAccept = isAcceptState(nfa, startClosure,
                                        startState.tokenName,
                                        startState.tokenCode);
    dfa.states.append(startState);
    dfa.startState = 0;

    // 子集构造
    while (!workList.isEmpty()) {
        QSet<int> current = workList.dequeue();
        int currentId = stateMap[setToKey(current)];

        for (QChar symbol : nfa.alphabet) {
            QSet<int> moveSet = move(nfa, current, symbol);
            if (moveSet.isEmpty()) continue;

            QSet<int> closure = epsilonClosure(nfa, moveSet);
            if (closure.isEmpty()) continue;

            QString closureKey = setToKey(closure);
            int targetId;
            if (!stateMap.contains(closureKey)) {
                targetId = dfa.states.size();
                stateMap[closureKey] = targetId;
                workList.enqueue(closure);

                DFAState newState(targetId);
                newState.nfaStates = closure;
                newState.isAccept = isAcceptState(nfa, closure,
                                                  newState.tokenName,
                                                  newState.tokenCode);
                dfa.states.append(newState);
            } else {
                targetId = stateMap[closureKey];
            }

            dfa.states[currentId].transitions[symbol] = targetId;
        }
    }

    return dfa;
}

QSet<int> DFABuilder::epsilonClosure(const NFAGraph& nfa, const QSet<int>& states)
{
    QSet<int> closure = states;
    QStack<int> stack;

    for (int s : states) {
        stack.push(s);
    }

    while (!stack.isEmpty()) {
        int state = stack.pop();

        // 查找该状态的所有ε转换
        for (const NFAState& nfaState : nfa.states) {
            if (nfaState.id == state) {
                for (const NFAEdge& edge : nfaState.edges) {
                    // 只有当 edge.symbol 为 \0 且 edge.isCharClass 为 false 时，才是真正的 ε 边
                    if (!edge.isCharClass && edge.symbol == '\0' && !closure.contains(edge.to)) {
                        closure.insert(edge.to);
                        stack.push(edge.to);
                    }
                }
                break;
            }
        }
    }

    return closure;
}

QSet<int> DFABuilder::move(const NFAGraph& nfa, const QSet<int>& states, QChar symbol)
{
    QSet<int> result;

    for (int state : states) {
        for (const NFAState& nfaState : nfa.states) {
            if (nfaState.id == state) {
                for (const NFAEdge& edge : nfaState.edges) {
                    if (edge.isCharClass) {
                        // 字符类边：检查symbol是否在字符类中
                        if (nfa.charClasses.contains(edge.charClassName)) {
                            const CharClass& charClass = nfa.charClasses[edge.charClassName];
                            if (charClass.chars.contains(symbol)) {
                                result.insert(edge.to);
                            }
                        }
                    } else if (edge.symbol == symbol) {
                        // 普通字符边
                        result.insert(edge.to);
                    }
                }
                break;
            }
        }
    }

    return result;
}

bool DFABuilder::isAcceptState(const NFAGraph& nfa, const QSet<int>& states,
                               QString& tokenName, int& tokenCode)
{
    // 检查是否包含NFA的接受状态
    // 如果有多个接受状态，选择编码最小的（优先级最高）
    int minCode = INT_MAX;
    bool found = false;

    for (int state : states) {
        for (const NFAState& nfaState : nfa.states) {
            if (nfaState.id == state && nfaState.isAccept) {
                if (nfaState.tokenCode < minCode) {
                    minCode = nfaState.tokenCode;
                    tokenName = nfaState.tokenName;
                    tokenCode = nfaState.tokenCode;
                    found = true;
                }
            }
        }
    }

    return found;
}
