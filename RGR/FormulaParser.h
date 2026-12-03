#pragma once
#include <string>

class Table;

class FormulaParser {
private:
    const Table& table;
    std::string text;   
    size_t pos;         

    void skipSpaces();
    void expect(char ch);
    std::string readToken();

    double parseExpression();   
    double parseTerm();        
    double parseFactor();      
    double parseNumber();
    double parseNameOrCell();
    double parseFunction(const std::string& name);
public:
    FormulaParser(const Table& t);
    double evaluate(const std::string& expr);
};
