/**
 * @file syntax_tree.h
 * @brief 语法树相关头文件
 * @version 1.0.0
 * @author 何华锐
 * @date 2025年11月
 */

#ifndef SYNTAX_TREE_H
#define SYNTAX_TREE_H

#include <QObject>
#include "common/types.h"

/**
 * @class SyntaxTreeBuilder
 * @brief 语法树构建辅助类
 */
class SyntaxTreeBuilder : public QObject
{
    Q_OBJECT

public:
    explicit SyntaxTreeBuilder(QObject *parent = nullptr);
    
    /**
     * @brief 将语法树转换为字符串表示
     * @param root 根节点
     * @return 字符串表示
     */
    QString toString(SyntaxTreeNodePtr root);

private:
    /**
     * @brief 递归生成字符串
     */
    void buildString(SyntaxTreeNodePtr node, QString& result, 
                     const QString& prefix, bool isLast);
};

#endif // SYNTAX_TREE_H
