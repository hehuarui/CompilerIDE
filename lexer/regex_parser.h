/**
 * @file regex_parser.h
 * @brief 正则表达式解析器头文件
 * @version 1.0.0
 * @author 何华锐
 * @date 2025年11月
 * 
 * 版本历史:
 *   v1.0.0 - 初始版本
 * 
 * 功能说明:
 *   解析正则表达式定义文件，支持命名、转义符号等
 */

#ifndef REGEX_PARSER_H
#define REGEX_PARSER_H

#include <QObject>
#include <QString>
#include <QVector>
#include <QMap>
#include "common/types.h"

/**
 * @class RegexParser
 * @brief 正则表达式解析器类
 * 
 * 支持的运算符：
 *   - 转义符号(\)
 *   - 连接
 *   - 选择(|)
 *   - 闭包(*)
 *   - 正闭包(+)
 *   - 字符类[]
 *   - 可选(?)
 *   - 括号()
 */
class RegexParser : public QObject
{
    Q_OBJECT

public:
    explicit RegexParser(QObject *parent = nullptr);
    
    /**
     * @brief 解析正则表达式定义文本
     * @param text 输入文本
     * @return 解析得到的正则表达式定义列表
     */
    QVector<RegexDef> parse(const QString& text);
    
    /**
     * @brief 展开正则表达式中的命名引用
     * @param pattern 原始模式
     * @return 展开后的模式
     */
    QString expandPattern(const QString& pattern);
    
    /**
     * @brief 获取字符类定义
     * @return 字符类名称到字符集的映射
     */
    const QMap<QString, CharClass>& getCharClasses() const { return m_charClasses; }

private:
    QMap<QString, QString> m_definitions;  // 命名定义映射
    QMap<QString, CharClass> m_charClasses;  // 字符类定义（如 letter, digit）
    
    /**
     * @brief 解析单行定义
     * @param line 输入行
     * @param def 输出的正则表达式定义
     * @return 是否解析成功
     */
    bool parseLine(const QString& line, RegexDef& def);
    
    /**
     * @brief 解析名称部分，提取编码信息
     * @param name 名称字符串
     * @param def 输出的正则表达式定义
     */
    void parseName(const QString& name, RegexDef& def);
    
    /**
     * @brief 展开字符类[...]
     * @param pattern 包含字符类的模式
     * @return 展开后的模式
     */
    QString expandCharClass(const QString& pattern);
};

#endif // REGEX_PARSER_H
