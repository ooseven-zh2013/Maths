#include "../check.hpp"

#include <iostream>
#include <set>
#include <string>

import maths;

using namespace maths;

namespace {

RationalFunction rationalOf(const char *text) { return parseExpression(text).unwrap(); }

} // namespace

int main() {

  std::cout << "=== 求导测试 ===" << '\n';
  std::cout << std::unitbuf;

  // ---------- 多项式：逐项求导 ----------
  {
    const Result<RationalFunction> square = rationalOf("x^2").derivative(Variable("x"));
    CHECK_OK(square);
    CHECK_EQ(square.unwrap().latex(), std::string("2x"));
    CHECK_TRUE(square.unwrap() == rationalOf("2*x"));

    const Result<RationalFunction> cubic = rationalOf("x^3 + 2*x^2 - 5*x + 7").derivative(Variable("x"));
    CHECK_OK(cubic);
    CHECK_TRUE(cubic.unwrap() == rationalOf("3*x^2 + 4*x - 5"));

    // 常数、以及不含求导变量的项 → 0
    CHECK_TRUE(rationalOf("5/7").derivative(Variable("x")).unwrap().isZero());
    CHECK_TRUE(rationalOf("y^2").derivative(Variable("x")).unwrap().isZero());
    CHECK_TRUE(rationalOf("0").derivative(Variable("x")).unwrap().isZero());
  }

  // ---------- 商法则 ----------
  {
    CHECK_TRUE(rationalOf("1/x").derivative(Variable("x")).unwrap() == rationalOf("-1/x^2"));
    CHECK_TRUE(rationalOf("(x^2 + 1)/x").derivative(Variable("x")).unwrap() == rationalOf("(x^2 - 1)/x^2"));
    CHECK_TRUE(rationalOf("x/(x + 1)").derivative(Variable("x")).unwrap() == rationalOf("1/(x + 1)^2"));
    CHECK_TRUE(rationalOf("2*x/(x^2 + 1)").derivative(Variable("x")).unwrap() == rationalOf("2*(1 - x^2)/(x^2 + 1)^2"));

    // 分母是常数
    CHECK_TRUE(rationalOf("x^3/2").derivative(Variable("x")).unwrap() == rationalOf("3*x^2/2"));

    // (x^2-1)/(x-1) 求导后与原式一样等于 1（交叉相乘判等，不要求约分）
    const Result<RationalFunction> reduced = rationalOf("(x^2 - 1)/(x - 1)").derivative(Variable("x"));
    CHECK_OK(reduced);
    CHECK_TRUE(reduced.unwrap() == RationalFunction(Fraction(1, 1)));

    // 二阶导：可以连续调用
    const RationalFunction first = rationalOf("x^3").derivative(Variable("x")).unwrap();
    CHECK_TRUE(first.derivative(Variable("x")).unwrap() == rationalOf("6*x"));
  }

  // ---------- 多元偏导 ----------
  {
    CHECK_TRUE(rationalOf("x*y").derivative(Variable("x")).unwrap() == rationalOf("y"));
    CHECK_TRUE(rationalOf("x^2*y").derivative(Variable("x")).unwrap() == rationalOf("2*x*y"));
    CHECK_TRUE(rationalOf("x^2*y").derivative(Variable("y")).unwrap() == rationalOf("x^2"));
    CHECK_TRUE(rationalOf("1/(x*y)").derivative(Variable("x")).unwrap() == rationalOf("-1/(x^2*y)"));
  }

  // ---------- 代数系数有理式（RationalFunctionOf<RealAlgebraicNumber> 模板复用） ----------
  {
    const AlgebraicRationalFunction rule = toAlgebraic(rationalOf("x^2 - 3*x"));
    const Result<AlgebraicRationalFunction> derived = rule.derivative(Variable("x"));
    CHECK_OK(derived);
    CHECK_TRUE(derived.unwrap() == toAlgebraic(rationalOf("2*x - 3")));
  }

  // ---------- 定义域约束：化简约掉的变量不能丢 ----------
  {
    const RationalFunction identity = rationalOf("x/x"); // 化简成 1，但 x ≠ 0
    CHECK_TRUE(identity.discardedConstraints().count(Variable("x")) == 1);
    const Result<RationalFunction> derived = identity.derivative(Variable("x"));
    CHECK_OK(derived);
    CHECK_TRUE(derived.unwrap().isZero());
    CHECK_TRUE(derived.unwrap().discardedConstraints().count(Variable("x")) == 1);

    const RationalFunction quotient = rationalOf("x^2/x"); // 化简成 x，但 x ≠ 0
    const Result<RationalFunction> quotientDerived = quotient.derivative(Variable("x"));
    CHECK_OK(quotientDerived);
    CHECK_TRUE(quotientDerived.unwrap() == RationalFunction(Fraction(1, 1)));
    CHECK_TRUE(quotientDerived.unwrap().discardedConstraints().count(Variable("x")) == 1);
  }

  // ---------- Expression 分派 ----------
  {
    const Result<Expression> derived = Expression::parse("x^2 + 3*x + 1").unwrap().derivative(Variable("x"));
    CHECK_OK(derived);
    CHECK_TRUE(derived.unwrap().representation() == Expression::Representation::Rational);
    CHECK_EQ(derived.unwrap().latex(), std::string("2x + 3"));
    CHECK_TRUE(derived.unwrap().variables() == std::set<Variable>({Variable("x")}));

    // 多元偏导：结果仍含 x 与 y
    const Result<Expression> partial = Expression::parse("x^2*y").unwrap().derivative(Variable("x"));
    CHECK_OK(partial);
    CHECK_TRUE(partial.unwrap().variables() == std::set<Variable>({Variable("x"), Variable("y")}));
    Scope point;
    point.assign(Variable("x"), Fraction(2, 1)).unwrap();
    point.assign(Variable("y"), Fraction(3, 1)).unwrap();
    CHECK_TRUE(partial.unwrap().evaluate(point).unwrap() == RealAlgebraicNumber(Fraction(12, 1))); // 2·2·3

    // 代数系数：√2*x 的导数是 √2
    const Result<Expression> algebraic = Expression::parse("\\sqrt{2}*x").unwrap().derivative(Variable("x"));
    CHECK_OK(algebraic);
    CHECK_TRUE(algebraic.unwrap().representation() == Expression::Representation::AlgebraicRational);
    CHECK_TRUE(algebraic.unwrap().evaluate(Scope()).unwrap() == RealAlgebraicNumber::parse("\\sqrt{2}").unwrap());

    // 纯数值：与变量无关，导数为 0
    const Result<Expression> constant = Expression::parse("\\sqrt{2}").unwrap().derivative(Variable("x"));
    CHECK_OK(constant);
    CHECK_TRUE(constant.unwrap().representation() == Expression::Representation::Rational);
    CHECK_EQ(constant.unwrap().latex(), std::string("0"));

    // 多元塔：d/dx √(x²+y²) = x/√(x²+y²)
    const Result<Expression> multiTower = Expression::parse("\\sqrt{x^2+y^2}").unwrap().derivative(Variable("x"));
    CHECK_OK(multiTower);
    CHECK_TRUE(multiTower.unwrap().representation() == Expression::Representation::MultiTower);
    CHECK_TRUE(multiTower.unwrap().variables() == std::set<Variable>({Variable("x"), Variable("y")}));
    Scope multiPoint;
    multiPoint.assign(Variable("x"), Fraction(3, 1)).unwrap();
    multiPoint.assign(Variable("y"), Fraction(4, 1)).unwrap();
    CHECK_TRUE(multiTower.unwrap().evaluate(multiPoint).unwrap() == RealAlgebraicNumber(Fraction(3, 5)));

    const Result<Expression> multiTowerY = Expression::parse("\\sqrt{x^2+y^2}").unwrap().derivative(Variable("y"));
    CHECK_OK(multiTowerY);
    CHECK_TRUE(multiTowerY.unwrap().representation() == Expression::Representation::MultiTower);
    CHECK_TRUE(multiTowerY.unwrap().evaluate(multiPoint).unwrap() == RealAlgebraicNumber(Fraction(4, 5)));

    // 不含求导变量的多元塔 → 零，仍保持 MultiTower 表示
    const Result<Expression> multiTowerAbsent = Expression::parse("\\sqrt{x^2+y^2}").unwrap().derivative(Variable("z"));
    CHECK_OK(multiTowerAbsent);
    CHECK_TRUE(multiTowerAbsent.unwrap().representation() == Expression::Representation::MultiTower);
    CHECK_TRUE(multiTowerAbsent.unwrap().asMultiTower() != nullptr);
    CHECK_TRUE(multiTowerAbsent.unwrap().asMultiTower()->isZero());
    CHECK_TRUE(multiTowerAbsent.unwrap().evaluate(multiPoint).unwrap() == RealAlgebraicNumber(Fraction(0, 1)));

    // 嵌套多元塔也能求导
    const Result<Expression> nestedMultiTower =
        Expression::parse("\\sqrt{1+\\sqrt{x^2+y^2}}").unwrap().derivative(Variable("x"));
    CHECK_OK(nestedMultiTower);
    CHECK_TRUE(nestedMultiTower.unwrap().representation() == Expression::Representation::MultiTower);
    CHECK_TRUE(nestedMultiTower.unwrap().evaluate(multiPoint).unwrap() ==
               RealAlgebraicNumber::nthRootOf(Fraction(3, 200), 2).unwrap());

    // 还没有实现的表示：明确报专属错误码，不静默给错
    CHECK_ERR(Expression::parse("\\sqrt{x}").unwrap().derivative(Variable("x")), MathsError::DerivativeNotSupported);
    CHECK_ERR(Expression::parse("|x|").unwrap().derivative(Variable("x")), MathsError::DerivativeNotSupported);
    CHECK_ERR(Expression::parse("\\sqrt{1+\\sqrt{x}}").unwrap().derivative(Variable("x")),
              MathsError::DerivativeNotSupported);
    CHECK_ERR(Expression::parse("|x-y|").unwrap().derivative(Variable("x")), MathsError::DerivativeNotSupported);
  }

  TEST_SUMMARY();
}
