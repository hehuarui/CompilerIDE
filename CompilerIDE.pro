######################################################################
# 编译原理课程设计项目
# 项目名称: CompilerIDE
# 版本: 1.0.0
# 作者: 何华锐
# 完成日期: 2025年11月
# 功能说明: 词法分析器生成器 + LR(1)语法分析器
######################################################################

QT       += core gui widgets

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

TARGET = CompilerIDE
TEMPLATE = app

# 源文件
SOURCES += \
    main.cpp \
    mainwindow.cpp \
    lexer/regex_parser.cpp \
    lexer/nfa.cpp \
    lexer/dfa.cpp \
    lexer/dfa_minimizer.cpp \
    lexer/lexer_generator.cpp \
    parser/grammar_parser.cpp \
    parser/first_follow.cpp \
    parser/lr0_dfa.cpp \
    parser/lr1_dfa.cpp \
    parser/lr1_parser.cpp \
    parser/syntax_tree.cpp \
    utils/file_utils.cpp

# 头文件
HEADERS += \
    mainwindow.h \
    lexer/regex_parser.h \
    lexer/nfa.h \
    lexer/dfa.h \
    lexer/dfa_minimizer.h \
    lexer/lexer_generator.h \
    parser/grammar_parser.h \
    parser/first_follow.h \
    parser/lr0_dfa.h \
    parser/lr1_dfa.h \
    parser/lr1_parser.h \
    parser/syntax_tree.h \
    utils/file_utils.h \
    common/types.h

# UI文件
FORMS += \
    mainwindow.ui

# 默认部署规则
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

INCLUDEPATH += $$PWD/lexer \
               $$PWD/parser \
               $$PWD/utils \
               $$PWD/common
