#include "../check.hpp"

#include <iostream>
#include <limits>
#include <set>
#include <string>

import maths;

using namespace maths;

namespace {

// parseExpression 给的是有理函数；这里要的是**多项式**，所以取分子
Polynomial poly(const char *latex) { return parseExpression(latex).unwrap().getNumerator(); }

MultiRationalFunction frac(const char *numerator, const char *denominator) {
  return MultiRationalFunction::make(poly(numerator), poly(denominator)).unwrap();
}

MultiRationalFunction value(const char *latex) { return MultiRationalFunction(poly(latex)); }

} // namespace

int main() {
  std::cout << "=== 多元有理函数 MultiRationalFunction 测试 ===" << '\n';
  std::cout << std::unitbuf;

  // ---------- 构造与观察 ----------
  {
    const MultiRationalFunction half = frac("1", "2");
    CHECK_TRUE(half.numerator() == poly("1"));
    CHECK_TRUE(half.denominator() == poly("2"));
    CHECK_TRUE(!half.isZero() && !half.isOne());
    CHECK_TRUE(half.isPolynomial()); // 分母是常数 → 能降回多项式
    CHECK_TRUE(!frac("x", "y").isPolynomial());
    CHECK_TRUE(frac("x", "y").variables() == std::set<Variable>({Variable("x"), Variable("y")}));
    CHECK_TRUE(value("x + y").isPolynomial());
    CHECK_TRUE(MultiRationalFunction(Fraction(0, 1)).isZero());
  }

  // ---------- 约掉公共单项式 ----------
  {
    // (x²y)/(xy²) → x/y
    const MultiRationalFunction reduced = frac("x^2*y", "x*y^2");
    CHECK_TRUE(reduced.numerator() == poly("x"));
    CHECK_TRUE(reduced.denominator() == poly("y"));
    // 约不掉就保持原样（不做完整 GCD）
    const MultiRationalFunction kept = frac("x^2+y", "x");
    CHECK_TRUE(kept.numerator() == poly("x^2+y"));
  }

  // ---------- 符号规范化 ----------
  {
    // 分母首项为负 → 分子分母同时取负
    const MultiRationalFunction flipped = frac("-x", "1-y");
    CHECK_TRUE(!flipped.denominator().isZero());
    CHECK_TRUE(flipped == frac("x", "y-1"));
  }

  // ---------- 四则 ----------
  {
    // 1/2 + 1/3 = 5/6
    const MultiRationalFunction sum = MultiRationalFunction(Fraction(1, 2)) + MultiRationalFunction(Fraction(1, 3));
    CHECK_TRUE(sum == MultiRationalFunction(Fraction(5, 6)));
    // 1/2 - 1/3 = 1/6
    const MultiRationalFunction difference =
        MultiRationalFunction(Fraction(1, 2)) - MultiRationalFunction(Fraction(1, 3));
    CHECK_TRUE(difference == MultiRationalFunction(Fraction(1, 6)));
    // 乘除
    CHECK_TRUE((MultiRationalFunction(Fraction(2, 3)) * MultiRationalFunction(Fraction(3, 4))).unwrap() ==
               MultiRationalFunction(Fraction(1, 2)));
    CHECK_TRUE(MultiRationalFunction(Fraction(1, 2)) / MultiRationalFunction(Fraction(3, 4)) ==
               MultiRationalFunction(Fraction(2, 3)));
    // 除以零
    CHECK_ERR(MultiRationalFunction(Fraction(1, 2)) / MultiRationalFunction(Fraction(0, 1)),
              MathsError::ZeroDenominator);
    // 分母为零的构造
    CHECK_ERR(MultiRationalFunction::make(poly("1"), poly("0")), MathsError::ZeroDenominator);
    // 取负
    CHECK_TRUE(-MultiRationalFunction(Fraction(1, 2)) == MultiRationalFunction(Fraction(-1, 2)));
  }

  // ---------- 判等靠交叉相乘（不需要规范形）----------
  {
    // (x+y)/(x-y) 与 (x²-y²)/(x-y)² 是同一个分式吗？不是 —— 这里只验交叉相乘这条路走得通
    const MultiRationalFunction a = frac("x", "y");
    const MultiRationalFunction b = frac("x*z", "y*z"); // z 约掉后与 a 相等
    CHECK_TRUE(a == b);
    CHECK_TRUE(!(a == frac("y", "x")));
    CHECK_TRUE(MultiRationalFunction(Fraction(0, 1)) == MultiRationalFunction(Fraction(0, 1)));
    CHECK_TRUE(!(MultiRationalFunction(Fraction(0, 1)) == MultiRationalFunction(Fraction(1, 1))));
  }

  // ---------- 求值（有理赋值）----------
  {
    Scope scope;
    scope.assign(Variable("x"), Fraction(3, 1)).unwrap();
    scope.assign(Variable("y"), Fraction(4, 1)).unwrap();
    // (x+y)/(y-x) 在 (3,4) = 7
    CHECK_TRUE(frac("x+y", "y-x").evaluate(scope).unwrap() == Fraction(7, 1));
    // x/y = 3/4
    CHECK_TRUE(frac("x", "y").evaluate(scope).unwrap() == Fraction(3, 4));
    // 分母为零 → ZeroDenominator（那是「函数没定义」，不是算错）
    Scope zero;
    zero.assign(Variable("x"), Fraction(0, 1)).unwrap();
    zero.assign(Variable("y"), Fraction(0, 1)).unwrap();
    CHECK_ERR(frac("x", "y").evaluate(zero), MathsError::ZeroDenominator);
  }

  // ---------- 渲染 ----------
  {
    // 分母为 1 才省略分式线；分母是非 1 常数必须保留（否则会把 1/2 写成 1）
    CHECK_EQ(frac("x+y", "1").latex(), value("x+y").latex());
    CHECK_EQ(frac("x+y", "2").latex(), std::string("\\frac{x + y}{2}"));
    CHECK_EQ(frac("x+y", "2").str(), std::string("(x + y)/(2)"));
    CHECK_EQ(frac("1", "2").latex(), std::string("\\frac{1}{2}"));
    CHECK_TRUE(frac("x", "y").latex().find("frac") != std::string::npos);
    CHECK_TRUE(frac("x", "y").str().find('/') != std::string::npos);
  }

  // ---------- 求导：商法则与偏导 ----------
  {
    CHECK_TRUE(frac("x", "y").derivative(Variable("x")).unwrap() == frac("1", "y"));
    CHECK_TRUE(frac("x", "y").derivative(Variable("y")).unwrap() == frac("-x", "y^2"));
    CHECK_TRUE(frac("x^2*y", "1").derivative(Variable("x")).unwrap() == frac("2*x*y", "1"));
    CHECK_TRUE(frac("x^2*y", "1").derivative(Variable("y")).unwrap() == frac("x^2", "1"));
    CHECK_TRUE(frac("x^2+y^2", "x*y").derivative(Variable("x")).unwrap() == frac("x^2-y^2", "x^2*y"));
    CHECK_TRUE(frac("(x^2 + 1)", "x").derivative(Variable("x")).unwrap() == frac("x^2 - 1", "x^2"));

    // 分母是非 1 常数：求导后仍要保留分式线（isPolynomial 不改变渲染规则）
    const Result<MultiRationalFunction> scaled = frac("x^3", "2").derivative(Variable("x"));
    CHECK_OK(scaled);
    CHECK_TRUE(scaled.unwrap() == frac("3*x^2", "2"));
    CHECK_TRUE(scaled.unwrap().isPolynomial());
    CHECK_TRUE(scaled.unwrap().latex().find("\\frac") != std::string::npos);

    // 二阶偏导可连续调用
    const MultiRationalFunction twice =
        frac("x^3", "1").derivative(Variable("x")).unwrap().derivative(Variable("x")).unwrap();
    CHECK_TRUE(twice == frac("6*x", "1"));
  }

  // ---------- 求导：discardedVariables 与零/常数边界 ----------
  {
    const MultiRationalFunction identity = frac("x", "x");
    CHECK_TRUE(identity.discardedVariables().count(Variable("x")) == 1);
    const Result<MultiRationalFunction> identityDerived = identity.derivative(Variable("x"));
    CHECK_OK(identityDerived);
    CHECK_TRUE(identityDerived.unwrap().isZero());
    CHECK_TRUE(identityDerived.unwrap().discardedVariables() == std::set<Variable>({Variable("x")}));

    // 输入约掉过 x、y；求导时结果 1/y 又约掉 y —— 原约束与新约掉的都要留
    const MultiRationalFunction canceled = frac("x^2*y", "x*y^2");
    CHECK_TRUE(canceled.discardedVariables() == std::set<Variable>({Variable("x"), Variable("y")}));
    const Result<MultiRationalFunction> canceledDerived = canceled.derivative(Variable("x"));
    CHECK_OK(canceledDerived);
    CHECK_TRUE(canceledDerived.unwrap() == frac("1", "y"));
    CHECK_TRUE(canceledDerived.unwrap().discardedVariables() == std::set<Variable>({Variable("x"), Variable("y")}));

    // 不含求导变量 → 零，仍保留已有的 discardedVariables
    const Result<MultiRationalFunction> absent = canceled.derivative(Variable("z"));
    CHECK_OK(absent);
    CHECK_TRUE(absent.unwrap().isZero());
    CHECK_TRUE(absent.unwrap().discardedVariables() == std::set<Variable>({Variable("x"), Variable("y")}));

    // 零与常数
    CHECK_TRUE(MultiRationalFunction().derivative(Variable("x")).unwrap().isZero());
    CHECK_TRUE(MultiRationalFunction(Fraction(3, 2)).derivative(Variable("x")).unwrap().isZero());
  }

  // ---------- 求导：错误传播 ----------
  {
    const unsigned long long huge = static_cast<unsigned long long>(std::numeric_limits<long long>::max()) + 1ULL;
    const Polynomial hugePolynomial = Monomial(Fraction(1, 1), VarPowers{{Variable("x"), huge}});
    CHECK_ERR(MultiRationalFunction(hugePolynomial).derivative(Variable("x")), MathsError::NumericOverflow);
    CHECK_ERR(MultiRationalFunction::make(poly("1"), hugePolynomial).unwrap().derivative(Variable("x")),
              MathsError::NumericOverflow);
  }

  TEST_SUMMARY();
}
