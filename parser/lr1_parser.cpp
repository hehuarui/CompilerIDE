/**
 * @file lr1_parser.cpp
 * @brief LR(1)语法分析器实现 (修复运算符符号映射冲突)
 * @version 1.0.2
 * @author 何华锐
 * @date 2025年11月
 */

#include "lr1_parser.h"
#include <QStack>
#include <QDebug>

LR1Parser::LR1Parser(QObject *parent) : QObject(parent)
{
}

void LR1Parser::setParseTable(const QMap<QPair<int, QString>, LRAction>& actionTable,
                              const QMap<QPair<int, QString>, int>& gotoTable)
{
    m_actionTable = actionTable;
    m_gotoTable = gotoTable;
}

void LR1Parser::setProductions(const QVector<Production>& productions)
{
    m_productions = productions;
}

bool LR1Parser::parse(const QVector<Token>& tokens,
                      QVector<ParseStep>& steps,
                      SyntaxTreeNodePtr& tree)
{
    steps.clear();
    tree.reset();

    if (tokens.isEmpty() || m_actionTable.isEmpty()) {
        return false;
    }

    QStack<int> stateStack;
    QStack<QString> symbolStack;
    QStack<SyntaxTreeNodePtr> nodeStack;

    stateStack.push(0);
    symbolStack.push("$");

    int tokenIndex = 0;
    int stepNum = 1;

    while (true) {
        int currentState = stateStack.top();
        QString currentSymbol;

        if (tokenIndex < tokens.size()) {
            currentSymbol = getSymbolFromToken(tokens[tokenIndex]);
        } else {
            currentSymbol = "$";
        }

        // 记录当前步骤
        ParseStep step;
        step.stepNum = stepNum++;

        QStringList stateStrs, symbolStrs;
        QStack<int> tempStateStack = stateStack;
        QStack<QString> tempSymbolStack = symbolStack;
        while (!tempStateStack.isEmpty()) {
            stateStrs.prepend(QString::number(tempStateStack.pop()));
        }
        while (!tempSymbolStack.isEmpty()) {
            symbolStrs.prepend(tempSymbolStack.pop());
        }
        step.stateStack = stateStrs.join(" ");
        step.symbolStack = symbolStrs.join(" ");

        // 剩余输入
        QStringList inputStrs;
        for (int i = tokenIndex; i < tokens.size(); ++i) {
            inputStrs << getSymbolFromToken(tokens[i]);
        }
        inputStrs << "$";
        step.input = inputStrs.join(" ");

        // 查找动作
        QPair<int, QString> key(currentState, currentSymbol);

        if (!m_actionTable.contains(key)) {
            step.action = QString("错误：状态%1遇到符号'%2'无动作").arg(currentState).arg(currentSymbol);
            steps.append(step);
            qWarning() << "Parse error at state" << currentState << "symbol" << currentSymbol;
            qWarning() << "Token name:" << (tokenIndex < tokens.size() ? tokens[tokenIndex].name : "EOF");
            return false;
        }

        LRAction action = m_actionTable[key];

        switch (action.type) {
        case ActionType::SHIFT: {
            step.action = QString("移进 s%1").arg(action.value);
            steps.append(step);

            stateStack.push(action.value);
            symbolStack.push(currentSymbol);

            // 创建终结符节点
            SyntaxTreeNodePtr node = std::make_shared<SyntaxTreeNode>(
                currentSymbol, true,
                tokenIndex < tokens.size() ? tokens[tokenIndex].value : "");
            nodeStack.push(node);

            tokenIndex++;
            break;
        }

        case ActionType::REDUCE: {
            const Production& prod = m_productions[action.value];
            step.action = QString("归约 r%1: %2 -> ").arg(action.value).arg(prod.left.name);

            QStringList rightStrs;
            for (const GrammarSymbol& sym : prod.right) {
                rightStrs << sym.name;
            }
            step.action += rightStrs.isEmpty() ? "#" : rightStrs.join(" ");
            steps.append(step);

            // 创建非终结符节点
            SyntaxTreeNodePtr node = std::make_shared<SyntaxTreeNode>(
                prod.left.name, false);

            // 弹出产生式右部长度的状态和符号
            int popCount = prod.right.size();
            QVector<SyntaxTreeNodePtr> children;

            for (int i = 0; i < popCount; ++i) {
                stateStack.pop();
                symbolStack.pop();
                if (!nodeStack.isEmpty()) {
                    children.prepend(nodeStack.pop());
                }
            }

            node->children = children;
            nodeStack.push(node);

            // 压入左部符号
            symbolStack.push(prod.left.name);

            // 查找GOTO
            int gotoState = stateStack.top();
            QPair<int, QString> gotoKey(gotoState, prod.left.name);

            if (m_gotoTable.contains(gotoKey)) {
                stateStack.push(m_gotoTable[gotoKey]);
            } else {
                return false;
            }
            break;
        }

        case ActionType::ACCEPT: {
            step.action = "接受";
            steps.append(step);

            // 设置语法树根节点
            if (!nodeStack.isEmpty()) {
                tree = nodeStack.top();
            }
            return true;
        }

        default:
            step.action = "错误";
            steps.append(step);
            return false;
        }
    }

    return false;
}

QString LR1Parser::getSymbolFromToken(const Token& token)
{
    // 根据token的编码和名称返回对应的文法符号
    // 词法规则名称格式: _name编码, 如 _if1, _ID100

    QString name = token.name;

    // 移除开头的下划线
    if (name.startsWith('_')) {
        name = name.mid(1);
    }

    // 移除末尾的数字（编码）
    while (!name.isEmpty() && name.back().isDigit()) {
        name.chop(1);
    }

    // 转换为大写进行比较
    QString upperName = name.toUpper();

    // 1. 优先处理 ID 和 NUM
    if (upperName == "ID") return "ID";
    if (upperName == "NUM") return "NUM";

    // 2.【核心修复】优先使用 Token 的实际值
    // 针对运算符和标点符号（例如 +, =, :=, ==, (, ), ; 等）
    // 如果值不是以字母或数字开头，说明是符号，直接返回该符号。
    // 这能自动兼容 TINY (使用 :=) 和 Mini-C (使用 =) 的差异。
    if (!token.value.isEmpty() && !token.value.at(0).isLetterOrNumber()) {
        return token.value;
    }

    // 3. 关键字映射 (处理 IF -> if, INT -> int 等)
    static QMap<QString, QString> symbolMap = {
        // 关键字
        {"IF", "if"},
        {"ELSE", "else"},
        {"INT", "int"},
        {"FLOAT", "float"},
        {"REAL", "real"},
        {"RETURN", "return"},
        {"VOID", "void"},
        {"WHILE", "while"},
        {"FOR", "for"},
        {"THEN", "then"},
        {"END", "end"},
        {"REPEAT", "repeat"},
        {"UNTIL", "until"},
        {"READ", "read"},
        {"WRITE", "write"},

        // 符号映射作为后备 (通常会被上面的第2步拦截)
        {"PLUS", "+"},
        {"MINUS", "-"},
        {"TIMES", "*"},
        {"DIVIDE", "/"},
        {"MOD", "%"},
        {"POWER", "^"},
        {"LPAREN", "("},
        {"RPAREN", ")"},
        {"LBRACKET", "["},
        {"RBRACKET", "]"},
        {"LBRACE", "{"},
        {"RBRACE", "}"},
        {"SEMI", ";"},
        {"COMMA", ","}
    };

    if (symbolMap.contains(upperName)) {
        return symbolMap[upperName];
    }

    // 默认：返回小写名称
    return name.toLower();
}
