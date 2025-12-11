/**
 * @file syntax_tree.cpp
 * @brief 语法树相关实现
 * @version 1.0.0
 * @author 何华锐
 * @date 2025年11月
 */

#include "syntax_tree.h"

SyntaxTreeBuilder::SyntaxTreeBuilder(QObject *parent) : QObject(parent)
{
}

QString SyntaxTreeBuilder::toString(SyntaxTreeNodePtr root)
{
    if (!root) return QString();
    
    QString result;
    buildString(root, result, "", true);
    return result;
}

void SyntaxTreeBuilder::buildString(SyntaxTreeNodePtr node, QString& result,
                                     const QString& prefix, bool isLast)
{
    if (!node) return;
    
    result += prefix;
    result += isLast ? "└── " : "├── ";
    result += node->symbol;
    
    if (!node->value.isEmpty()) {
        result += " : " + node->value;
    }
    
    result += "\n";
    
    QString childPrefix = prefix + (isLast ? "    " : "│   ");
    
    for (int i = 0; i < node->children.size(); ++i) {
        buildString(node->children[i], result, childPrefix, 
                    i == node->children.size() - 1);
    }
}
