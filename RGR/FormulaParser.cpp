#include "FormulaParser.h"
#include "Table.h"
#include <cctype>
#include <stdexcept>
#include <vector>
#include <algorithm>

FormulaParser::FormulaParser(const Table& t) : table(t), pos(0) {}

double FormulaParser::evaluate(const std::string& expr) {
    text.clear();
    for (size_t i = 0; i < expr.size(); i++) {
        text += (char)std::toupper((unsigned char)expr[i]);
    }
    pos = 0;
    double result = parseExpression();
    skipSpaces();
    if (pos != text.size()) {
        throw std::runtime_error("unexpected symbol in formula");
    }
    return result;
}

void FormulaParser::skipSpaces() {
    while (pos < text.size() && text[pos] == ' ') pos++;
}

void FormulaParser::expect(char ch) {
    skipSpaces();
    if (pos >= text.size() || text[pos] != ch) {
        throw std::runtime_error(std::string("expected '") + ch + "'");
    }
    pos++;
}

std::string FormulaParser::readToken() {
    skipSpaces();
    size_t start = pos;
    while (pos < text.size() && std::isalnum((unsigned char)text[pos])) pos++;
    return text.substr(start, pos - start);
}

double FormulaParser::parseExpression() {
    double result = parseTerm();
    while (true) {
        skipSpaces();
        if (pos < text.size() && text[pos] == '+') {
            pos++;
            result += parseTerm();
        } else if (pos < text.size() && text[pos] == '-') {
            pos++;
            result -= parseTerm();
        } else {
            break;
        }
    }
    return result;
}

double FormulaParser::parseTerm() {
    double result = parseFactor();
    while (true) {
        skipSpaces();
        if (pos < text.size() && text[pos] == '*') {
            pos++;
            result *= parseFactor();
        } else if (pos < text.size() && text[pos] == '/') {
            pos++;
            double divisor = parseFactor();
            if (divisor == 0) throw std::runtime_error("division by zero");
            result /= divisor;
        } else {
            break;
        }
    }
    return result;
}

double FormulaParser::parseFactor() {
    skipSpaces();
    if (pos >= text.size()) {
        throw std::runtime_error("unexpected end of formula");
    }
    char ch = text[pos];
    if (ch == '-') { pos++; return -parseFactor(); }
    if (ch == '+') { pos++; return parseFactor(); }
    if (ch == '(') {
        pos++;
        double v = parseExpression();
        expect(')');
        return v;
    }
    if (std::isdigit((unsigned char)ch) || ch == '.') return parseNumber();
    if (std::isalpha((unsigned char)ch)) return parseNameOrCell();
    throw std::runtime_error("unexpected symbol in formula");
}

double FormulaParser::parseNumber() {
    size_t start = pos;
    while (pos < text.size() &&
           (std::isdigit((unsigned char)text[pos]) || text[pos] == '.')) pos++;
    try {
        return std::stod(text.substr(start, pos - start));
    } catch (...) {
        throw std::runtime_error("bad number");
    }
}

double FormulaParser::parseNameOrCell() {
    size_t start = pos;
    while (pos < text.size() && std::isalpha((unsigned char)text[pos])) pos++;
    std::string name = text.substr(start, pos - start);

    if (pos < text.size() && text[pos] == '(') {
        pos++;
        return parseFunction(name);
    }

    size_t digitsStart = pos;
    while (pos < text.size() && std::isdigit((unsigned char)text[pos])) pos++;
    std::string ref = name + text.substr(digitsStart, pos - digitsStart);

    int r, c;
    if (!Table::parseAddress(ref, r, c)) {
        throw std::runtime_error("bad cell reference: " + ref);
    }
    return table.getNumber(r, c);
}

double FormulaParser::parseFunction(const std::string& name) {
    std::string a = readToken();
    expect(':');
    std::string b = readToken();
    expect(')');

    int r1, c1, r2, c2;
    if (!Table::parseAddress(a, r1, c1) || !Table::parseAddress(b, r2, c2)) {
        throw std::runtime_error("bad range");
    }
    if (r1 > r2) std::swap(r1, r2);
    if (c1 > c2) std::swap(c1, c2);

    std::vector<double> v = table.getRangeNumbers(r1, c1, r2, c2);

    if (name == "COUNT") return (double)v.size();
    if (v.empty()) throw std::runtime_error("no numbers in range");

    if (name == "SUM" || name == "AVG") {
        double sum = 0;
        for (size_t i = 0; i < v.size(); i++) sum += v[i];
        return (name == "SUM") ? sum : sum / v.size();
    }
    if (name == "MIN") return *std::min_element(v.begin(), v.end());
    if (name == "MAX") return *std::max_element(v.begin(), v.end());

    throw std::runtime_error("unknown function: " + name);
}
