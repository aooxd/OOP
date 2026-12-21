#pragma once
#include <string>

class Table;

std::string formatNumber(double v, int precision = 10);

class Cell {
public:
    virtual ~Cell() {}
    virtual std::string display() const = 0;
    virtual std::string raw() const = 0;
    virtual bool isNumeric() const = 0;
    virtual double value() const = 0;
    virtual void moveRows(int) {}
};

class TextCell : public Cell {
private:
    std::string text;
public:
    TextCell(const std::string& t);
    std::string display() const override;
    std::string raw() const override;
    bool isNumeric() const override;
    double value() const override;
};

class NumberCell : public Cell {
private:
    double number;
public:
    NumberCell(double n);
    std::string display() const override;
    std::string raw() const override;
    bool isNumeric() const override;
    double value() const override;
};

class FormulaCell : public Cell {
private:
    std::string expression;
    const Table* owner;
    mutable bool evaluating;
public:
    FormulaCell(const std::string& expr, const Table* table);
    std::string display() const override;
    std::string raw() const override;
    bool isNumeric() const override;
    double value() const override;
    void moveRows(int delta) override;
};
