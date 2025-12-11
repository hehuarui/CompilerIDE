/**
 * @file mainwindow.cpp
 * @brief 主窗口实现文件
 * @version 2.0.0
 * @author 何华锐
 * @date 2025年11月
 *
 * 版本历史:
 *   v1.0.0 - 初始版本
 *   v2.0.0 - 完善所有任务要求的界面功能
 */

#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QProcess>
#include <QDir>
#include <QTextStream>
#include <QGraphicsEllipseItem>
#include <QGraphicsTextItem>
#include <QGraphicsLineItem>
#include <QPen>
#include <QBrush>
#include <QFont>
#include <QHeaderView>
#include <QRegularExpression>
#include <QDebug>
#include <QSplitter>
#include <QScrollArea>
#include <QCoreApplication>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_treeViewMode(true)
    , m_useExternalLexer(nullptr)
{
    ui->setupUi(this);

    // 初始化辅助对象
    m_regexParser = new RegexParser(this);
    m_nfaBuilder = new NFABuilder(this);
    m_dfaBuilder = new DFABuilder(this);
    m_dfaMinimizer = new DFAMinimizer(this);
    m_lexerGenerator = new LexerGenerator(this);
    m_grammarParser = new GrammarParser(this);
    m_ffCalc = new FirstFollowCalculator(this);
    m_lr0Builder = new LR0DFABuilder(this);
    m_lr1Builder = new LR1DFABuilder(this);
    m_lr1Parser = new LR1Parser(this);

    setupUI();
    setupMenuBar();
    setupToolBar();
    setupConnections();

    setWindowTitle("编译原理课程设计 - 词法分析器 & 语法分析器");
    resize(1400, 900);
}

MainWindow::~MainWindow() { delete ui; }

/**
 * @brief 初始化界面布局 - 完整实现所有任务要求
 */
void MainWindow::setupUI()
{
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QHBoxLayout *mainLayout = new QHBoxLayout(centralWidget);
    mainLayout->setSpacing(5);
    mainLayout->setContentsMargins(5, 5, 5, 5);

    // ========== 左侧面板：编辑区 ==========
    QSplitter *leftSplitter = new QSplitter(Qt::Vertical);
    leftSplitter->setMinimumWidth(350);
    leftSplitter->setMaximumWidth(450);

    // 正则表达式编辑区
    QGroupBox *regexGroup = new QGroupBox("正则表达式定义");
    QVBoxLayout *regexLayout = new QVBoxLayout(regexGroup);
    m_regexEdit = new QTextEdit();
    m_regexEdit->setStyleSheet(
        "QTextEdit { background-color: #fff8e1; font-family: Consolas, 'Courier New', monospace; font-size: 11px; }");
    m_regexEdit->setPlaceholderText(
        "输入正则表达式定义，格式如：\n"
        "digit=[0-9]\n"
        "letter=[A-Za-z]\n"
        "_num100=(\\+|-)?digit+\n"
        "_ID101=letter(letter|digit)*\n"
        "_special200S=\\+|-|\\*|/|=|<");
    regexLayout->addWidget(m_regexEdit);
    leftSplitter->addWidget(regexGroup);

    // 文法编辑区
    QGroupBox *grammarGroup = new QGroupBox("BNF文法定义");
    QVBoxLayout *grammarLayout = new QVBoxLayout(grammarGroup);
    m_grammarEdit = new QTextEdit();
    m_grammarEdit->setStyleSheet(
        "QTextEdit { background-color: #e8f5e9; font-family: Consolas, 'Courier New', monospace; font-size: 11px; }");
    m_grammarEdit->setPlaceholderText(
        "输入BNF文法，格式如：\n"
        "exp -> exp addop term | term\n"
        "addop -> + | -\n"
        "term -> term mulop factor | factor\n"
        "mulop -> * | /\n"
        "factor -> ( exp ) | n\n\n"
        "说明：第一个非终结符为开始符号，#表示空串");
    grammarLayout->addWidget(m_grammarEdit);
    leftSplitter->addWidget(grammarGroup);

    // 源程序编辑区
    QGroupBox *sourceGroup = new QGroupBox("源程序");
    QVBoxLayout *sourceLayout = new QVBoxLayout(sourceGroup);
    m_sourceEdit = new QTextEdit();
    m_sourceEdit->setStyleSheet(
        "QTextEdit { background-color: #e3f2fd; font-family: Consolas, 'Courier New', monospace; font-size: 11px; }");
    m_sourceEdit->setPlaceholderText("请打开或输入源程序...");
    sourceLayout->addWidget(m_sourceEdit);
    leftSplitter->addWidget(sourceGroup);

    mainLayout->addWidget(leftSplitter);

    // ========== 右侧：分析结果标签页 ==========
    m_mainTabWidget = new QTabWidget();

    setupLexerTab();
    setupParserTab();

    mainLayout->addWidget(m_mainTabWidget, 1);
}


/**
 * @brief 设置词法分析标签页 - 包含所有词法分析相关的子标签
 */
void MainWindow::setupLexerTab()
{
    QWidget *lexerTab = new QWidget();
    QVBoxLayout *lexerLayout = new QVBoxLayout(lexerTab);

    // 词法分析子标签页
    QTabWidget *lexerSubTab = new QTabWidget();

    // 1. NFA状态转换表
    QWidget *nfaWidget = new QWidget();
    QVBoxLayout *nfaLayout = new QVBoxLayout(nfaWidget);
    m_nfaTable = new QTableWidget();
    m_nfaTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_nfaTable->setStyleSheet("QTableWidget { background-color: #fff3e0; font-size: 11px; }");
    m_nfaTable->horizontalHeader()->setStretchLastSection(true);
    nfaLayout->addWidget(new QLabel("NFA状态转换表（ε表示空转换）"));
    nfaLayout->addWidget(m_nfaTable);
    lexerSubTab->addTab(nfaWidget, "NFA");

    // 2. DFA状态转换表
    QWidget *dfaWidget = new QWidget();
    QVBoxLayout *dfaLayout = new QVBoxLayout(dfaWidget);
    m_dfaTable = new QTableWidget();
    m_dfaTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_dfaTable->setStyleSheet("QTableWidget { background-color: #e8f5e9; font-size: 11px; }");
    m_dfaTable->horizontalHeader()->setStretchLastSection(true);
    dfaLayout->addWidget(new QLabel("DFA状态转换表"));
    dfaLayout->addWidget(m_dfaTable);
    lexerSubTab->addTab(dfaWidget, "DFA");

    // 3. 最小化DFA状态转换表
    QWidget *minDfaWidget = new QWidget();
    QVBoxLayout *minDfaLayout = new QVBoxLayout(minDfaWidget);
    m_minDfaTable = new QTableWidget();
    m_minDfaTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_minDfaTable->setStyleSheet("QTableWidget { background-color: #e3f2fd; font-size: 11px; }");
    m_minDfaTable->horizontalHeader()->setStretchLastSection(true);
    minDfaLayout->addWidget(new QLabel("最小化DFA状态转换表"));
    minDfaLayout->addWidget(m_minDfaTable);
    lexerSubTab->addTab(minDfaWidget, "最小化DFA");

    // 4. 生成的词法分析程序代码
    QWidget *codeWidget = new QWidget();
    QVBoxLayout *codeLayout = new QVBoxLayout(codeWidget);
    m_lexerCodeEdit = new QTextEdit();
    m_lexerCodeEdit->setReadOnly(true);
    m_lexerCodeEdit->setStyleSheet(
        "QTextEdit { background-color: #fafafa; font-family: Consolas, 'Courier New', monospace; font-size: 11px; }");
    codeLayout->addWidget(new QLabel("生成的C++词法分析程序代码"));
    codeLayout->addWidget(m_lexerCodeEdit);

    // 编译和保存按钮
    QHBoxLayout *codeBtnLayout = new QHBoxLayout();
    QPushButton *btnSaveCode = new QPushButton("保存代码");
    QPushButton *btnCompileCode = new QPushButton("编译程序");
    codeBtnLayout->addStretch();
    codeBtnLayout->addWidget(btnSaveCode);
    codeBtnLayout->addWidget(btnCompileCode);
    codeLayout->addLayout(codeBtnLayout);
    connect(btnSaveCode, &QPushButton::clicked, this, &MainWindow::onSaveLexerCode);
    connect(btnCompileCode, &QPushButton::clicked, this, &MainWindow::onCompileLexer);
    lexerSubTab->addTab(codeWidget, "词法分析程序");

    // 5. 词法分析结果
    QWidget *tokenWidget = new QWidget();
    QVBoxLayout *tokenLayout = new QVBoxLayout(tokenWidget);
    m_tokenTable = new QTableWidget();
    m_tokenTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tokenTable->setColumnCount(4);
    m_tokenTable->setHorizontalHeaderLabels({"序号", "单词类型", "单词值", "编码"});
    m_tokenTable->setStyleSheet("QTableWidget { background-color: #d4edda; font-size: 11px; }");
    m_tokenTable->horizontalHeader()->setStretchLastSection(true);
    m_tokenTable->setColumnWidth(0, 60);
    m_tokenTable->setColumnWidth(1, 120);
    m_tokenTable->setColumnWidth(2, 150);
    tokenLayout->addWidget(new QLabel("词法分析结果（单词编码表）"));
    tokenLayout->addWidget(m_tokenTable);
    lexerSubTab->addTab(tokenWidget, "词法分析结果");

    lexerLayout->addWidget(lexerSubTab);

    // 底部操作按钮
    QHBoxLayout *lexerBtnLayout = new QHBoxLayout();
    QPushButton *btnParseRegex = new QPushButton("1.解析正则");
    QPushButton *btnBuildNFA = new QPushButton("2.构建NFA");
    QPushButton *btnBuildDFA = new QPushButton("3.构建DFA");
    QPushButton *btnMinDFA = new QPushButton("4.最小化DFA");
    QPushButton *btnGenCode = new QPushButton("5.生成代码");
    QPushButton *btnRunLexer = new QPushButton("6.运行分析");

    // 外部运行模式复选框
    m_useExternalLexer = new QCheckBox("使用生成的编译器运行");
    m_useExternalLexer->setToolTip("勾选后将使用编译生成的可执行程序进行词法分析，\n"
                                   "而不是使用内置分析器。需要先点击\"编译程序\"。");

    lexerBtnLayout->addWidget(btnParseRegex);
    lexerBtnLayout->addWidget(btnBuildNFA);
    lexerBtnLayout->addWidget(btnBuildDFA);
    lexerBtnLayout->addWidget(btnMinDFA);
    lexerBtnLayout->addWidget(btnGenCode);
    lexerBtnLayout->addWidget(btnRunLexer);
    lexerBtnLayout->addSpacing(20);
    lexerBtnLayout->addWidget(m_useExternalLexer);
    lexerBtnLayout->addStretch();

    connect(btnParseRegex, &QPushButton::clicked, this, &MainWindow::onParseRegex);
    connect(btnBuildNFA, &QPushButton::clicked, this, &MainWindow::onBuildNFA);
    connect(btnBuildDFA, &QPushButton::clicked, this, &MainWindow::onBuildDFA);
    connect(btnMinDFA, &QPushButton::clicked, this, &MainWindow::onMinimizeDFA);
    connect(btnGenCode, &QPushButton::clicked, this, &MainWindow::onGenerateLexer);
    connect(btnRunLexer, &QPushButton::clicked, this, &MainWindow::onRunLexer);

    lexerLayout->addLayout(lexerBtnLayout);

    m_mainTabWidget->addTab(lexerTab, "词法分析");
}


/**
 * @brief 设置语法分析标签页 - 包含所有语法分析相关的子标签
 */
void MainWindow::setupParserTab()
{
    QWidget *parserTab = new QWidget();
    QVBoxLayout *parserLayout = new QVBoxLayout(parserTab);

    // 语法分析子标签页
    QTabWidget *parserSubTab = new QTabWidget();

    // 1. First集和Follow集
    QWidget *ffWidget = new QWidget();
    QHBoxLayout *ffLayout = new QHBoxLayout(ffWidget);

    // First集表
    QVBoxLayout *firstLayout = new QVBoxLayout();
    firstLayout->addWidget(new QLabel("First集"));
    m_firstTable = new QTableWidget();
    m_firstTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_firstTable->setColumnCount(2);
    m_firstTable->setHorizontalHeaderLabels({"非终结符", "First集"});
    m_firstTable->setStyleSheet("QTableWidget { background-color: #fff8e1; font-size: 11px; }");
    m_firstTable->horizontalHeader()->setStretchLastSection(true);
    m_firstTable->setColumnWidth(0, 100);
    firstLayout->addWidget(m_firstTable);
    ffLayout->addLayout(firstLayout);

    // Follow集表
    QVBoxLayout *followLayout = new QVBoxLayout();
    followLayout->addWidget(new QLabel("Follow集"));
    m_followTable = new QTableWidget();
    m_followTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_followTable->setColumnCount(2);
    m_followTable->setHorizontalHeaderLabels({"非终结符", "Follow集"});
    m_followTable->setStyleSheet("QTableWidget { background-color: #e8f5e9; font-size: 11px; }");
    m_followTable->horizontalHeader()->setStretchLastSection(true);
    m_followTable->setColumnWidth(0, 100);
    followLayout->addWidget(m_followTable);
    ffLayout->addLayout(followLayout);

    parserSubTab->addTab(ffWidget, "First/Follow集");

    // 2. LR(0) DFA
    QWidget *lr0Widget = new QWidget();
    QVBoxLayout *lr0Layout = new QVBoxLayout(lr0Widget);
    lr0Layout->addWidget(new QLabel("LR(0) DFA状态图（项目集规范族）"));
    m_lr0Table = new QTableWidget();
    m_lr0Table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_lr0Table->setStyleSheet("QTableWidget { background-color: #fff3e0; font-size: 11px; }");
    m_lr0Table->horizontalHeader()->setStretchLastSection(true);
    lr0Layout->addWidget(m_lr0Table);
    parserSubTab->addTab(lr0Widget, "LR(0) DFA");

    // 3. SLR(1)判断结果
    QWidget *slr1Widget = new QWidget();
    QVBoxLayout *slr1Layout = new QVBoxLayout(slr1Widget);
    slr1Layout->addWidget(new QLabel("SLR(1)文法判断结果"));
    m_slr1ResultEdit = new QTextEdit();
    m_slr1ResultEdit->setReadOnly(true);
    m_slr1ResultEdit->setStyleSheet(
        "QTextEdit { background-color: #fce4ec; font-family: Consolas; font-size: 12px; }");
    slr1Layout->addWidget(m_slr1ResultEdit);
    parserSubTab->addTab(slr1Widget, "SLR(1)判断");

    // 4. LR(1) DFA
    QWidget *lr1DfaWidget = new QWidget();
    QVBoxLayout *lr1DfaLayout = new QVBoxLayout(lr1DfaWidget);
    lr1DfaLayout->addWidget(new QLabel("LR(1) DFA状态图（项目集规范族）"));
    m_lr1DfaTable = new QTableWidget();
    m_lr1DfaTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_lr1DfaTable->setStyleSheet("QTableWidget { background-color: #e3f2fd; font-size: 11px; }");
    m_lr1DfaTable->horizontalHeader()->setStretchLastSection(true);
    lr1DfaLayout->addWidget(m_lr1DfaTable);
    parserSubTab->addTab(lr1DfaWidget, "LR(1) DFA");

    // 5. LR(1)分析表
    QWidget *lr1TableWidget = new QWidget();
    QVBoxLayout *lr1TableLayout = new QVBoxLayout(lr1TableWidget);
    lr1TableLayout->addWidget(new QLabel("LR(1)分析表（ACTION表和GOTO表）"));
    m_lr1ParseTable = new QTableWidget();
    m_lr1ParseTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_lr1ParseTable->setStyleSheet("QTableWidget { background-color: #f3e5f5; font-size: 11px; }");
    m_lr1ParseTable->horizontalHeader()->setStretchLastSection(true);
    lr1TableLayout->addWidget(m_lr1ParseTable);
    parserSubTab->addTab(lr1TableWidget, "LR(1)分析表");

    // 6. 语法分析步骤
    QWidget *stepWidget = new QWidget();
    QVBoxLayout *stepLayout = new QVBoxLayout(stepWidget);
    stepLayout->addWidget(new QLabel("语法分析过程（逐步显示）"));
    m_parseStepTable = new QTableWidget();
    m_parseStepTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_parseStepTable->setColumnCount(5);
    m_parseStepTable->setHorizontalHeaderLabels({"步骤", "状态栈", "符号栈", "剩余输入", "动作"});
    m_parseStepTable->setStyleSheet("QTableWidget { background-color: #e0f7fa; font-size: 11px; }");
    m_parseStepTable->horizontalHeader()->setStretchLastSection(true);
    m_parseStepTable->setColumnWidth(0, 50);
    m_parseStepTable->setColumnWidth(1, 150);
    m_parseStepTable->setColumnWidth(2, 200);
    m_parseStepTable->setColumnWidth(3, 200);
    stepLayout->addWidget(m_parseStepTable);
    parserSubTab->addTab(stepWidget, "分析步骤");

    // 7. 语法树显示
    QWidget *treeWidget = new QWidget();
    QVBoxLayout *treeLayout = new QVBoxLayout(treeWidget);
    treeLayout->addWidget(new QLabel("语法树（支持树形和图形两种显示模式）"));

    m_syntaxTreeStack = new QStackedWidget();

    // 树形视图
    m_syntaxTree = new QTreeWidget();
    m_syntaxTree->setHeaderHidden(true);
    m_syntaxTree->setStyleSheet(
        "QTreeWidget { background-color: #d4edda; font-family: Consolas; font-size: 12px; }");
    m_syntaxTreeStack->addWidget(m_syntaxTree);

    // 图形视图
    m_graphicsView = new QGraphicsView();
    m_graphicsScene = new QGraphicsScene(this);
    m_graphicsView->setScene(m_graphicsScene);
    m_graphicsView->setStyleSheet("QGraphicsView { background-color: #d4edda; }");
    m_graphicsView->setRenderHint(QPainter::Antialiasing);
    m_graphicsView->setDragMode(QGraphicsView::ScrollHandDrag);
    m_graphicsView->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_graphicsView->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_graphicsView->setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    m_syntaxTreeStack->addWidget(m_graphicsView);

    treeLayout->addWidget(m_syntaxTreeStack);

    QHBoxLayout *treeBtnLayout = new QHBoxLayout();
    treeBtnLayout->addStretch();
    QPushButton *btnChangeStyle = new QPushButton("切换显示模式");
    btnChangeStyle->setObjectName("btnChangeStyle");
    treeBtnLayout->addWidget(btnChangeStyle);
    treeLayout->addLayout(treeBtnLayout);

    parserSubTab->addTab(treeWidget, "语法树");

    parserLayout->addWidget(parserSubTab);

    // 底部操作按钮
    QHBoxLayout *parserBtnLayout = new QHBoxLayout();
    QPushButton *btnParseGrammar = new QPushButton("1.解析文法");
    QPushButton *btnFirstFollow = new QPushButton("2.First/Follow");
    QPushButton *btnLR0 = new QPushButton("3.LR(0) DFA");
    QPushButton *btnSLR1 = new QPushButton("4.SLR(1)检查");
    QPushButton *btnLR1DFA = new QPushButton("5.LR(1) DFA");
    QPushButton *btnLR1Table = new QPushButton("6.分析表");
    QPushButton *btnRunParser = new QPushButton("7.运行分析");

    parserBtnLayout->addWidget(btnParseGrammar);
    parserBtnLayout->addWidget(btnFirstFollow);
    parserBtnLayout->addWidget(btnLR0);
    parserBtnLayout->addWidget(btnSLR1);
    parserBtnLayout->addWidget(btnLR1DFA);
    parserBtnLayout->addWidget(btnLR1Table);
    parserBtnLayout->addWidget(btnRunParser);
    parserBtnLayout->addStretch();

    connect(btnParseGrammar, &QPushButton::clicked, this, &MainWindow::onParseGrammar);
    connect(btnFirstFollow, &QPushButton::clicked, this, &MainWindow::onComputeFirstFollow);
    connect(btnLR0, &QPushButton::clicked, this, &MainWindow::onBuildLR0DFA);
    connect(btnSLR1, &QPushButton::clicked, this, &MainWindow::onCheckSLR1);
    connect(btnLR1DFA, &QPushButton::clicked, this, &MainWindow::onBuildLR1DFA);
    connect(btnLR1Table, &QPushButton::clicked, this, &MainWindow::onBuildLR1Table);
    connect(btnRunParser, &QPushButton::clicked, this, &MainWindow::onRunParser);

    parserLayout->addLayout(parserBtnLayout);

    m_mainTabWidget->addTab(parserTab, "语法分析");
}


/**
 * @brief 设置菜单栏
 */
void MainWindow::setupMenuBar()
{
    QMenu *fileMenu = menuBar()->addMenu("文件(&F)");

    QAction *openRegex = fileMenu->addAction("打开词法规则文件...");
    QAction *saveRegex = fileMenu->addAction("保存词法规则文件...");
    fileMenu->addSeparator();
    QAction *openGrammar = fileMenu->addAction("打开文法文件...");
    QAction *saveGrammar = fileMenu->addAction("保存文法文件...");
    fileMenu->addSeparator();
    QAction *openSource = fileMenu->addAction("打开源程序...");
    QAction *openLex = fileMenu->addAction("打开词法结果文件(.lex)...");
    fileMenu->addSeparator();
    QAction *saveLex = fileMenu->addAction("保存词法分析结果...");
    fileMenu->addSeparator();
    QAction *exitAction = fileMenu->addAction("退出(&X)");

    connect(openRegex, &QAction::triggered, this, &MainWindow::onOpenRegexFile);
    connect(saveRegex, &QAction::triggered, this, &MainWindow::onSaveRegexFile);
    connect(openGrammar, &QAction::triggered, this, &MainWindow::onOpenGrammarFile);
    connect(saveGrammar, &QAction::triggered, this, &MainWindow::onSaveGrammarFile);
    connect(openSource, &QAction::triggered, this, &MainWindow::onOpenSourceFile);
    connect(openLex, &QAction::triggered, this, &MainWindow::onOpenLexFile);
    connect(saveLex, &QAction::triggered, this, &MainWindow::onSaveLexResult);
    connect(exitAction, &QAction::triggered, this, &QMainWindow::close);

    QMenu *runMenu = menuBar()->addMenu("运行(&R)");
    QAction *runLexer = runMenu->addAction("词法分析");
    QAction *runParser = runMenu->addAction("语法分析");
    QAction *runAll = runMenu->addAction("完整分析（词法+语法）");
    connect(runLexer, &QAction::triggered, this, &MainWindow::onRunLexer);
    connect(runParser, &QAction::triggered, this, &MainWindow::onRunParser);
    connect(runAll, &QAction::triggered, this, &MainWindow::onRunAll);

    QMenu *helpMenu = menuBar()->addMenu("帮助(&H)");
    QAction *aboutAction = helpMenu->addAction("关于(&A)");
    connect(aboutAction, &QAction::triggered, this, &MainWindow::onAbout);
}

/**
 * @brief 设置工具栏
 */
void MainWindow::setupToolBar()
{
    QToolBar *toolBar = addToolBar("主工具栏");
    toolBar->setIconSize(QSize(24, 24));

    toolBar->addAction("📂 打开源程序", this, &MainWindow::onOpenSourceFile);
    toolBar->addAction("💾 保存结果", this, &MainWindow::onSaveLexResult);
    toolBar->addSeparator();
    toolBar->addAction("📝 词法规则", this, &MainWindow::onOpenRegexFile);
    toolBar->addAction("📖 文法", this, &MainWindow::onOpenGrammarFile);
    toolBar->addAction("📄 词法文件", this, &MainWindow::onOpenLexFile);
    toolBar->addSeparator();
    toolBar->addAction("▶ 词法分析", this, &MainWindow::onRunLexer);
    toolBar->addAction("▶ 语法分析", this, &MainWindow::onRunParser);
    toolBar->addAction("▶▶ 完整分析", this, &MainWindow::onRunAll);
}

/**
 * @brief 设置信号槽连接
 */
void MainWindow::setupConnections()
{
    QPushButton *btnChangeStyle = findChild<QPushButton*>("btnChangeStyle");
    if (btnChangeStyle) {
        connect(btnChangeStyle, &QPushButton::clicked, this, &MainWindow::onChangeTreeStyle);
    }
    // 源程序修改时，清空旧的词法结果，强制重新分析
    connect(m_sourceEdit, &QTextEdit::textChanged, this, [this](){ m_tokens.clear(); });
}

/**
 * @brief 切换语法树显示样式
 */
void MainWindow::onChangeTreeStyle()
{
    m_treeViewMode = !m_treeViewMode;

    if (m_treeViewMode) {
        m_syntaxTreeStack->setCurrentIndex(0);
        updateSyntaxTree();
    } else {
        m_syntaxTreeStack->setCurrentIndex(1);
        drawSyntaxTreeGraphics();
    }
}

// ==================== 文件操作槽函数实现 ====================

void MainWindow::onOpenRegexFile()
{
    QString fileName = QFileDialog::getOpenFileName(this, "打开词法规则文件",
                                                    "", "文本文件 (*.txt);;所有文件 (*)");
    if (!fileName.isEmpty()) {
        QFile file(fileName);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QString content = QString::fromUtf8(file.readAll());
            file.close();
            m_regexEdit->setText(content);
            statusBar()->showMessage("已加载词法规则: " + fileName, 3000);
        }
    }
}

void MainWindow::onSaveRegexFile()
{
    QString fileName = QFileDialog::getSaveFileName(this, "保存词法规则文件",
                                                    "regex.txt", "文本文件 (*.txt);;所有文件 (*)");
    if (!fileName.isEmpty()) {
        QFile file(fileName);
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QTextStream out(&file);
            out << m_regexEdit->toPlainText();
            file.close();
            statusBar()->showMessage("已保存: " + fileName, 3000);
        }
    }
}

void MainWindow::onOpenGrammarFile()
{
    QString fileName = QFileDialog::getOpenFileName(this, "打开文法文件",
                                                    "", "文本文件 (*.txt *.bnf);;所有文件 (*)");
    if (!fileName.isEmpty()) {
        QFile file(fileName);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QString content = QString::fromUtf8(file.readAll());
            file.close();
            m_grammarEdit->setText(content);
            statusBar()->showMessage("已加载文法: " + fileName, 3000);
        }
    }
}

void MainWindow::onSaveGrammarFile()
{
    QString fileName = QFileDialog::getSaveFileName(this, "保存文法文件",
                                                    "grammar.txt", "文本文件 (*.txt *.bnf);;所有文件 (*)");
    if (!fileName.isEmpty()) {
        QFile file(fileName);
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QTextStream out(&file);
            out << m_grammarEdit->toPlainText();
            file.close();
            statusBar()->showMessage("已保存: " + fileName, 3000);
        }
    }
}

void MainWindow::onOpenSourceFile()
{
    QString fileName = QFileDialog::getOpenFileName(this, "打开源程序文件",
                                                    "", "所有文件 (*);;TINY源文件 (*.tny);;Mini-C源文件 (*.mc *.c)");
    if (!fileName.isEmpty()) {
        QFile file(fileName);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            m_sourceEdit->setText(QString::fromUtf8(file.readAll()));
            file.close();
            statusBar()->showMessage("已打开: " + fileName, 3000);
        }
    }
}

void MainWindow::onOpenLexFile()
{
    // 检查是否已解析词法规则
    if (m_regexDefs.isEmpty()) {
        QMessageBox::information(this, "建议",
                                 "建议先执行【1.解析正则】，以便系统能将数字编码还原为单词名称。\n"
                                 "否则语法分析器可能无法识别这些单词。");
    }

    QString fileName = QFileDialog::getOpenFileName(this, "打开词法分析结果文件",
                                                    "", "词法文件 (*.lex);;所有文件 (*)");
    if (!fileName.isEmpty()) {
        QFile file(fileName);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QString content = QString::fromUtf8(file.readAll());
            file.close();

            // 直接调用统一的解析函数，复用映射逻辑
            m_tokens = parseExternalOutput(content);

            updateTokenTable();
            statusBar()->showMessage("已加载词法文件: " + fileName +
                                         QString(" (%1个单词)").arg(m_tokens.size()), 3000);
        }
    }
}

void MainWindow::onSaveLexResult()
{
    if (m_tokens.isEmpty()) {
        QMessageBox::warning(this, "警告", "没有词法分析结果可保存！");
        return;
    }

    QString fileName = QFileDialog::getSaveFileName(this, "保存词法分析结果",
                                                    "output.lex", "词法文件 (*.lex);;所有文件 (*)");
    if (!fileName.isEmpty()) {
        QFile file(fileName);
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QTextStream out(&file);
            for (const Token& token : m_tokens) {
                out << token.code << " " << token.value << "\n";
            }
            file.close();
            statusBar()->showMessage("已保存: " + fileName, 3000);
        }
    }
}

void MainWindow::onSaveLexerCode()
{
    if (m_lexerCode.isEmpty()) {
        QMessageBox::warning(this, "警告", "请先生成词法分析程序代码！");
        return;
    }

    QString fileName = QFileDialog::getSaveFileName(this, "保存词法分析程序",
                                                    "lexer.cpp", "C++源文件 (*.cpp);;所有文件 (*)");
    if (!fileName.isEmpty()) {
        QFile file(fileName);
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QTextStream out(&file);
            out << m_lexerCode;
            file.close();
            statusBar()->showMessage("已保存: " + fileName, 3000);
        }
    }
}


// ==================== 词法分析槽函数实现 ====================

void MainWindow::onParseRegex()
{
    QString content = m_regexEdit->toPlainText();
    if (content.isEmpty()) {
        QMessageBox::warning(this, "警告", "请先输入或加载正则表达式定义！");
        return;
    }

    m_regexDefs = m_regexParser->parse(content);
    if (m_regexDefs.isEmpty()) {
        QMessageBox::warning(this, "警告", "解析正则表达式失败！请检查格式。");
        return;
    }

    statusBar()->showMessage(QString("解析成功，共 %1 个正则表达式定义").arg(m_regexDefs.size()), 3000);
}

void MainWindow::onBuildNFA()
{
    if (m_regexDefs.isEmpty()) {
        onParseRegex();
        if (m_regexDefs.isEmpty()) return;
    }

    // 设置字符类定义
    m_nfaBuilder->setCharClasses(m_regexParser->getCharClasses());

    m_nfa = m_nfaBuilder->build(m_regexDefs);
    if (m_nfa.states.isEmpty()) {
        QMessageBox::warning(this, "警告", "构建NFA失败！");
        return;
    }

    updateNFATable();
    statusBar()->showMessage(QString("NFA构建成功，共 %1 个状态").arg(m_nfa.states.size()), 3000);
}

void MainWindow::onBuildDFA()
{
    if (m_nfa.states.isEmpty()) {
        onBuildNFA();
        if (m_nfa.states.isEmpty()) return;
    }

    m_dfa = m_dfaBuilder->build(m_nfa);
    if (m_dfa.states.isEmpty()) {
        QMessageBox::warning(this, "警告", "构建DFA失败！");
        return;
    }

    updateDFATable();
    statusBar()->showMessage(QString("DFA构建成功，共 %1 个状态").arg(m_dfa.states.size()), 3000);
}

void MainWindow::onMinimizeDFA()
{
    if (m_dfa.states.isEmpty()) {
        onBuildDFA();
        if (m_dfa.states.isEmpty()) return;
    }

    m_minDfa = m_dfaMinimizer->minimize(m_dfa);
    if (m_minDfa.states.isEmpty()) {
        QMessageBox::warning(this, "警告", "最小化DFA失败！");
        return;
    }

    updateMinDFATable();
    statusBar()->showMessage(QString("DFA最小化成功，共 %1 个状态（原 %2 个）")
                                 .arg(m_minDfa.states.size()).arg(m_dfa.states.size()), 3000);
}

void MainWindow::onGenerateLexer()
{
    if (m_minDfa.states.isEmpty()) {
        onMinimizeDFA();
        if (m_minDfa.states.isEmpty()) return;
    }

    m_lexerCode = m_lexerGenerator->generate(m_minDfa, m_regexDefs);
    m_lexerCodeEdit->setText(m_lexerCode);
    statusBar()->showMessage("词法分析程序代码生成成功！", 3000);
}

void MainWindow::onCompileLexer()
{
    if (m_lexerCode.isEmpty()) {
        QMessageBox::warning(this, "警告", "请先生成词法分析程序代码！");
        return;
    }

    // 使用应用程序目录或C:/Temp作为输出目录，避免中文路径问题
    QString outputDir;

#ifdef Q_OS_WIN
    // Windows下优先使用C:/Temp，避免用户目录包含中文
    QDir cTemp("C:/Temp");
    if (!cTemp.exists()) {
        cTemp.mkpath(".");
    }
    if (cTemp.exists()) {
        outputDir = "C:/Temp";
    } else {
        // 如果C:/Temp不可用，使用应用程序目录
        outputDir = QCoreApplication::applicationDirPath();
    }
#else
    outputDir = QDir::tempPath();
#endif

    QString cppFile = outputDir + "/lexer_generated.cpp";
    QString exeFile = outputDir + "/lexer_generated";

#ifdef Q_OS_WIN
    exeFile += ".exe";
#endif

    QFile file(cppFile);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "错误",
                             QString("无法创建临时文件！\n路径：%1\n\n请检查目录权限。").arg(cppFile));
        return;
    }
    QTextStream out(&file);
    out << m_lexerCode;
    file.close();

    // 编译
    QProcess compiler;
    QStringList args;
    args << cppFile << "-o" << exeFile << "-std=c++11";

    statusBar()->showMessage("正在编译...", 0);
    compiler.start("g++", args);
    if (!compiler.waitForFinished(30000)) {
        QMessageBox::warning(this, "错误", "编译超时或g++未安装！\n请确保已安装g++编译器。");
        statusBar()->clearMessage();
        return;
    }

    QString errorOutput = compiler.readAllStandardError();
    if (compiler.exitCode() != 0) {
        QMessageBox::warning(this, "编译错误", "编译失败：\n" + errorOutput);
        statusBar()->clearMessage();
        return;
    }

    // 保存编译后的路径
    m_compiledLexerPath = exeFile;

    QMessageBox::information(this, "成功",
                             QString("编译成功！\n可执行文件：%1\n\n"
                                     "现在可以勾选\"使用生成的编译器运行\"来使用外部程序进行词法分析。").arg(exeFile));
    statusBar()->showMessage("编译成功: " + exeFile, 5000);
}

void MainWindow::onRunLexer()
{
    QString source = m_sourceEdit->toPlainText();
    if (source.isEmpty()) {
        QMessageBox::warning(this, "警告",
                             "请先打开或输入源程序！\n\n"
                             "操作步骤：\n"
                             "1. 点击工具栏\"📂 打开源程序\"或菜单\"文件→打开源程序\"\n"
                             "2. 选择要分析的源程序文件（如 sample.tny）");
        return;
    }

    // 检查是否使用外部编译器运行
    if (m_useExternalLexer && m_useExternalLexer->isChecked()) {
        if (runExternalLexer()) {
            updateTokenTable();
            m_mainTabWidget->setCurrentIndex(0);
            statusBar()->showMessage(QString("外部词法分析完成，共识别 %1 个单词").arg(m_tokens.size()), 3000);
        }
        return;
    }

    // 使用内置分析器
    if (m_minDfa.states.isEmpty()) {
        // 尝试自动构建
        onMinimizeDFA();
        if (m_minDfa.states.isEmpty()) {
            QMessageBox::warning(this, "警告",
                                 "请先加载词法规则并构建DFA！\n\n"
                                 "操作步骤：\n"
                                 "1. 点击工具栏\"📝 词法规则\"加载词法规则文件\n"
                                 "2. 点击\"1.解析正则\"→\"2.构建NFA\"→\"3.构建DFA\"→\"4.最小化DFA\"");
            return;
        }
    }

    m_tokens = m_lexerGenerator->analyze(m_minDfa, source);

    qDebug() << "=== 词法分析结果 ===";
    for (const Token& token : m_tokens) {
        qDebug() << "Token:" << token.name << "Value:" << token.value << "Code:" << token.code;
    }

    updateTokenTable();
    m_mainTabWidget->setCurrentIndex(0);
    statusBar()->showMessage(QString("词法分析完成，共识别 %1 个单词").arg(m_tokens.size()), 3000);
}


// ==================== 语法分析槽函数实现 ====================

void MainWindow::onParseGrammar()
{
    QString content = m_grammarEdit->toPlainText();
    if (content.isEmpty()) {
        QMessageBox::warning(this, "警告", "请先输入或加载BNF文法！");
        return;
    }

    m_productions = m_grammarParser->parse(content);
    if (m_productions.isEmpty()) {
        QMessageBox::warning(this, "警告", "解析文法失败！请检查格式。");
        return;
    }

    // 调试输出
    qDebug() << "=== 解析的产生式 ===";
    for (const Production& prod : m_productions) {
        QStringList rightStrs;
        for (const GrammarSymbol& sym : prod.right) {
            rightStrs << QString("%1(%2)").arg(sym.name).arg(sym.isTerminal ? "T" : "N");
        }
        qDebug() << prod.id << ":" << prod.left.name << "->" << rightStrs.join(" ");
    }

    statusBar()->showMessage(QString("文法解析成功，共 %1 条产生式").arg(m_productions.size()), 3000);
}

void MainWindow::onComputeFirstFollow()
{
    if (m_productions.isEmpty()) {
        onParseGrammar();
        if (m_productions.isEmpty()) return;
    }

    m_ffCalc->compute(m_productions);
    m_firstSets = m_ffCalc->getFirstSets();
    m_followSets = m_ffCalc->getFollowSets();

    updateFirstFollowTables();
    statusBar()->showMessage("First集和Follow集计算完成！", 3000);
}

void MainWindow::onBuildLR0DFA()
{
    if (m_productions.isEmpty()) {
        onParseGrammar();
        if (m_productions.isEmpty()) return;
    }

    m_lr0States = m_lr0Builder->build(m_productions);
    if (m_lr0States.isEmpty()) {
        QMessageBox::warning(this, "警告", "构建LR(0) DFA失败！");
        return;
    }

    updateLR0Table();
    statusBar()->showMessage(QString("LR(0) DFA构建成功，共 %1 个状态").arg(m_lr0States.size()), 3000);
}

void MainWindow::onCheckSLR1()
{
    if (m_lr0States.isEmpty()) {
        onBuildLR0DFA();
        if (m_lr0States.isEmpty()) return;
    }

    if (m_followSets.isEmpty()) {
        onComputeFirstFollow();
    }

    QString result;
    bool isSLR1 = m_lr0Builder->checkSLR1(m_lr0States, m_productions, m_followSets, result);

    m_slr1ResultEdit->clear();
    if (isSLR1) {
        m_slr1ResultEdit->setStyleSheet(
            "QTextEdit { background-color: #c8e6c9; font-family: Consolas; font-size: 12px; }");
        m_slr1ResultEdit->setText("✓ 该文法是SLR(1)文法\n\n" + result);
    } else {
        m_slr1ResultEdit->setStyleSheet(
            "QTextEdit { background-color: #ffcdd2; font-family: Consolas; font-size: 12px; }");
        m_slr1ResultEdit->setText("✗ 该文法不是SLR(1)文法\n\n原因：\n" + result);
    }

    statusBar()->showMessage(isSLR1 ? "该文法是SLR(1)文法" : "该文法不是SLR(1)文法", 3000);
}

void MainWindow::onBuildLR1DFA()
{
    if (m_productions.isEmpty()) {
        onParseGrammar();
        if (m_productions.isEmpty()) return;
    }

    if (m_firstSets.isEmpty()) {
        onComputeFirstFollow();
    }

    m_lr1States = m_lr1Builder->build(m_productions, m_firstSets);
    if (m_lr1States.isEmpty()) {
        QMessageBox::warning(this, "警告", "构建LR(1) DFA失败！");
        return;
    }

    updateLR1DFATable();
    statusBar()->showMessage(QString("LR(1) DFA构建成功，共 %1 个状态").arg(m_lr1States.size()), 3000);
}

void MainWindow::onBuildLR1Table()
{
    if (m_lr1States.isEmpty()) {
        onBuildLR1DFA();
        if (m_lr1States.isEmpty()) return;
    }

    m_actionTable.clear();
    m_gotoTable.clear();
    m_lr1Builder->buildParseTable(m_lr1States, m_productions, m_actionTable, m_gotoTable);

    qDebug() << "=== 分析表 ===";
    qDebug() << "ACTION表项数:" << m_actionTable.size();
    qDebug() << "GOTO表项数:" << m_gotoTable.size();

    updateLR1ParseTable();
    statusBar()->showMessage(QString("LR(1)分析表构建成功，ACTION表 %1 项，GOTO表 %2 项")
                                 .arg(m_actionTable.size()).arg(m_gotoTable.size()), 3000);
}

void MainWindow::onRunParser()
{
    if (m_tokens.isEmpty()) {
        // 先尝试运行词法分析
        onRunLexer();
        if (m_tokens.isEmpty()) return;
    }

    if (m_actionTable.isEmpty()) {
        // 尝试构建分析表
        onBuildLR1Table();
        if (m_actionTable.isEmpty()) {
            QMessageBox::warning(this, "警告",
                                 "请先加载文法并构建LR(1)分析表！\n\n"
                                 "操作步骤：\n"
                                 "1. 点击工具栏\"📖 文法\"加载文法文件\n"
                                 "2. 依次点击\"1.解析文法\"→\"2.First/Follow\"→\"5.LR(1) DFA\"→\"6.分析表\"");
            return;
        }
    }

    m_lr1Parser->setParseTable(m_actionTable, m_gotoTable);
    m_lr1Parser->setProductions(m_productions);

    bool success = m_lr1Parser->parse(m_tokens, m_parseSteps, m_syntaxTreeRoot);

    updateParseStepTable();

    if (m_treeViewMode) {
        updateSyntaxTree();
    } else {
        drawSyntaxTreeGraphics();
    }

    m_mainTabWidget->setCurrentIndex(1);

    if (success) {
        statusBar()->showMessage("语法分析成功！", 3000);
    } else {
        QString errorMsg = "语法分析过程中发现错误！\n\n";
        if (!m_parseSteps.isEmpty()) {
            const ParseStep& lastStep = m_parseSteps.last();
            errorMsg += QString("错误位置：步骤 %1\n").arg(lastStep.stepNum);
            errorMsg += QString("状态栈：%1\n").arg(lastStep.stateStack);
            errorMsg += QString("符号栈：%1\n").arg(lastStep.symbolStack);
            errorMsg += QString("剩余输入：%1\n").arg(lastStep.input);
            errorMsg += QString("动作：%1").arg(lastStep.action);
        }
        QMessageBox::warning(this, "分析失败", errorMsg);
    }
}

void MainWindow::onRunAll()
{
    // 完整分析：词法分析 + 语法分析
    onRunLexer();
    if (!m_tokens.isEmpty()) {
        onRunParser();
    }
}

void MainWindow::onAbout()
{
    QMessageBox::about(this, "关于",
                       "编译原理课程设计\n\n"
                       "功能：\n"
                       "【词法分析】\n"
                       "  - 正则表达式解析\n"
                       "  - NFA构建与显示\n"
                       "  - DFA构建与显示\n"
                       "  - DFA最小化\n"
                       "  - 词法分析程序生成\n"
                       "  - 词法分析执行\n\n"
                       "【语法分析】\n"
                       "  - BNF文法解析\n"
                       "  - First/Follow集计算\n"
                       "  - LR(0) DFA构建\n"
                       "  - SLR(1)文法判断\n"
                       "  - LR(1) DFA构建\n"
                       "  - LR(1)分析表生成\n"
                       "  - 语法分析执行\n"
                       "  - 语法树生成与显示\n\n"
                       "版本: 2.0.0\n"
                       "作者: 何华锐");
}


// ==================== 界面更新函数实现 ====================

/**
 * @brief 获取字符的显示标签
 * 数字显示为num，字母显示为letter，其他字符原样显示
 */
QString MainWindow::getCharLabel(QChar c)
{
    int code = c.unicode();

    // 1. 处理乱码方框
    if (code > 0 && code < 32) {
        return "digit";
    }

    // 2. 数字也归类为 "digit"
    if (c >= '0' && c <= '9') return "digit";

    // 3. 字母归类为 "letter"
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) return "letter";

    // 4. 空转换
    if (c == '\0' || c == '#' || code == 0) return "ε";

    // 5. 其他符号 (+, *, = 等) 原样返回
    return QString(c);
}
/**
 * @brief 对字符进行分组，数字合并为num，字母合并为letter
 * 同时考虑字符类边
 */
QMap<QString, QList<QChar>> MainWindow::groupCharacters(const QSet<QChar>& charSet)
{
    QMap<QString, QList<QChar>> groups;

    for (QChar c : charSet) {
        QString label = getCharLabel(c);
        groups[label].append(c);
    }

    // 对每组内的字符排序
    for (auto it = groups.begin(); it != groups.end(); ++it) {
        std::sort(it.value().begin(), it.value().end());
    }

    return groups;
}

void MainWindow::updateNFATable()
{
    m_nfaTable->clear();
    m_nfaTable->setRowCount(0);
    m_nfaTable->setColumnCount(0);

    if (m_nfa.states.isEmpty()) return;

    // --- 1. 定义显示标签获取逻辑 ---
    auto getEdgeLabel = [](const NFAEdge& edge) -> QString {
        if (edge.isCharClass && !edge.charClassName.isEmpty()) return edge.charClassName;

        QChar c = edge.symbol;
        int code = c.unicode();

        if (code > 0 && code < 32) return "digit"; // 修复方框
        if (c.isLetter()) return "letter";         // 修复 i, t 分散
        if (c.isDigit()) return "digit";           // 修复数字分散
        if (code == 0 || c == '#') return "ε";

        return QString(c);
    };

    // --- 2. 收集表头 ---
    QSet<QString> headersSet;
    for (const NFAState& state : m_nfa.states) {
        for (const NFAEdge& edge : state.edges) {
            headersSet.insert(getEdgeLabel(edge));
        }
    }

    // --- 3. 排序表头 ---
    QStringList headerList = headersSet.values();
    headerList.removeAll("ε");

    std::sort(headerList.begin(), headerList.end(), [](const QString& a, const QString& b) {
        int scoreA = (a == "letter" ? 0 : (a == "digit" || a == "num" ? 1 : 2));
        int scoreB = (b == "letter" ? 0 : (b == "digit" || b == "num" ? 1 : 2));
        if (scoreA != scoreB) return scoreA < scoreB;
        return a < b;
    });

    if (headersSet.contains("ε")) headerList.append("ε");

    // --- 4. 设置表格 ---
    m_nfaTable->setColumnCount(2 + headerList.size());
    QStringList finalHeaders;
    finalHeaders << "标志" << "ID" << headerList;
    m_nfaTable->setHorizontalHeaderLabels(finalHeaders);
    m_nfaTable->setRowCount(m_nfa.states.size());

    QMap<QString, int> colMap;
    for(int i=0; i<headerList.size(); ++i) colMap[headerList[i]] = i + 2;

    // --- 5. 填充数据 ---
    int row = 0;
    for (const NFAState& state : m_nfa.states) {
        QString flag = "";
        if (state.id == m_nfa.startState) flag += "-";
        if (state.isAccept) flag += "+";
        m_nfaTable->setItem(row, 0, new QTableWidgetItem(flag));
        m_nfaTable->setItem(row, 1, new QTableWidgetItem(QString::number(state.id)));

        QMap<QString, QSet<int>> mergedTransitions;
        for (const NFAEdge& edge : state.edges) {
            QString label = getEdgeLabel(edge);
            mergedTransitions[label].insert(edge.to);
        }

        for (auto it = mergedTransitions.begin(); it != mergedTransitions.end(); ++it) {
            if (colMap.contains(it.key())) {
                int col = colMap[it.key()];
                QList<int> targets = it.value().values();
                std::sort(targets.begin(), targets.end());
                QStringList targetStrs;
                for(int t : targets) targetStrs << QString::number(t);
                m_nfaTable->setItem(row, col, new QTableWidgetItem(targetStrs.join(", ")));
            }
        }
        row++;
    }

    // --- 6. 调整外观 (修复太宽的问题) ---
    // 【核心修复】禁用最后一列自动拉伸
    m_nfaTable->horizontalHeader()->setStretchLastSection(false);

    // 让所有列根据内容自动调整宽度
    m_nfaTable->resizeColumnsToContents();
    m_nfaTable->resizeRowsToContents();
}

void MainWindow::updateDFATable()
{
    m_dfaTable->clear();
    m_dfaTable->setRowCount(0);
    m_dfaTable->setColumnCount(0);

    if (m_dfa.states.isEmpty()) return;

    // 1. 收集所有出现的转换符号
    QSet<QChar> charSet;
    for (const DFAState& state : m_dfa.states) {
        for (auto it = state.transitions.begin(); it != state.transitions.end(); ++it) {
            charSet.insert(it.key());
        }
    }

    // 2. 利用 getCharLabel 进行分组 (digit, letter, etc.)
    QMap<QString, QList<QChar>> groups = groupCharacters(charSet);

    // 3. 确定列的显示顺序 (letter, digit 优先)
    QStringList columnOrder;
    if (groups.contains("letter")) columnOrder << "letter";
    if (groups.contains("digit"))  columnOrder << "digit";

    // 其他符号按字母序排列
    QStringList otherLabels = groups.keys();
    otherLabels.removeAll("letter");
    otherLabels.removeAll("digit");
    std::sort(otherLabels.begin(), otherLabels.end());
    columnOrder.append(otherLabels);

    // 4. 设置表格结构
    m_dfaTable->setColumnCount(2 + columnOrder.size()); // 标志 + 状态集 + 转换列

    QStringList headers;
    headers << "标志" << "状态集合";
    QMap<QString, int> labelToCol; // 映射：标签名 -> 列索引

    int colIndex = 2;
    for (const QString& label : columnOrder) {
        headers << label;
        labelToCol[label] = colIndex++;
    }
    m_dfaTable->setHorizontalHeaderLabels(headers);
    m_dfaTable->setRowCount(m_dfa.states.size());

    // 5. 填充数据
    int row = 0;
    for (const DFAState& state : m_dfa.states) {
        // Col 0: 标志
        QString flag = "";
        if (state.id == m_dfa.startState) flag += "-";
        if (state.isAccept) flag += "+";
        m_dfaTable->setItem(row, 0, new QTableWidgetItem(flag));

        // Col 1: 状态集合
        QStringList nfaList;
        for (int s : state.nfaStates) nfaList << QString::number(s);
        std::sort(nfaList.begin(), nfaList.end(), [](const QString& a, const QString& b){
            return a.toInt() < b.toInt();
        });
        m_dfaTable->setItem(row, 1, new QTableWidgetItem("{" + nfaList.join(",") + "}"));

        // Col 2+: 转换关系
        // 先按 Label 聚合转换目标
        QMap<QString, int> validTransitions;
        for (auto it = state.transitions.begin(); it != state.transitions.end(); ++it) {
            QString label = getCharLabel(it.key());
            if (!validTransitions.contains(label)) {
                validTransitions[label] = it.value();
            }
        }

        // 填入单元格
        for (auto it = validTransitions.begin(); it != validTransitions.end(); ++it) {
            int col = labelToCol.value(it.key(), -1);
            if (col >= 0) {
                int targetId = it.value();
                // 显示目标状态的 NFA 集合
                if (targetId >= 0 && targetId < m_dfa.states.size()) {
                    const DFAState& targetState = m_dfa.states[targetId];
                    QStringList targetNfaList;
                    for (int s : targetState.nfaStates) targetNfaList << QString::number(s);
                    std::sort(targetNfaList.begin(), targetNfaList.end(), [](const QString& a, const QString& b){
                        return a.toInt() < b.toInt();
                    });
                    m_dfaTable->setItem(row, col, new QTableWidgetItem("{" + targetNfaList.join(",") + "}"));
                }
            }
        }
        row++;
    }

    // 样式调整
    m_dfaTable->horizontalHeader()->setStretchLastSection(false);
    m_dfaTable->resizeColumnsToContents();
    m_dfaTable->resizeRowsToContents();
}

void MainWindow::updateMinDFATable()
{
    m_minDfaTable->clear();
    m_minDfaTable->setRowCount(0);
    m_minDfaTable->setColumnCount(0);

    if (m_minDfa.states.isEmpty()) return;

    // 1. 收集符号
    QSet<QChar> charSet;
    for (const DFAState& state : m_minDfa.states) {
        for (auto it = state.transitions.begin(); it != state.transitions.end(); ++it) {
            charSet.insert(it.key());
        }
    }

    // 2. 分组
    QMap<QString, QList<QChar>> groups = groupCharacters(charSet);

    // 3. 排序 (letter, digit 优先)
    QStringList columnOrder;
    if (groups.contains("letter")) columnOrder << "letter";
    if (groups.contains("digit"))  columnOrder << "digit";

    QStringList otherLabels = groups.keys();
    otherLabels.removeAll("letter");
    otherLabels.removeAll("digit");
    std::sort(otherLabels.begin(), otherLabels.end());
    columnOrder.append(otherLabels);

    // 4. 表格结构
    m_minDfaTable->setColumnCount(2 + columnOrder.size());
    QStringList headers;
    headers << "标志" << "ID";
    QMap<QString, int> labelToCol;
    int colIndex = 2;
    for (const QString& label : columnOrder) {
        headers << label;
        labelToCol[label] = colIndex++;
    }
    m_minDfaTable->setHorizontalHeaderLabels(headers);
    m_minDfaTable->setRowCount(m_minDfa.states.size());

    // 5. 填充数据
    int row = 0;
    for (const DFAState& state : m_minDfa.states) {
        // 标志
        QString flag = "";
        if (state.id == m_minDfa.startState) flag += "-";
        if (state.isAccept) flag += "+";
        m_minDfaTable->setItem(row, 0, new QTableWidgetItem(flag));

        // ID
        m_minDfaTable->setItem(row, 1, new QTableWidgetItem(QString::number(state.id)));

        // 转换
        QMap<QString, int> validTransitions;
        for (auto it = state.transitions.begin(); it != state.transitions.end(); ++it) {
            QString label = getCharLabel(it.key());
            if (!validTransitions.contains(label)) {
                validTransitions[label] = it.value();
            }
        }

        for (auto it = validTransitions.begin(); it != validTransitions.end(); ++it) {
            int col = labelToCol.value(it.key(), -1);
            if (col >= 0) {
                int target = it.value();
                m_minDfaTable->setItem(row, col, new QTableWidgetItem(target >= 0 ? QString::number(target) : ""));
            }
        }
        row++;
    }

    m_minDfaTable->horizontalHeader()->setStretchLastSection(false);
    m_minDfaTable->resizeColumnsToContents();
    m_minDfaTable->resizeRowsToContents();
}

void MainWindow::updateTokenTable()
{
    m_tokenTable->setRowCount(0);

    for (int i = 0; i < m_tokens.size(); ++i) {
        const Token& token = m_tokens[i];
        int row = m_tokenTable->rowCount();
        m_tokenTable->insertRow(row);

        m_tokenTable->setItem(row, 0, new QTableWidgetItem(QString::number(i + 1)));
        m_tokenTable->setItem(row, 1, new QTableWidgetItem(token.name));
        m_tokenTable->setItem(row, 2, new QTableWidgetItem(token.value));
        m_tokenTable->setItem(row, 3, new QTableWidgetItem(QString::number(token.code)));
    }
}

void MainWindow::updateFirstFollowTables()
{
    // 更新First集表
    m_firstTable->setRowCount(0);
    for (auto it = m_firstSets.begin(); it != m_firstSets.end(); ++it) {
        int row = m_firstTable->rowCount();
        m_firstTable->insertRow(row);
        m_firstTable->setItem(row, 0, new QTableWidgetItem(it.key()));

        QStringList items = it.value().values();
        std::sort(items.begin(), items.end());
        m_firstTable->setItem(row, 1, new QTableWidgetItem("{ " + items.join(", ") + " }"));
    }

    // 更新Follow集表
    m_followTable->setRowCount(0);
    for (auto it = m_followSets.begin(); it != m_followSets.end(); ++it) {
        int row = m_followTable->rowCount();
        m_followTable->insertRow(row);
        m_followTable->setItem(row, 0, new QTableWidgetItem(it.key()));

        QStringList items = it.value().values();
        std::sort(items.begin(), items.end());
        m_followTable->setItem(row, 1, new QTableWidgetItem("{ " + items.join(", ") + " }"));
    }
}


void MainWindow::updateLR0Table()
{
    m_lr0Table->clear();
    m_lr0Table->setRowCount(0);

    if (m_lr0States.isEmpty()) return;

    // 收集所有转换符号
    QSet<QString> allSymbols;
    for (const LR0State& state : m_lr0States) {
        for (auto it = state.transitions.begin(); it != state.transitions.end(); ++it) {
            allSymbols.insert(it.key());
        }
    }
    QStringList symbols = allSymbols.values();
    std::sort(symbols.begin(), symbols.end());

    // 设置列
    m_lr0Table->setColumnCount(symbols.size() + 2);
    QStringList headers;
    headers << "状态" << "项目集";
    headers.append(symbols);
    m_lr0Table->setHorizontalHeaderLabels(headers);

    // 填充数据
    for (const LR0State& state : m_lr0States) {
        int row = m_lr0Table->rowCount();
        m_lr0Table->insertRow(row);

        // 状态ID
        m_lr0Table->setItem(row, 0, new QTableWidgetItem(QString::number(state.id)));

        // 项目集
        QStringList itemStrs;
        for (const LR0Item& item : state.items) {
            if (item.productionId >= 0 && item.productionId < m_productions.size()) {
                const Production& prod = m_productions[item.productionId];
                QString itemStr = prod.left.name + " → ";
                for (int i = 0; i < prod.right.size(); ++i) {
                    if (i == item.dotPos) itemStr += "• ";
                    itemStr += prod.right[i].name + " ";
                }
                if (item.dotPos >= prod.right.size()) itemStr += "•";
                itemStrs << itemStr.trimmed();
            }
        }
        m_lr0Table->setItem(row, 1, new QTableWidgetItem(itemStrs.join("\n")));

        // 转换
        for (int i = 0; i < symbols.size(); ++i) {
            int target = state.transitions.value(symbols[i], -1);
            QString transStr = target >= 0 ? QString::number(target) : "";
            m_lr0Table->setItem(row, i + 2, new QTableWidgetItem(transStr));
        }
    }

    m_lr0Table->resizeColumnsToContents();
    m_lr0Table->resizeRowsToContents();
}

void MainWindow::updateLR1DFATable()
{
    m_lr1DfaTable->clear();
    m_lr1DfaTable->setRowCount(0);

    if (m_lr1States.isEmpty()) return;

    // 收集所有转换符号
    QSet<QString> allSymbols;
    for (const LR1State& state : m_lr1States) {
        for (auto it = state.transitions.begin(); it != state.transitions.end(); ++it) {
            allSymbols.insert(it.key());
        }
    }
    QStringList symbols = allSymbols.values();
    std::sort(symbols.begin(), symbols.end());

    // 设置列
    m_lr1DfaTable->setColumnCount(symbols.size() + 2);
    QStringList headers;
    headers << "状态" << "项目集";
    headers.append(symbols);
    m_lr1DfaTable->setHorizontalHeaderLabels(headers);

    // 填充数据
    for (const LR1State& state : m_lr1States) {
        int row = m_lr1DfaTable->rowCount();
        m_lr1DfaTable->insertRow(row);

        // 状态ID
        m_lr1DfaTable->setItem(row, 0, new QTableWidgetItem(QString::number(state.id)));

        // 项目集（包含向前看符号）
        QStringList itemStrs;
        for (const LR1Item& item : state.items) {
            if (item.productionId >= 0 && item.productionId < m_productions.size()) {
                const Production& prod = m_productions[item.productionId];
                QString itemStr = "[" + prod.left.name + " → ";
                for (int i = 0; i < prod.right.size(); ++i) {
                    if (i == item.dotPos) itemStr += "• ";
                    itemStr += prod.right[i].name + " ";
                }
                if (item.dotPos >= prod.right.size()) itemStr += "•";
                itemStr = itemStr.trimmed() + ", " + item.lookahead + "]";
                itemStrs << itemStr;
            }
        }
        m_lr1DfaTable->setItem(row, 1, new QTableWidgetItem(itemStrs.join("\n")));

        // 转换
        for (int i = 0; i < symbols.size(); ++i) {
            int target = state.transitions.value(symbols[i], -1);
            QString transStr = target >= 0 ? QString::number(target) : "";
            m_lr1DfaTable->setItem(row, i + 2, new QTableWidgetItem(transStr));
        }
    }

    m_lr1DfaTable->resizeColumnsToContents();
    m_lr1DfaTable->resizeRowsToContents();
}

void MainWindow::updateLR1ParseTable()
{
    m_lr1ParseTable->clear();
    m_lr1ParseTable->setRowCount(0);

    if (m_actionTable.isEmpty() && m_gotoTable.isEmpty()) return;

    // 收集所有终结符和非终结符
    QSet<QString> terminals, nonTerminals;
    for (auto it = m_actionTable.begin(); it != m_actionTable.end(); ++it) {
        terminals.insert(it.key().second);
    }
    for (auto it = m_gotoTable.begin(); it != m_gotoTable.end(); ++it) {
        nonTerminals.insert(it.key().second);
    }

    QStringList termList = terminals.values();
    QStringList nonTermList = nonTerminals.values();
    std::sort(termList.begin(), termList.end());
    std::sort(nonTermList.begin(), nonTermList.end());

    // 确保$在最后
    if (termList.contains("$")) {
        termList.removeAll("$");
        termList.append("$");
    }

    // 设置列
    int actionCols = termList.size();
    int gotoCols = nonTermList.size();
    m_lr1ParseTable->setColumnCount(1 + actionCols + gotoCols);

    QStringList headers;
    headers << "状态";
    for (const QString& t : termList) headers << t;
    for (const QString& n : nonTermList) headers << n;
    m_lr1ParseTable->setHorizontalHeaderLabels(headers);

    // 填充数据
    int stateCount = m_lr1States.size();
    for (int state = 0; state < stateCount; ++state) {
        int row = m_lr1ParseTable->rowCount();
        m_lr1ParseTable->insertRow(row);

        m_lr1ParseTable->setItem(row, 0, new QTableWidgetItem(QString::number(state)));

        // ACTION部分
        for (int i = 0; i < termList.size(); ++i) {
            QPair<int, QString> key(state, termList[i]);
            QString cellText;
            if (m_actionTable.contains(key)) {
                cellText = m_actionTable[key].toString();
            }
            QTableWidgetItem *item = new QTableWidgetItem(cellText);
            if (cellText.startsWith("s")) {
                item->setBackground(QColor("#e3f2fd"));
            } else if (cellText.startsWith("r")) {
                item->setBackground(QColor("#fff3e0"));
            } else if (cellText == "acc") {
                item->setBackground(QColor("#c8e6c9"));
            }
            m_lr1ParseTable->setItem(row, 1 + i, item);
        }

        // GOTO部分
        for (int i = 0; i < nonTermList.size(); ++i) {
            QPair<int, QString> key(state, nonTermList[i]);
            QString cellText;
            if (m_gotoTable.contains(key)) {
                cellText = QString::number(m_gotoTable[key]);
            }
            QTableWidgetItem *item = new QTableWidgetItem(cellText);
            item->setBackground(QColor("#f3e5f5"));
            m_lr1ParseTable->setItem(row, 1 + actionCols + i, item);
        }
    }

    m_lr1ParseTable->resizeColumnsToContents();
}

void MainWindow::updateParseStepTable()
{
    m_parseStepTable->setRowCount(0);

    for (const ParseStep& step : m_parseSteps) {
        int row = m_parseStepTable->rowCount();
        m_parseStepTable->insertRow(row);

        m_parseStepTable->setItem(row, 0, new QTableWidgetItem(QString::number(step.stepNum)));
        m_parseStepTable->setItem(row, 1, new QTableWidgetItem(step.stateStack));
        m_parseStepTable->setItem(row, 2, new QTableWidgetItem(step.symbolStack));
        m_parseStepTable->setItem(row, 3, new QTableWidgetItem(step.input));
        m_parseStepTable->setItem(row, 4, new QTableWidgetItem(step.action));

        // 高亮最后一步（可能是错误）
        if (step.action.contains("错误") || step.action.contains("Error")) {
            for (int col = 0; col < 5; ++col) {
                m_parseStepTable->item(row, col)->setBackground(QColor("#ffcdd2"));
            }
        } else if (step.action.contains("接受") || step.action.contains("acc")) {
            for (int col = 0; col < 5; ++col) {
                m_parseStepTable->item(row, col)->setBackground(QColor("#c8e6c9"));
            }
        }
    }

    // 滚动到最后一行
    if (m_parseStepTable->rowCount() > 0) {
        m_parseStepTable->scrollToBottom();
    }
}


void MainWindow::updateSyntaxTree()
{
    m_syntaxTree->clear();

    if (m_syntaxTreeRoot) {
        QTreeWidgetItem *rootItem = new QTreeWidgetItem(m_syntaxTree);
        QString text = m_syntaxTreeRoot->symbol;
        if (!m_syntaxTreeRoot->value.isEmpty()) {
            text += "(" + m_syntaxTreeRoot->value + ")";
        }
        rootItem->setText(0, text);
        rootItem->setExpanded(true);

        buildSyntaxTreeWidget(rootItem, m_syntaxTreeRoot);
        m_syntaxTree->expandAll();
    }
}

void MainWindow::buildSyntaxTreeWidget(QTreeWidgetItem *parent, SyntaxTreeNodePtr node)
{
    for (const auto& child : node->children) {
        QTreeWidgetItem *item = new QTreeWidgetItem(parent);
        QString text = child->symbol;
        if (!child->value.isEmpty()) {
            text += "(" + child->value + ")";
        }
        item->setText(0, text);

        // 设置颜色
        if (child->isTerminal) {
            item->setForeground(0, QColor("#0066cc"));
        } else {
            item->setForeground(0, QColor("#cc0000"));
        }

        buildSyntaxTreeWidget(item, child);
    }
}

/**
 * @brief 计算子树的叶子节点数量
 */
int MainWindow::countLeaves(SyntaxTreeNodePtr node)
{
    if (!node) return 0;
    if (node->children.isEmpty()) return 1;

    int count = 0;
    for (const auto& child : node->children) {
        count += countLeaves(child);
    }
    return qMax(1, count);
}

/**
 * @brief 绘制图形化语法树
 */
void MainWindow::drawSyntaxTreeGraphics()
{
    m_graphicsScene->clear();

    if (!m_syntaxTreeRoot) return;

    // 计算整个树的宽度需求
    int totalLeaves = countLeaves(m_syntaxTreeRoot);
    qreal nodeSpacing = 80.0;
    qreal totalWidth = qMax(600.0, totalLeaves * nodeSpacing);

    qreal startX = totalWidth / 2;
    qreal startY = 40;

    drawTreeNode(m_syntaxTreeRoot, startX, startY, totalWidth, 0);

    // 设置场景大小
    QRectF bounds = m_graphicsScene->itemsBoundingRect();
    m_graphicsScene->setSceneRect(bounds.adjusted(-30, -20, 30, 30));

    m_graphicsView->resetTransform();
}

/**
 * @brief 递归绘制语法树节点
 */
void MainWindow::drawTreeNode(SyntaxTreeNodePtr node, qreal x, qreal y, qreal width, int depth)
{
    if (!node) return;

    // 节点文本
    QString text = node->symbol;
    if (!node->value.isEmpty()) {
        text += "(" + node->value + ")";
    }

    // 计算节点大小
    qreal nodeWidth = qMax(50.0, text.length() * 7.0);
    qreal nodeHeight = 22;

    // 绘制节点背景（椭圆）
    m_graphicsScene->addEllipse(
        x - nodeWidth/2, y - nodeHeight/2, nodeWidth, nodeHeight,
        QPen(Qt::black, 1, Qt::SolidLine),
        QBrush(node->isTerminal ? QColor("#e3f2fd") : QColor("#fff3e0")));

    // 绘制节点文本
    QGraphicsTextItem *textItem = m_graphicsScene->addText(text, QFont("Arial", 8));
    textItem->setPos(x - textItem->boundingRect().width()/2, y - textItem->boundingRect().height()/2);

    // 设置文本颜色
    if (node->isTerminal) {
        textItem->setDefaultTextColor(QColor("#1976d2"));
    } else {
        textItem->setDefaultTextColor(QColor("#d84315"));
    }

    // 绘制子节点
    int childCount = node->children.size();
    if (childCount == 0) return;

    qreal childY = y + 55;

    // 计算子节点的宽度分配
    QVector<int> childLeaves;
    int totalChildLeaves = 0;
    for (const auto& child : node->children) {
        int leaves = countLeaves(child);
        childLeaves.append(leaves);
        totalChildLeaves += leaves;
    }

    // 计算子节点位置
    qreal availableWidth = width * 0.95;
    qreal currentX = x - availableWidth / 2;

    for (int i = 0; i < childCount; ++i) {
        qreal childWidth = (totalChildLeaves > 0)
        ? availableWidth * childLeaves[i] / totalChildLeaves
        : availableWidth / childCount;
        qreal childX = currentX + childWidth / 2;

        // 绘制连线
        m_graphicsScene->addLine(
            x, y + nodeHeight/2,
            childX, childY - nodeHeight/2,
            QPen(Qt::black, 1, Qt::SolidLine));

        // 递归绘制子节点
        drawTreeNode(node->children[i], childX, childY, childWidth, depth + 1);

        currentX += childWidth;
    }
}

// ==================== 外部词法分析器运行 ====================

/**
 * @brief 使用编译后的词法分析程序运行
 * @return 是否成功
 */
bool MainWindow::runExternalLexer()
{
    // 检查是否存在已编译的程序
    if (m_compiledLexerPath.isEmpty()) {
        QMessageBox::warning(this, "警告",
                             "请先编译词法分析程序！\n\n"
                             "操作步骤：\n"
                             "1. 点击\"5.生成代码\"生成词法分析程序\n"
                             "2. 在\"词法分析程序\"标签页点击\"编译程序\"");
        return false;
    }

    // 检查可执行文件是否存在
    QFileInfo exeInfo(m_compiledLexerPath);
    if (!exeInfo.exists()) {
        QMessageBox::warning(this, "警告",
                             QString("编译后的程序不存在：\n%1\n\n请重新编译。").arg(m_compiledLexerPath));
        m_compiledLexerPath.clear();
        return false;
    }

    // 将源程序保存到临时文件（使用与编译相同的目录，避免中文路径问题）
    QString outputDir;
#ifdef Q_OS_WIN
    QDir cTemp("C:/Temp");
    if (cTemp.exists()) {
        outputDir = "C:/Temp";
    } else {
        outputDir = QCoreApplication::applicationDirPath();
    }
#else
    outputDir = QDir::tempPath();
#endif

    QString tempSourceFile = outputDir + "/temp_source.txt";

    QFile sourceFile(tempSourceFile);
    if (!sourceFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "错误",
                             QString("无法创建临时源文件！\n路径：%1").arg(tempSourceFile));
        return false;
    }
    QTextStream out(&sourceFile);
    out << m_sourceEdit->toPlainText();
    sourceFile.close();

    // 运行外部词法分析程序
    QProcess lexerProcess;
    QStringList args;
    args << tempSourceFile;

    statusBar()->showMessage("正在运行外部词法分析程序...", 0);

    lexerProcess.start(m_compiledLexerPath, args);
    if (!lexerProcess.waitForFinished(30000)) {
        QMessageBox::warning(this, "错误", "外部词法分析程序运行超时！");
        statusBar()->clearMessage();
        return false;
    }

    // 检查是否有错误
    QString errorOutput = lexerProcess.readAllStandardError();
    if (!errorOutput.isEmpty()) {
        qDebug() << "External lexer stderr:" << errorOutput;
    }

    if (lexerProcess.exitCode() != 0) {
        QMessageBox::warning(this, "错误",
                             QString("外部词法分析程序运行失败！\n退出码：%1\n错误信息：%2")
                                 .arg(lexerProcess.exitCode()).arg(errorOutput));
        statusBar()->clearMessage();
        return false;
    }

    // 读取标准输出
    QString output = QString::fromUtf8(lexerProcess.readAllStandardOutput());

    qDebug() << "=== 外部词法分析输出 ===";
    qDebug() << output;

    // 解析输出
    m_tokens = parseExternalOutput(output);

    // 清理临时文件
    QFile::remove(tempSourceFile);

    statusBar()->clearMessage();
    return true;
}

/**
 * @brief 解析外部程序输出
 * @param output 外部程序的标准输出
 * @return 解析得到的Token列表
 */
QVector<Token> MainWindow::parseExternalOutput(const QString& output)
{
    QVector<Token> tokens;

    // 构建 编码 -> 名称 的映射表
    // 目的：让语法分析器知道 7 是 read，1 是 if，而不是 TOKEN
    QMap<int, QString> codeToName;
    for (const RegexDef& def : m_regexDefs) {
        if (def.tokenCode >= 0) {
            codeToName[def.tokenCode] = def.name;
        }
    }

    QStringList lines = output.split('\n', Qt::SkipEmptyParts);
    for (const QString& line : lines) {
        QString trimmed = line.trimmed();
        if (trimmed.isEmpty()) continue;

        int spacePos = trimmed.indexOf(' ');
        if (spacePos > 0) {
            Token token;
            token.code = trimmed.left(spacePos).toInt();
            token.value = trimmed.mid(spacePos + 1).trimmed();

            // 尝试还原正确的名称
            if (codeToName.contains(token.code)) {
                token.name = codeToName[token.code]; // 例如恢复为 "_read7"
            } else {
                token.name = QString("TOKEN_%1").arg(token.code);
            }
            tokens.append(token);
        }
    }
    return tokens;
}
