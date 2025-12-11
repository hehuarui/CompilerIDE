/**
 * @file nfa.cpp
 * @brief NFA构建器实现 (冲突修复版)
 * @version 2.1.0
 * @author 何华锐
 * @date 2025年11月
 */

#include "nfa.h"
#include <QDebug>

NFABuilder::NFABuilder(QObject *parent) : QObject(parent), m_stateCounter(0) {}

void NFABuilder::setCharClasses(const QMap<QString, CharClass>& charClasses) { m_charClasses = charClasses; }
int NFABuilder::newState() { return m_stateCounter++; }

NFAGraph NFABuilder::build(const QVector<RegexDef>& regexDefs) {
    m_stateCounter = 0;
    QVector<NFAGraph> nfas;
    for (const RegexDef& def : regexDefs) {
        if (def.needDFA) {
            if (def.isMultiToken) {
                QVector<NFAGraph> multiNfas = buildMultiToken(def);
                for (NFAGraph& nfa : multiNfas) if (!nfa.states.isEmpty()) nfas.append(nfa);
            } else {
                NFAGraph nfa = buildSingle(def.pattern, def.name, def.tokenCode);
                if (!nfa.states.isEmpty()) nfas.append(nfa);
            }
        }
    }
    if (nfas.isEmpty()) return NFAGraph();
    NFAGraph result = mergeNFAs(nfas);
    result.charClasses = m_charClasses;
    return result;
}

QStringList NFABuilder::splitByTopLevelOr(const QString& pattern) {
    QStringList result;
    QString current;
    int parenDepth = 0;
    bool escaped = false;
    for (int i = 0; i < pattern.length(); ++i) {
        QChar c = pattern[i];
        if (escaped) { current += c; escaped = false; continue; }
        if (c == '\\') { current += c; escaped = true; continue; }
        if (c == '(') parenDepth++;
        else if (c == ')') parenDepth--;
        else if (c == '|' && parenDepth == 0) {
            if (!current.isEmpty()) result.append(current.trimmed());
            current.clear(); continue;
        }
        current += c;
    }
    if (!current.isEmpty()) result.append(current.trimmed());
    return result;
}

QVector<NFAGraph> NFABuilder::buildMultiToken(const RegexDef& def) {
    QVector<NFAGraph> result;
    QStringList subPatterns = splitByTopLevelOr(def.pattern);
    int baseCode = def.tokenCode;
    for (int i = 0; i < subPatterns.size(); ++i) {
        QString tokenName = def.name;
        if (tokenName.endsWith('S')) tokenName.chop(1);
        tokenName += QString("_%1").arg(i);
        NFAGraph nfa = buildSingle(subPatterns[i], tokenName, baseCode + i);
        if (!nfa.states.isEmpty()) result.append(nfa);
    }
    return result;
}

NFAGraph NFABuilder::buildSingle(const QString& pattern, const QString& tokenName, int tokenCode) {
    QString withConcat = addConcatOperator(pattern);
    QString postfix = toPostfix(withConcat);

    QStack<NFAGraph> stack;
    int i = 0;
    while (i < postfix.length()) {
        QChar c = postfix[i];

        // 1. 处理转义字符 \x01 + char
        if (c == '\x01') {
            if (i + 1 < postfix.length()) {
                stack.push(buildChar(postfix[i + 1]));
                i += 2;
                continue;
            }
        }

        // 2. 处理字符类标记 \x03 + name + \x04
        if (c == '\x03') {
            int endPos = postfix.indexOf('\x04', i + 1);
            if (endPos > i + 1) {
                QString className = postfix.mid(i + 1, endPos - i - 1);
                stack.push(buildCharClass(className));
                i = endPos + 1;
                continue;
            }
        }

        if (c == '.') {
            if (stack.size() >= 2) {
                NFAGraph b = stack.pop(); NFAGraph a = stack.pop();
                stack.push(buildConcat(a, b));
            }
        } else if (c == '|') {
            if (stack.size() >= 2) {
                NFAGraph b = stack.pop(); NFAGraph a = stack.pop();
                stack.push(buildUnion(a, b));
            }
        } else if (c == '*') {
            if (!stack.isEmpty()) { NFAGraph a = stack.pop(); stack.push(buildClosure(a)); }
        } else if (c == '+') {
            if (!stack.isEmpty()) { NFAGraph a = stack.pop(); stack.push(buildPositiveClosure(a)); }
        } else if (c == '?') {
            if (!stack.isEmpty()) { NFAGraph a = stack.pop(); stack.push(buildOptional(a)); }
        } else {
            stack.push(buildChar(c));
        }
        i++;
    }

    if (stack.isEmpty()) return NFAGraph();
    NFAGraph result = stack.pop();
    for (NFAState& state : result.states) {
        if (state.id == result.acceptState) {
            state.isAccept = true; state.tokenName = tokenName; state.tokenCode = tokenCode;
        }
    }
    return result;
}

QString NFABuilder::addConcatOperator(const QString& pattern) {
    QString result;
    for (int i = 0; i < pattern.length(); ++i) {
        QChar c = pattern[i];

        // 处理字符类标记 \x03...\x04
        if (c == '\x03') {
            int endPos = pattern.indexOf('\x04', i + 1);
            if (endPos > i + 1) {
                result += pattern.mid(i, endPos - i + 1);
                i = endPos;
                // 检查后面是否需要加连接符
                if (i + 1 < pattern.length()) {
                    QChar next = pattern[i + 1];
                    if (next != ')' && next != '|' && next != '*' && next != '+' && next != '?' && next != '.')
                        result += '.';
                }
                continue;
            }
        }

        result += c;

        // 处理转义
        if (c == '\\' && i + 1 < pattern.length()) {
            result += pattern[++i];
            if (i + 1 < pattern.length()) {
                QChar next = pattern[i + 1];
                if (next != '|' && next != ')' && next != '*' && next != '+' && next != '?')
                    result += '.';
            }
            continue;
        }

        // 常规连接符判断
        if (i + 1 < pattern.length()) {
            QChar next = pattern[i + 1];
            bool needConcat = false;
            if (c != '(' && c != '|' && c != '.') {
                if (next != ')' && next != '|' && next != '*' && next != '+' && next != '?' && next != '.')
                    needConcat = true;
            }
            if ((c == '*' || c == '+' || c == '?' || c == ')') &&
                (next != ')' && next != '|' && next != '*' && next != '+' && next != '?'))
                needConcat = true;

            if (needConcat) result += '.';
        }
    }
    return result;
}

QString NFABuilder::toPostfix(const QString& pattern) {
    QString result;
    QStack<QChar> opStack;
    int i = 0;
    while (i < pattern.length()) {
        QChar c = pattern[i];

        // 1. 转义字符
        if (c == '\\' && i + 1 < pattern.length()) {
            result += '\x01'; result += pattern[i + 1]; i += 2; continue;
        }

        // 2. 字符类标记 \x03...\x04
        if (c == '\x03') {
            int endPos = pattern.indexOf('\x04', i + 1);
            if (endPos > i + 1) {
                result += pattern.mid(i, endPos - i + 1);
                i = endPos + 1; continue;
            }
        }

        if (c == '(') opStack.push(c);
        else if (c == ')') {
            while (!opStack.isEmpty() && opStack.top() != '(') result += opStack.pop();
            if (!opStack.isEmpty()) opStack.pop();
        } else if (c == '|' || c == '.' || c == '*' || c == '+' || c == '?') {
            while (!opStack.isEmpty() && opStack.top() != '(' && precedence(opStack.top()) >= precedence(c))
                result += opStack.pop();
            opStack.push(c);
        } else {
            result += c;
        }
        i++;
    }
    while (!opStack.isEmpty()) result += opStack.pop();
    return result;
}

int NFABuilder::precedence(QChar op) {
    switch (op.toLatin1()) {
    case '*': case '+': case '?': return 3;
    case '.': return 2;
    case '|': return 1;
    default: return 0;
    }
}

NFAGraph NFABuilder::buildChar(QChar c) {
    NFAGraph nfa;
    int start = newState(); int accept = newState();
    NFAState startState(start); NFAState acceptState(accept);
    startState.edges.append(NFAEdge(start, accept, c));
    nfa.states.append(startState); nfa.states.append(acceptState);
    nfa.startState = start; nfa.acceptState = accept;
    nfa.alphabet.insert(c);
    return nfa;
}

NFAGraph NFABuilder::buildCharClass(const QString& className) {
    NFAGraph nfa;
    int start = newState(); int accept = newState();
    NFAState startState(start); NFAState acceptState(accept);
    NFAEdge edge(start, accept, className);
    startState.edges.append(edge);
    nfa.states.append(startState); nfa.states.append(acceptState);
    nfa.startState = start; nfa.acceptState = accept;
    if (m_charClasses.contains(className)) nfa.alphabet |= m_charClasses[className].chars;
    return nfa;
}

// 这里的 buildConcat, buildUnion 等函数保持原样，未改动逻辑...
NFAGraph NFABuilder::buildConcat(NFAGraph& a, NFAGraph& b) {
    NFAGraph result;
    for (NFAState& state : a.states) result.states.append(state);
    for (NFAState& state : b.states) result.states.append(state);
    for (NFAState& state : result.states) {
        if (state.id == a.acceptState) state.edges.append(NFAEdge(a.acceptState, b.startState, '\0'));
    }
    result.startState = a.startState; result.acceptState = b.acceptState;
    result.alphabet = a.alphabet | b.alphabet;
    return result;
}

NFAGraph NFABuilder::buildUnion(NFAGraph& a, NFAGraph& b) {
    NFAGraph result;
    int start = newState(); int accept = newState();
    NFAState startState(start); NFAState acceptState(accept);
    startState.edges.append(NFAEdge(start, a.startState, '\0'));
    startState.edges.append(NFAEdge(start, b.startState, '\0'));
    result.states.append(startState);
    for (NFAState& state : a.states) {
        if (state.id == a.acceptState) state.edges.append(NFAEdge(a.acceptState, accept, '\0'));
        result.states.append(state);
    }
    for (NFAState& state : b.states) {
        if (state.id == b.acceptState) state.edges.append(NFAEdge(b.acceptState, accept, '\0'));
        result.states.append(state);
    }
    result.states.append(acceptState);
    result.startState = start; result.acceptState = accept;
    result.alphabet = a.alphabet | b.alphabet;
    return result;
}

NFAGraph NFABuilder::buildClosure(NFAGraph& a) {
    NFAGraph result;
    int start = newState(); int accept = newState();
    NFAState startState(start); NFAState acceptState(accept);
    startState.edges.append(NFAEdge(start, a.startState, '\0'));
    startState.edges.append(NFAEdge(start, accept, '\0'));
    result.states.append(startState);
    for (NFAState& state : a.states) {
        if (state.id == a.acceptState) {
            state.edges.append(NFAEdge(a.acceptState, a.startState, '\0'));
            state.edges.append(NFAEdge(a.acceptState, accept, '\0'));
        }
        result.states.append(state);
    }
    result.states.append(acceptState);
    result.startState = start; result.acceptState = accept;
    result.alphabet = a.alphabet;
    return result;
}

NFAGraph NFABuilder::buildPositiveClosure(NFAGraph& a) {
    NFAGraph result;
    int start = newState(); int accept = newState();
    NFAState startState(start); NFAState acceptState(accept);
    startState.edges.append(NFAEdge(start, a.startState, '\0'));
    result.states.append(startState);
    for (NFAState& state : a.states) {
        if (state.id == a.acceptState) {
            state.edges.append(NFAEdge(a.acceptState, a.startState, '\0'));
            state.edges.append(NFAEdge(a.acceptState, accept, '\0'));
        }
        result.states.append(state);
    }
    result.states.append(acceptState);
    result.startState = start; result.acceptState = accept;
    result.alphabet = a.alphabet;
    return result;
}

NFAGraph NFABuilder::buildOptional(NFAGraph& a) {
    NFAGraph result;
    int start = newState(); int accept = newState();
    NFAState startState(start); NFAState acceptState(accept);
    startState.edges.append(NFAEdge(start, a.startState, '\0'));
    startState.edges.append(NFAEdge(start, accept, '\0'));
    result.states.append(startState);
    for (NFAState& state : a.states) {
        if (state.id == a.acceptState) state.edges.append(NFAEdge(a.acceptState, accept, '\0'));
        result.states.append(state);
    }
    result.states.append(acceptState);
    result.startState = start; result.acceptState = accept;
    result.alphabet = a.alphabet;
    return result;
}

NFAGraph NFABuilder::mergeNFAs(QVector<NFAGraph>& nfas) {
    if (nfas.isEmpty()) return NFAGraph();
    if (nfas.size() == 1) return nfas[0];
    NFAGraph result;
    int start = newState();
    NFAState startState(start);
    result.states.append(startState);
    for (NFAGraph& nfa : nfas) {
        result.states[0].edges.append(NFAEdge(start, nfa.startState, '\0'));
        for (const NFAState& state : nfa.states) result.states.append(state);
        result.alphabet |= nfa.alphabet;
    }
    result.startState = start; result.acceptState = -1;
    return result;
}
