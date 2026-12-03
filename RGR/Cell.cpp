#include "Cell.h"
#include "FormulaParser.h"
#include <sstream>
#include <iomanip>
#include <stdexcept>

std::string formatNumber(double v, int precision) {
    std::ostringstream out;
    out << std::setprecision(precision) << v;
    return out.str();
}

TextCell::TextCell(const std::string& t) : text(t) {}
std::string TextCell::display() const { return text; }
std::string TextCell::raw() const { return text; }
bool TextCell::isNumeric() const { return false; }
double TextCell::value() const {
    throw std::runtime_error("text is not a number");
}

NumberCell::NumberCell(double n) : number(n) {}
std::string NumberCell::display() const { return formatNumber(number, 10); }
std::string NumberCell::raw() const { return formatNumber(number, 15); }
bool NumberCell::isNumeric() const { return true; }
double NumberCell::value() const { return number; }

FormulaCell::FormulaCell(const std::string& expr, const Table* table)
    : expression(expr), owner(table), evaluating(false) {}

std::string FormulaCell::display() const {
    try {
        return formatNumber(value(), 10);
    } catch (const std::exception&) {
        return "#ERR";
    }
}

std::string FormulaCell::raw() const { return "=" + expression; }
bool FormulaCell::isNumeric() const { return true; }

double FormulaCell::value() const {
    if (evaluating) {
        throw std::runtime_error("cyclic reference");
    }
    evaluating = true;
    try {
        FormulaParser parser(*owner);
        double result = parser.evaluate(expression);
        evaluating = false;
        return result;
    } catch (...) {
        evaluating = false;
        throw;
    }
}
