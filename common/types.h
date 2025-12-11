/**
 * @file types.h
 * @brief 公共类型定义头文件
 * @version 1.0.0
 * @author 何华锐
 * @date 2025年11月
 * 
 * 版本历史:
 *   v1.0.0 - 初始版本，定义基础数据结构
 */

#ifndef TYPES_H
#define TYPES_H

#include <QString>
#include <QVector>
#include <QMap>
#include <QSet>
#include <QPair>
#include <QHash>
#include <memory>

// ==================== 词法分析相关类型 ====================

/**
 * @brief 字符类定义（如 letter=[A-Za-z], digit=[0-9]）
 */
struct CharClass {
    QString name;           // 字符类名称（如 "letter", "digit"）
    QSet<QChar> chars;      // 包含的字符集合
    
    CharClass() {}
    CharClass(const QString& n) : name(n) {}
    CharClass(const QString& n, const QSet<QChar>& c) : name(n), chars(c) {}
};

/**
 * @brief NFA状态转换边
 */
struct NFAEdge {
    int from;
    int to;
    QChar symbol;
    bool isCharClass;
    QString charClassName;

    // 统一显示标签
    QString viewLabel;

    // 构造函数 1：普通字符（包含处理乱码和错误的逻辑）
    NFAEdge(int f, int t, QChar s) : from(f), to(t), symbol(s), isCharClass(false) {
        int code = s.unicode();

        if (s == '\0') {
            viewLabel = "ε";
        }
        else if (code > 0 && code < 32) {
            viewLabel = "digit";
        }
        else if (s == 'l' || s == 'L') { // 可能是 letter 的首字母
            viewLabel = "letter";
        }
        else if (s == 'd' || s == 'D') { // 可能是 digit 的首字母
            viewLabel = "digit";
        }
        else if (s == 'i' || s == 't') {
            viewLabel = QString(s);
        }
        else {
            viewLabel = QString(s);
        }
    }

    // 构造函数 2：字符类（这个通常是没问题的，保持原样）
    NFAEdge(int f, int t, const QString& name)
        : from(f), to(t), symbol('\0'), isCharClass(true), charClassName(name) {
        viewLabel = name; // 直接显示名字，如 "letter"
    }
};

/**
 * @brief NFA状态
 */
struct NFAState {
    int id;                     // 状态ID
    bool isAccept;              // 是否为接受状态
    QString tokenName;          // 接受状态对应的单词名称
    int tokenCode;              // 单词编码
    QVector<NFAEdge> edges;     // 出边
    
    NFAState(int i = -1) : id(i), isAccept(false), tokenCode(-1) {}
};

/**
 * @brief NFA图结构
 */
struct NFAGraph {
    int startState;             // 起始状态
    int acceptState;            // 接受状态
    QVector<NFAState> states;   // 所有状态
    QSet<QChar> alphabet;       // 字母表
    QMap<QString, CharClass> charClasses;  // 字符类定义（如 letter, digit）
    
    NFAGraph() : startState(-1), acceptState(-1) {}
};

/**
 * @brief DFA状态
 */
struct DFAState {
    int id;                         // 状态ID
    QSet<int> nfaStates;            // 对应的NFA状态集合
    bool isAccept;                  // 是否为接受状态
    QString tokenName;              // 接受状态对应的单词名称
    int tokenCode;                  // 单词编码
    QMap<QChar, int> transitions;   // 转换表：符号 -> 目标状态
    
    DFAState(int i = -1) : id(i), isAccept(false), tokenCode(-1) {}
};

/**
 * @brief DFA图结构
 */
struct DFAGraph {
    int startState;             // 起始状态
    QVector<DFAState> states;   // 所有状态
    QSet<QChar> alphabet;       // 字母表
    QMap<QString, CharClass> charClasses;  // 字符类定义（如 letter, digit）
    
    DFAGraph() : startState(0) {}
};

/**
 * @brief 正则表达式定义
 */
struct RegexDef {
    QString name;           // 名称
    QString pattern;        // 正则表达式模式
    bool needDFA;           // 是否需要生成DFA（名称以_开头）
    int tokenCode;          // 单词编码
    bool isMultiToken;      // 是否为多单词（名称以S结尾）
    bool isCharClass;       // 是否为字符类定义（如 letter=[A-Za-z]）
    QSet<QChar> charSet;    // 字符类包含的字符集合
    
    RegexDef() : needDFA(false), tokenCode(-1), isMultiToken(false), isCharClass(false) {}
};

/**
 * @brief 词法单元（Token）
 */
struct Token {
    QString name;           // 单词名称
    QString value;          // 单词值
    int code;               // 单词编码
    int line;               // 行号
    int column;             // 列号
    
    Token() : code(-1), line(0), column(0) {}
    Token(const QString& n, const QString& v, int c, int l = 0, int col = 0)
        : name(n), value(v), code(c), line(l), column(col) {}
};

// ==================== 语法分析相关类型 ====================

/**
 * @brief 文法符号
 */
struct GrammarSymbol {
    QString name;           // 符号名称
    bool isTerminal;        // 是否为终结符
    
    GrammarSymbol() : isTerminal(true) {}
    GrammarSymbol(const QString& n, bool t) : name(n), isTerminal(t) {}
    
    bool operator==(const GrammarSymbol& other) const {
        return name == other.name && isTerminal == other.isTerminal;
    }
    
    bool operator<(const GrammarSymbol& other) const {
        if (name != other.name) return name < other.name;
        return isTerminal < other.isTerminal;
    }
};

// 为GrammarSymbol提供哈希函数
inline size_t qHash(const GrammarSymbol& s, size_t seed = 0) {
    return qHash(s.name, seed) ^ qHash(s.isTerminal, seed);
}

/**
 * @brief 产生式
 */
struct Production {
    int id;                             // 产生式编号
    GrammarSymbol left;                 // 左部
    QVector<GrammarSymbol> right;       // 右部
    
    Production() : id(-1) {}
    
    bool operator==(const Production& other) const {
        return left == other.left && right == other.right;
    }
};

/**
 * @brief LR(0)项目
 */
struct LR0Item {
    int productionId;       // 产生式编号
    int dotPos;             // 点的位置
    
    LR0Item(int p = -1, int d = 0) : productionId(p), dotPos(d) {}
    
    bool operator==(const LR0Item& other) const {
        return productionId == other.productionId && dotPos == other.dotPos;
    }
    
    bool operator<(const LR0Item& other) const {
        if (productionId != other.productionId) 
            return productionId < other.productionId;
        return dotPos < other.dotPos;
    }
};

inline size_t qHash(const LR0Item& item, size_t seed = 0) {
    return qHash(item.productionId, seed) ^ qHash(item.dotPos, seed);
}

/**
 * @brief LR(1)项目
 */
struct LR1Item {
    int productionId;       // 产生式编号
    int dotPos;             // 点的位置
    QString lookahead;      // 向前看符号
    
    LR1Item(int p = -1, int d = 0, const QString& la = "$")
        : productionId(p), dotPos(d), lookahead(la) {}
    
    bool operator==(const LR1Item& other) const {
        return productionId == other.productionId 
            && dotPos == other.dotPos 
            && lookahead == other.lookahead;
    }
    
    bool operator<(const LR1Item& other) const {
        if (productionId != other.productionId) 
            return productionId < other.productionId;
        if (dotPos != other.dotPos) 
            return dotPos < other.dotPos;
        return lookahead < other.lookahead;
    }
};

inline size_t qHash(const LR1Item& item, size_t seed = 0) {
    return qHash(item.productionId, seed) 
         ^ qHash(item.dotPos, seed) 
         ^ qHash(item.lookahead, seed);
}

/**
 * @brief LR(0) DFA状态
 */
struct LR0State {
    int id;                             // 状态ID
    QSet<LR0Item> items;                // 项目集
    QMap<QString, int> transitions;     // 转换：符号 -> 目标状态
    
    LR0State(int i = -1) : id(i) {}
};

/**
 * @brief LR(1) DFA状态
 */
struct LR1State {
    int id;                             // 状态ID
    QSet<LR1Item> items;                // 项目集
    QMap<QString, int> transitions;     // 转换：符号 -> 目标状态
    
    LR1State(int i = -1) : id(i) {}
};

/**
 * @brief LR分析表动作类型
 */
enum class ActionType {
    SHIFT,      // 移进
    REDUCE,     // 归约
    ACCEPT,     // 接受
    ERROR       // 错误
};

/**
 * @brief LR分析表动作
 */
struct LRAction {
    ActionType type;        // 动作类型
    int value;              // 移进的状态号或归约的产生式号
    
    LRAction() : type(ActionType::ERROR), value(-1) {}
    LRAction(ActionType t, int v = -1) : type(t), value(v) {}
    
    QString toString() const {
        switch (type) {
            case ActionType::SHIFT: return QString("s%1").arg(value);
            case ActionType::REDUCE: return QString("r%1").arg(value);
            case ActionType::ACCEPT: return "acc";
            default: return "";
        }
    }
};

/**
 * @brief 语法树节点
 */
struct SyntaxTreeNode {
    QString symbol;                                 // 符号名称
    QString value;                                  // 值（终结符的词法值）
    bool isTerminal;                                // 是否为终结符
    QVector<std::shared_ptr<SyntaxTreeNode>> children;  // 子节点
    
    SyntaxTreeNode() : isTerminal(true) {}
    SyntaxTreeNode(const QString& s, bool t, const QString& v = "")
        : symbol(s), value(v), isTerminal(t) {}
};

using SyntaxTreeNodePtr = std::shared_ptr<SyntaxTreeNode>;

/**
 * @brief 语法分析步骤记录
 */
struct ParseStep {
    int stepNum;                    // 步骤号
    QString stateStack;             // 状态栈
    QString symbolStack;            // 符号栈
    QString input;                  // 剩余输入
    QString action;                 // 动作
    
    ParseStep() : stepNum(0) {}
};

#endif // TYPES_H
