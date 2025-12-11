/**
 * @file regex_parser.cpp
 * @brief 正则表达式解析器实现
 * @version 2.1.0
 * @author 何华锐
 * @date 2025年11月
 */

#include "regex_parser.h"
#include <QRegularExpression>
#include <QDebug>

RegexParser::RegexParser(QObject *parent) : QObject(parent)
{
}

static bool isRangeSeparator(QChar c) {
    return c == '-' || c.unicode() == 8211 || c.unicode() == 0x2212;
}

QVector<RegexDef> RegexParser::parse(const QString& text)
{
    QVector<RegexDef> result;
    m_definitions.clear();
    m_charClasses.clear();

    QStringList lines = text.split(QRegularExpression("[\r\n]+"), Qt::SkipEmptyParts);

    // 1. 解析定义
    for (const QString& line : lines) {
        QString trimmed = line.trimmed();
        if (trimmed.isEmpty() || trimmed.startsWith("#") || trimmed.startsWith("//")) continue;

        int eqPos = trimmed.indexOf('=');
        if (eqPos > 0) {
            QString name = trimmed.left(eqPos).trimmed();
            QString pattern = trimmed.mid(eqPos + 1).trimmed();
            m_definitions[name] = pattern;

            if (!name.startsWith('_') && pattern.startsWith('[') && pattern.endsWith(']')) {
                CharClass charClass(name);
                QString content = pattern.mid(1, pattern.length() - 2);
                int i = 0;
                while (i < content.length()) {
                    if (i + 2 < content.length() && isRangeSeparator(content[i + 1])) {
                        QChar start = content[i];
                        QChar end = content[i + 2];
                        if (start <= end) {
                            for (QChar c = start; c <= end; c = QChar(c.unicode() + 1)) charClass.chars.insert(c);
                        }
                        i += 3;
                    } else {
                        charClass.chars.insert(content[i]);
                        i++;
                    }
                }
                m_charClasses[name] = charClass;
            }
        }
    }

    // 强制补全 letter/digit，防止定义解析遗漏
    {
        CharClass& cls = m_charClasses["letter"];
        cls.name = "letter";
        for (char c = 'a'; c <= 'z'; ++c) cls.chars.insert(QChar(c));
        for (char c = 'A'; c <= 'Z'; ++c) cls.chars.insert(QChar(c));
        m_definitions["letter"] = "[a-zA-Z]";
    }
    {
        CharClass& cls = m_charClasses["digit"];
        cls.name = "digit";
        for (char c = '0'; c <= '9'; ++c) cls.chars.insert(QChar(c));
        m_definitions["digit"] = "[0-9]";
    }

    // 2. 展开正则
    for (const QString& line : lines) {
        QString trimmed = line.trimmed();
        if (trimmed.isEmpty() || trimmed.startsWith("#") || trimmed.startsWith("//")) continue;

        RegexDef def;
        if (parseLine(trimmed, def)) {
            if (def.needDFA) result.append(def);
        }
    }
    return result;
}

bool RegexParser::parseLine(const QString& line, RegexDef& def)
{
    int eqPos = line.indexOf('=');
    if (eqPos <= 0) return false;
    QString name = line.left(eqPos).trimmed();
    QString pattern = line.mid(eqPos + 1).trimmed();
    parseName(name, def);

    if (m_charClasses.contains(name)) {
        def.isCharClass = true;
        def.charSet = m_charClasses[name].chars;
        def.pattern = pattern;
        return true;
    }

    def.pattern = expandPattern(pattern);
    def.pattern = expandCharClass(def.pattern);
    return true;
}

void RegexParser::parseName(const QString& name, RegexDef& def)
{
    def.name = name;
    def.needDFA = name.startsWith('_');
    def.isMultiToken = name.endsWith('S');
    def.tokenCode = -1;
    QRegularExpression numRe("(\\d+)S?$");
    QRegularExpressionMatch match = numRe.match(name);
    if (match.hasMatch()) def.tokenCode = match.captured(1).toInt();
}

QString RegexParser::expandPattern(const QString& pattern)
{
    QString result = pattern;
    // 优先替换字符类，使用 \x03 和 \x04 包裹，避免与 \x01 冲突
    for (auto it = m_charClasses.begin(); it != m_charClasses.end(); ++it) {
        QString key = it.key();
        QRegularExpression re("\\b" + QRegularExpression::escape(key) + "\\b");
        // 使用 \x03 和 \x04
        QString replacement = QString("\x03%1\x04").arg(key);
        result.replace(re, replacement);
    }
    for (auto it = m_definitions.begin(); it != m_definitions.end(); ++it) {
        if (!it.key().startsWith('_') && !m_charClasses.contains(it.key())) {
            QRegularExpression re("\\b" + QRegularExpression::escape(it.key()) + "\\b");
            result.replace(re, "(" + it.value() + ")");
        }
    }
    return result;
}

QString RegexParser::expandCharClass(const QString& pattern)
{
    QString result;
    int i = 0;
    while (i < pattern.length()) {
        if (pattern[i] == '\\' && i + 1 < pattern.length()) {
            result += pattern[i]; result += pattern[i + 1]; i += 2;
        } else if (pattern[i] == '[') {
            int j = i + 1;
            QString chars;
            while (j < pattern.length() && pattern[j] != ']') {
                if (j + 2 < pattern.length() && isRangeSeparator(pattern[j + 1]) && pattern[j] != ']') {
                    QChar start = pattern[j]; QChar end = pattern[j + 2];
                    if (start <= end) for (QChar c = start; c <= end; c = QChar(c.unicode() + 1)) chars += c;
                    j += 3;
                } else { chars += pattern[j]; j++; }
            }
            if (!chars.isEmpty()) {
                result += "(";
                for (int k = 0; k < chars.length(); ++k) {
                    if (k > 0) result += "|";
                    QChar c = chars[k];
                    if (c == '+' || c == '*' || c == '?' || c == '|' || c == '(' || c == ')' || c == '[' || c == ']') result += "\\";
                    result += c;
                }
                result += ")";
            }
            i = j + 1;
        } else { result += pattern[i]; i++; }
    }
    return result;
}
