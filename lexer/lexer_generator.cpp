/**
 * @file lexer_generator.cpp
 * @brief 词法分析程序生成器实现
 * @version 1.0.0
 * @author 何华锐
 * @date 2025年11月
 */

#include "lexer_generator.h"
#include <QTextStream>
#include <QDebug>

LexerGenerator::LexerGenerator(QObject *parent) : QObject(parent)
{
}

QString LexerGenerator::generate(const DFAGraph& dfa, const QVector<RegexDef>& regexDefs)
{
    QString code;
    QTextStream out(&code);
    
    // 检查DFA是否能识别花括号（用于区分TINY注释和Mini-C花括号）
    bool dfaRecognizesBrace = false;
    if (dfa.startState >= 0 && dfa.startState < dfa.states.size()) {
        dfaRecognizesBrace = dfa.states[dfa.startState].transitions.contains(QChar('{'));
    }
    
    // 文件头
    out << "/**\n";
    out << " * @file lexer.cpp\n";
    out << " * @brief 自动生成的词法分析程序\n";
    out << " * @note 由编译原理课程设计系统自动生成\n";
    out << " */\n\n";
    
    out << "#include <iostream>\n";
    out << "#include <fstream>\n";
    out << "#include <string>\n";
    out << "#include <vector>\n";
    out << "#include <map>\n\n";
    
    out << "using namespace std;\n\n";
    
    // 状态数和字符映射
    out << "// DFA状态数\n";
    out << "const int STATE_COUNT = " << dfa.states.size() << ";\n";
    out << "const int START_STATE = " << dfa.startState << ";\n\n";
    
    // 是否跳过TINY风格注释
    out << "// 是否跳过TINY风格注释 {comment}\n";
    out << "const bool SKIP_BRACE_COMMENTS = " << (dfaRecognizesBrace ? "false" : "true") << ";\n\n";
    
    // 生成转换表
    out << generateTransitionTable(dfa);
    
    // 生成接受状态信息
    out << generateAcceptInfo(dfa);
    
    // 生成主函数
    out << generateMainFunction();
    
    return code;
}

QString LexerGenerator::generateTransitionTable(const DFAGraph& dfa)
{
    QString code;
    QTextStream out(&code);
    
    out << "// 状态转换表: transition[state][char] = next_state (-1表示无转换)\n";
    out << "map<int, map<char, int>> transition = {\n";
    
    for (const DFAState& state : dfa.states) {
        if (state.transitions.isEmpty()) continue;
        
        out << "    {" << state.id << ", {";
        bool first = true;
        for (auto it = state.transitions.begin(); it != state.transitions.end(); ++it) {
            if (!first) out << ", ";
            out << "{'" << QString(it.key()).replace("'", "\\'") << "', " << it.value() << "}";
            first = false;
        }
        out << "}},\n";
    }
    
    out << "};\n\n";
    return code;
}

QString LexerGenerator::generateAcceptInfo(const DFAGraph& dfa)
{
    QString code;
    QTextStream out(&code);
    
    out << "// 接受状态信息: acceptState[state] = {tokenCode, tokenName}\n";
    out << "map<int, pair<int, string>> acceptState = {\n";
    
    for (const DFAState& state : dfa.states) {
        if (state.isAccept) {
            out << "    {" << state.id << ", {" << state.tokenCode 
                << ", \"" << state.tokenName << "\"}},\n";
        }
    }
    
    out << "};\n\n";
    return code;
}

QString LexerGenerator::generateMainFunction()
{
    QString code;
    QTextStream out(&code);
    
    out << R"(
// 词法分析结构
struct Token {
    int code;
    string value;
    int line;
    int column;
};

// 跳过空白字符和注释
void skipWhitespaceAndComments(const string& input, int& pos, int& line, int& col) {
    while (pos < input.length()) {
        char c = input[pos];
        
        // 跳过空白字符
        if (c == ' ' || c == '\t' || c == '\r') {
            col++;
            pos++;
        } else if (c == '\n') {
            line++;
            col = 1;
            pos++;
        }
        // 跳过TINY注释 {comment}（仅当SKIP_BRACE_COMMENTS为true时）
        else if (c == '{' && SKIP_BRACE_COMMENTS) {
            pos++;
            col++;
            while (pos < input.length() && input[pos] != '}') {
                if (input[pos] == '\n') {
                    line++;
                    col = 1;
                } else {
                    col++;
                }
                pos++;
            }
            if (pos < input.length()) {
                pos++; // 跳过 '}'
                col++;
            }
        }
        // 跳过Mini-C行注释 //comment
        else if (c == '/' && pos + 1 < input.length() && input[pos + 1] == '/') {
            pos += 2;
            col += 2;
            while (pos < input.length() && input[pos] != '\n') {
                pos++;
                col++;
            }
            // 不跳过换行符，让下一轮循环处理
        }
        else {
            break;
        }
    }
}

// 获取下一个Token
Token getNextToken(const string& input, int& pos, int& line, int& col) {
    Token token = {-1, "", line, col};
    
    // 跳过空白字符和注释
    skipWhitespaceAndComments(input, pos, line, col);
    
    if (pos >= input.length()) {
        return token;
    }
    
    token.line = line;
    token.column = col;
    
    int state = START_STATE;
    int lastAcceptState = -1;
    int lastAcceptPos = -1;
    int lastAcceptCol = col;
    string lexeme;
    int startPos = pos;
    int startCol = col;
    
    while (pos < input.length()) {
        char c = input[pos];
        
        // 查找转换
        if (transition.count(state) && transition[state].count(c)) {
            state = transition[state][c];
            lexeme += c;
            pos++;
            col++;
            
            // 检查是否为接受状态
            if (acceptState.count(state)) {
                lastAcceptState = state;
                lastAcceptPos = pos;
                lastAcceptCol = col;
            }
        } else {
            break;
        }
    }
    
    // 如果找到了接受状态
    if (lastAcceptState >= 0) {
        token.code = acceptState[lastAcceptState].first;
        token.value = lexeme.substr(0, lastAcceptPos - startPos);
        pos = lastAcceptPos;
        col = lastAcceptCol;
    } else if (!lexeme.empty()) {
        // 错误：无法识别的字符序列
        token.code = -1;
        token.value = lexeme;
    } else {
        // 单个无法识别的字符
        token.code = -1;
        token.value = string(1, input[pos]);
        pos++;
        col++;
    }
    
    return token;
}

// 词法分析主函数
vector<Token> lexicalAnalysis(const string& input) {
    vector<Token> tokens;
    int pos = 0;
    int line = 1;
    int col = 1;
    
    while (pos < input.length()) {
        Token token = getNextToken(input, pos, line, col);
        if (token.code >= 0) {
            tokens.push_back(token);
        } else if (!token.value.empty()) {
            cerr << "Error at line " << token.line << ", column " << token.column 
                 << ": unrecognized token '" << token.value << "'" << endl;
        }
    }
    
    return tokens;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cerr << "Usage: " << argv[0] << " <source_file> [output_file]" << endl;
        return 1;
    }
    
    // 读取源文件
    ifstream inFile(argv[1]);
    if (!inFile) {
        cerr << "Error: Cannot open file " << argv[1] << endl;
        return 1;
    }
    
    string input((istreambuf_iterator<char>(inFile)), istreambuf_iterator<char>());
    inFile.close();
    
    // 词法分析
    vector<Token> tokens = lexicalAnalysis(input);
    
    // 输出结果
    ostream* out = &cout;
    ofstream outFile;
    if (argc >= 3) {
        outFile.open(argv[2]);
        if (outFile) {
            out = &outFile;
        }
    }
    
    for (const Token& token : tokens) {
        *out << token.code << " " << token.value << endl;
    }
    
    if (outFile.is_open()) {
        outFile.close();
    }
    
    return 0;
}
)";
    
    return code;
}

QVector<Token> LexerGenerator::analyze(const DFAGraph& dfa, const QString& source)
{
    QVector<Token> tokens;
    int pos = 0;
    int line = 1;
    int col = 1;
    
    // 检查DFA是否能识别花括号（用于区分TINY注释和Mini-C花括号）
    bool dfaRecognizesBrace = false;
    if (dfa.startState >= 0 && dfa.startState < dfa.states.size()) {
        dfaRecognizesBrace = dfa.states[dfa.startState].transitions.contains(QChar('{'));
    }
    
    while (pos < source.length()) {
        // 跳过空白字符和注释
        while (pos < source.length()) {
            QChar c = source[pos];
            if (c == ' ' || c == '\t' || c == '\r') {
                col++;
                pos++;
            } else if (c == '\n') {
                line++;
                col = 1;
                pos++;
            } else if (c == '{' && !dfaRecognizesBrace) {
                // 只有当DFA不识别花括号时，才当作TINY注释处理
                // 跳过TINY注释 {comment}
                pos++;
                col++;
                while (pos < source.length() && source[pos] != '}') {
                    if (source[pos] == '\n') {
                        line++;
                        col = 1;
                    } else {
                        col++;
                    }
                    pos++;
                }
                if (pos < source.length()) {
                    pos++; // 跳过 '}'
                    col++;
                }
            } else if (c == '/' && pos + 1 < source.length() && source[pos + 1] == '/') {
                // 跳过Mini-C行注释 //comment
                pos += 2;
                col += 2;
                while (pos < source.length() && source[pos] != '\n') {
                    pos++;
                    col++;
                }
                // 不跳过换行符，让下一轮循环处理
            } else {
                break;
            }
        }
        
        if (pos >= source.length()) break;
        
        int startLine = line;
        int startCol = col;
        int state = dfa.startState;
        int lastAcceptState = -1;
        int lastAcceptPos = -1;
        QString lexeme;
        int startPos = pos;
        
        // DFA模拟
        while (pos < source.length()) {
            QChar c = source[pos];
            
            if (state >= 0 && state < dfa.states.size() &&
                dfa.states[state].transitions.contains(c)) {
                state = dfa.states[state].transitions[c];
                lexeme += c;
                pos++;
                col++;
                
                if (state >= 0 && state < dfa.states.size() &&
                    dfa.states[state].isAccept) {
                    lastAcceptState = state;
                    lastAcceptPos = pos;
                }
            } else {
                break;
            }
        }
        
        // 处理结果
        if (lastAcceptState >= 0) {
            Token token;
            token.name = dfa.states[lastAcceptState].tokenName;
            token.code = dfa.states[lastAcceptState].tokenCode;
            token.value = lexeme.left(lastAcceptPos - startPos);
            token.line = startLine;
            token.column = startCol;
            tokens.append(token);
            pos = lastAcceptPos;
        } else if (!lexeme.isEmpty()) {
            // 错误处理：跳过无法识别的字符
            qWarning() << "Unrecognized token at line" << startLine 
                       << "column" << startCol << ":" << lexeme;
            pos = startPos + 1;
            col = startCol + 1;
        } else {
            // 单个无法识别的字符
            qWarning() << "Unrecognized character at line" << line 
                       << "column" << col << ":" << source[pos];
            pos++;
            col++;
        }
    }
    
    return tokens;
}
