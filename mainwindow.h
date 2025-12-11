/**
 * @file mainwindow.h
 * @brief 主窗口头文件
 * @version 1.0.0
 * @author 何华锐
 * @date 2025年11月
 * 
 * 版本历史:
 *   v1.0.0 - 初始版本，实现主界面框架
 */

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTabWidget>
#include <QTextEdit>
#include <QTableWidget>
#include <QTreeWidget>
#include <QPushButton>
#include <QSplitter>
#include <QLabel>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QFileDialog>
#include <QMessageBox>
#include <QStackedWidget>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QCheckBox>
#include <QProcess>

#include "common/types.h"
#include "lexer/regex_parser.h"
#include "lexer/nfa.h"
#include "lexer/dfa.h"
#include "lexer/dfa_minimizer.h"
#include "lexer/lexer_generator.h"
#include "parser/grammar_parser.h"
#include "parser/first_follow.h"
#include "parser/lr0_dfa.h"
#include "parser/lr1_dfa.h"
#include "parser/lr1_parser.h"
#include "parser/syntax_tree.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

/**
 * @class MainWindow
 * @brief 主窗口类，管理整个应用程序的界面和交互
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    /**
     * @brief 构造函数
     * @param parent 父窗口指针
     */
    MainWindow(QWidget *parent = nullptr);
    
    /**
     * @brief 析构函数
     */
    ~MainWindow();

private slots:
    // ==================== 文件操作槽函数 ====================
    void onOpenRegexFile();         // 打开正则表达式文件
    void onSaveRegexFile();         // 保存正则表达式文件
    void onOpenGrammarFile();       // 打开文法文件
    void onSaveGrammarFile();       // 保存文法文件
    void onOpenSourceFile();        // 打开源程序文件
    void onOpenLexFile();           // 打开词法分析结果文件
    void onSaveLexResult();         // 保存词法分析结果
    void onSaveLexerCode();         // 保存生成的词法分析程序代码
    
    // ==================== 词法分析槽函数 ====================
    void onParseRegex();            // 解析正则表达式
    void onBuildNFA();              // 构建NFA
    void onBuildDFA();              // 构建DFA
    void onMinimizeDFA();           // 最小化DFA
    void onGenerateLexer();         // 生成词法分析程序
    void onCompileLexer();          // 编译词法分析程序
    void onRunLexer();              // 运行词法分析
    
    // ==================== 语法分析槽函数 ====================
    void onParseGrammar();          // 解析文法
    void onComputeFirstFollow();    // 计算First和Follow集
    void onBuildLR0DFA();           // 构建LR(0) DFA
    void onCheckSLR1();             // 检查是否为SLR(1)文法
    void onBuildLR1DFA();           // 构建LR(1) DFA
    void onBuildLR1Table();         // 构建LR(1)分析表
    void onRunParser();             // 运行语法分析
    void onRunAll();                // 完整分析（词法+语法）
    
    // ==================== 辅助槽函数 ====================
    void onAbout();                 // 关于对话框
    void onChangeTreeStyle();       // 切换语法树显示样式

private:
    Ui::MainWindow *ui;
    
    // ==================== 界面组件 ====================
    QTabWidget *m_mainTabWidget;        // 主标签页
    
    // 词法分析相关组件
    QTextEdit *m_regexEdit;             // 正则表达式编辑器
    QTableWidget *m_nfaTable;           // NFA状态转换表
    QTableWidget *m_dfaTable;           // DFA状态转换表
    QTableWidget *m_minDfaTable;        // 最小化DFA状态转换表
    QTextEdit *m_lexerCodeEdit;         // 词法分析程序代码
    QTableWidget *m_tokenTable;         // 词法分析结果表
    QCheckBox *m_useExternalLexer;      // 使用外部编译器运行复选框
    QString m_compiledLexerPath;        // 编译后的词法分析程序路径
    
    // 语法分析相关组件
    QTextEdit *m_grammarEdit;           // 文法编辑器
    QTableWidget *m_firstTable;         // First集表
    QTableWidget *m_followTable;        // Follow集表
    QTableWidget *m_lr0Table;           // LR(0) DFA表
    QTextEdit *m_slr1ResultEdit;        // SLR(1)判断结果
    QTableWidget *m_lr1DfaTable;        // LR(1) DFA表
    QTableWidget *m_lr1ParseTable;      // LR(1)分析表
    QTableWidget *m_parseStepTable;     // 语法分析步骤表
    QTreeWidget *m_syntaxTree;          // 语法树显示（树形模式）
    QStackedWidget *m_syntaxTreeStack;  // 语法树显示切换
    QGraphicsView *m_graphicsView;      // 语法树图形视图
    QGraphicsScene *m_graphicsScene;    // 语法树图形场景
    bool m_treeViewMode;                // 当前是否为树形视图模式
    
    // 源程序编辑器
    QTextEdit *m_sourceEdit;            // 源程序编辑器
    
    // ==================== 数据成员 ====================
    QVector<RegexDef> m_regexDefs;      // 正则表达式定义列表
    NFAGraph m_nfa;                     // NFA图
    DFAGraph m_dfa;                     // DFA图
    DFAGraph m_minDfa;                  // 最小化DFA图
    QString m_lexerCode;                // 生成的词法分析程序代码
    QVector<Token> m_tokens;            // 词法分析结果
    
    QVector<Production> m_productions;  // 产生式列表
    QMap<QString, QSet<QString>> m_firstSets;   // First集
    QMap<QString, QSet<QString>> m_followSets;  // Follow集
    QVector<LR0State> m_lr0States;      // LR(0)状态
    QVector<LR1State> m_lr1States;      // LR(1)状态
    QMap<QPair<int, QString>, LRAction> m_actionTable;  // ACTION表
    QMap<QPair<int, QString>, int> m_gotoTable;         // GOTO表
    QVector<ParseStep> m_parseSteps;    // 语法分析步骤
    SyntaxTreeNodePtr m_syntaxTreeRoot; // 语法树根节点
    
    // ==================== 辅助对象 ====================
    RegexParser *m_regexParser;         // 正则表达式解析器
    NFABuilder *m_nfaBuilder;           // NFA构建器
    DFABuilder *m_dfaBuilder;           // DFA构建器
    DFAMinimizer *m_dfaMinimizer;       // DFA最小化器
    LexerGenerator *m_lexerGenerator;   // 词法分析程序生成器
    GrammarParser *m_grammarParser;     // 文法解析器
    FirstFollowCalculator *m_ffCalc;    // First/Follow计算器
    LR0DFABuilder *m_lr0Builder;        // LR(0) DFA构建器
    LR1DFABuilder *m_lr1Builder;        // LR(1) DFA构建器
    LR1Parser *m_lr1Parser;             // LR(1)语法分析器
    
    // ==================== 私有方法 ====================
    void setupUI();                     // 初始化界面
    void setupMenuBar();                // 设置菜单栏
    void setupToolBar();                // 设置工具栏
    void setupLexerTab();               // 设置词法分析标签页
    void setupParserTab();              // 设置语法分析标签页
    void setupConnections();            // 设置信号槽连接
    
    void updateNFATable();              // 更新NFA表格显示
    void updateDFATable();              // 更新DFA表格显示
    void updateMinDFATable();           // 更新最小化DFA表格显示
    QString getCharLabel(QChar c);      // 获取字符的显示标签
    QMap<QString, QList<QChar>> groupCharacters(const QSet<QChar>& charSet);  // 对字符进行分组
    void updateTokenTable();            // 更新词法分析结果表格
    void updateFirstFollowTables();     // 更新First/Follow表格
    void updateLR0Table();              // 更新LR(0)表格
    void updateLR1DFATable();           // 更新LR(1) DFA表格
    void updateLR1ParseTable();         // 更新LR(1)分析表
    void updateParseStepTable();        // 更新语法分析步骤表
    void updateSyntaxTree();            // 更新语法树显示
    
    void buildSyntaxTreeWidget(QTreeWidgetItem *parent, SyntaxTreeNodePtr node);
    void drawSyntaxTreeGraphics();  // 绘制图形化语法树
    void drawTreeNode(SyntaxTreeNodePtr node, qreal x, qreal y, qreal width, int depth);
    int countLeaves(SyntaxTreeNodePtr node);  // 计算叶子节点数量
    
    // 外部词法分析器运行
    bool runExternalLexer();            // 使用编译后的词法分析程序运行
    QVector<Token> parseExternalOutput(const QString& output);  // 解析外部程序输出
};

#endif // MAINWINDOW_H
