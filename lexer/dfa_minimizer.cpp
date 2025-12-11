/**
 * @file dfa_minimizer.cpp
 * @brief DFA最小化器实现
 * @version 1.0.0
 * @author 何华锐
 * @date 2025年11月
 */

#include "dfa_minimizer.h"
#include <QDebug>

DFAMinimizer::DFAMinimizer(QObject *parent) : QObject(parent)
{
}

DFAGraph DFAMinimizer::minimize(const DFAGraph& dfa)
{
    if (dfa.states.isEmpty()) return dfa;
    
    // 初始划分
    QVector<QSet<int>> partition = initialPartition(dfa);
    
    // 迭代细化直到不再变化
    while (refinePartition(dfa, partition)) {
        // 继续细化
    }
    
    // 构建最小化DFA
    DFAGraph minDfa;
    minDfa.alphabet = dfa.alphabet;
    minDfa.charClasses = dfa.charClasses;  // 传递字符类定义
    
    // 创建新状态
    for (int i = 0; i < partition.size(); ++i) {
        if (partition[i].isEmpty()) continue;
        
        DFAState newState(i);
        
        // 使用组中第一个状态的信息
        int representative = *partition[i].begin();
        const DFAState& oldState = dfa.states[representative];
        
        newState.isAccept = oldState.isAccept;
        newState.tokenName = oldState.tokenName;
        newState.tokenCode = oldState.tokenCode;
        
        // 设置转换
        for (auto it = oldState.transitions.begin(); 
             it != oldState.transitions.end(); ++it) {
            int targetGroup = findGroup(partition, it.value());
            newState.transitions[it.key()] = targetGroup;
        }
        
        minDfa.states.append(newState);
    }
    
    // 设置起始状态
    minDfa.startState = findGroup(partition, dfa.startState);
    
    // 重新编号状态
    QMap<int, int> stateRemap;
    int newId = 0;
    for (int i = 0; i < minDfa.states.size(); ++i) {
        if (!partition[i].isEmpty()) {
            stateRemap[i] = newId++;
        }
    }
    
    // 应用重新编号
    DFAGraph result;
    result.alphabet = minDfa.alphabet;
    result.charClasses = minDfa.charClasses;  // 传递字符类定义
    result.startState = stateRemap.value(minDfa.startState, 0);
    
    for (DFAState& state : minDfa.states) {
        state.id = stateRemap.value(state.id, state.id);
        for (auto it = state.transitions.begin(); it != state.transitions.end(); ++it) {
            it.value() = stateRemap.value(it.value(), it.value());
        }
        result.states.append(state);
    }
    
    return result;
}

QVector<QSet<int>> DFAMinimizer::initialPartition(const DFAGraph& dfa)
{
    // 按照接受状态的token类型进行初始划分
    QMap<int, QSet<int>> acceptGroups;  // tokenCode -> 状态集合
    QSet<int> nonAccept;
    
    for (const DFAState& state : dfa.states) {
        if (state.isAccept) {
            acceptGroups[state.tokenCode].insert(state.id);
        } else {
            nonAccept.insert(state.id);
        }
    }
    
    QVector<QSet<int>> partition;
    
    // 添加非接受状态组
    if (!nonAccept.isEmpty()) {
        partition.append(nonAccept);
    }
    
    // 添加各个接受状态组
    for (auto it = acceptGroups.begin(); it != acceptGroups.end(); ++it) {
        partition.append(it.value());
    }
    
    return partition;
}

bool DFAMinimizer::refinePartition(const DFAGraph& dfa, QVector<QSet<int>>& partition)
{
    bool changed = false;
    
    for (int i = 0; i < partition.size(); ++i) {
        if (partition[i].size() <= 1) continue;
        
        // 尝试根据每个输入符号细分
        for (QChar symbol : dfa.alphabet) {
            QMap<int, QSet<int>> subGroups;  // 目标组 -> 状态集合
            
            for (int state : partition[i]) {
                int targetGroup = -1;
                
                if (dfa.states[state].transitions.contains(symbol)) {
                    int target = dfa.states[state].transitions[symbol];
                    targetGroup = findGroup(partition, target);
                }
                
                subGroups[targetGroup].insert(state);
            }
            
            // 如果产生了多个子组，则需要细分
            if (subGroups.size() > 1) {
                partition[i].clear();
                bool first = true;
                for (auto it = subGroups.begin(); it != subGroups.end(); ++it) {
                    if (first) {
                        partition[i] = it.value();
                        first = false;
                    } else {
                        partition.append(it.value());
                    }
                }
                changed = true;
                break;  // 重新开始
            }
        }
        
        if (changed) break;
    }
    
    return changed;
}

int DFAMinimizer::findGroup(const QVector<QSet<int>>& partition, int state)
{
    for (int i = 0; i < partition.size(); ++i) {
        if (partition[i].contains(state)) {
            return i;
        }
    }
    return -1;
}
