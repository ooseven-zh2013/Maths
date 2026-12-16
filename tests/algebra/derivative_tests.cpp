#include "../check.hpp"

#include <iostream>
#include <set>
#include <string>

import maths;

using namespace maths;

namespace {

RationalFunction rationalOf(const char *text) { return parseExpression(text).unwrap(); }
RadicalExtension radicalOf(const char *text) { return parseRadicalExpression(text).unwrap(); }
TowerExtension towerOf(const char *text) { return parseTowerExpression(text).unwrap(); }
RealFunction functionOf(const char *text) { return RealFunction::make(parseExpression(text).unwrap()).unwrap(); }
RealAlgebraicNumber pointValue(const RadicalExtension &value, long long point) {
  Scope scope;
  scope.assign(Variable("x"), Fraction(point, 1)).unwrap();
  return value.evaluate(scope).unwrap();
}
RealAlgebraicNumber pointValue(const TowerExtension &value, long long point) {
  Scope scope;
  scope.assign(Variable("x"), Fraction(point, 1)).unwrap();
  return value.evaluate(scope).unwrap();
}
RealAlgebraicNumber pointValue(const Expression &value, long long point) {
  Scope scope;
  scope.assign(Variable("x"), Fraction(point, 1)).unwrap();
  return value.evaluate(scope).unwrap();
}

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

  // ---------- 根式扩张 RadicalExtension：隐式/链式法则 ----------
  {
    const Variable x("x");

    // √x' = 1/(2√x)（等价根式形式 1/(2x)·√x）
    const RadicalExtension rootX = radicalOf("\\sqrt{x}");
    const Result<RadicalExtension> rootDerived = rootX.derivative(x);
    CHECK_OK(rootDerived);
    CHECK_TRUE(rootDerived.unwrap() == (RadicalExtension(Fraction(1, 2)) / rootX).unwrap());
    CHECK_TRUE(pointValue(rootDerived.unwrap(), 4) == RealAlgebraicNumber(Fraction(1, 4)));
    CHECK_TRUE(pointValue(rootDerived.unwrap(), 9) == RealAlgebraicNumber(Fraction(1, 6)));

    // √(x²+1)' = x/√(x²+1)
    const RadicalExtension quadratic = radicalOf("\\sqrt{x^2+1}");
    const Result<RadicalExtension> quadraticDerived = quadratic.derivative(x);
    CHECK_OK(quadraticDerived);
    CHECK_TRUE(quadraticDerived.unwrap() == (RadicalExtension(rationalOf("x")) / quadratic).unwrap());
    CHECK_TRUE(pointValue(quadraticDerived.unwrap(), 0) == RealAlgebraicNumber(Fraction(0, 1)));
    CHECK_TRUE(pointValue(quadraticDerived.unwrap(), 3) == RealAlgebraicNumber::nthRootOf(Fraction(9, 10), 2).unwrap());

    // 和：√x + √(x+1) 逐项求导，结果等于两边导数之和
    const RadicalExtension rootXPlusOne = radicalOf("\\sqrt{x+1}");
    const RadicalExtension sum = radicalOf("\\sqrt{x}+\\sqrt{x+1}");
    const Result<RadicalExtension> sumDerived = sum.derivative(x);
    CHECK_OK(sumDerived);
    const Result<RadicalExtension> rootPlusDerived = rootXPlusOne.derivative(x);
    CHECK_OK(rootPlusDerived);
    const Result<RadicalExtension> sumByParts = rootDerived.unwrap() + rootPlusDerived.unwrap();
    CHECK_OK(sumByParts);
    CHECK_TRUE(sumDerived.unwrap() == sumByParts.unwrap());
    const RealAlgebraicNumber rootThree = RealAlgebraicNumber::nthRootOf(Fraction(3, 1), 2).unwrap();
    const RealAlgebraicNumber sumExpected =
        (RealAlgebraicNumber(Fraction(1, 2)) / rootThree).unwrap() + RealAlgebraicNumber(Fraction(1, 4));
    CHECK_TRUE(pointValue(sumDerived.unwrap(), 3) == sumExpected);

    // 积：√x·√(x+1) 按乘积法则
    const RadicalExtension product = radicalOf("\\sqrt{x}*\\sqrt{x+1}");
    const Result<RadicalExtension> productDerived = product.derivative(x);
    CHECK_OK(productDerived);
    const RealAlgebraicNumber productExpected =
        (RealAlgebraicNumber(Fraction(1, 1)) / rootThree).unwrap() + rootThree * RealAlgebraicNumber(Fraction(1, 4));
    CHECK_TRUE(pointValue(productDerived.unwrap(), 3) == productExpected);

    // 商：1/√x' = -1/(2x√x)，在 x=4 处为 -1/16
    const RadicalExtension reciprocal = radicalOf("1/\\sqrt{x}");
    const Result<RadicalExtension> reciprocalDerived = reciprocal.derivative(x);
    CHECK_OK(reciprocalDerived);
    CHECK_TRUE(pointValue(reciprocalDerived.unwrap(), 4) == RealAlgebraicNumber(Fraction(-1, 16)));
    // √x/√(x+1)' 在 x=3 处为 1/(16√3) = √3/48
    const RadicalExtension quotient = radicalOf("\\sqrt{x}/\\sqrt{x+1}");
    const Result<RadicalExtension> quotientDerived = quotient.derivative(x);
    CHECK_OK(quotientDerived);
    CHECK_TRUE(pointValue(quotientDerived.unwrap(), 3) == rootThree * RealAlgebraicNumber(Fraction(1, 48)));

    // 常系数：3√x' = 3/(2√x)，在 x=4 处为 3/4
    const Result<RadicalExtension> scaledDerived = radicalOf("3\\sqrt{x}").derivative(x);
    CHECK_OK(scaledDerived);
    CHECK_TRUE(pointValue(scaledDerived.unwrap(), 4) == RealAlgebraicNumber(Fraction(3, 4)));

    // 不含求导变量的根式按常数处理，导数为 0
    const Result<RadicalExtension> unrelated = rootX.derivative(Variable("y"));
    CHECK_OK(unrelated);
    CHECK_TRUE(unrelated.unwrap().isZero());
  }

  // ---------- 一元塔 TowerExtension：逐层链式法则 ----------
  {
    const Variable x("x");

    // √x（深度 1 的塔）' = 1/(2√x)，在 x=4 处为 1/4
    const TowerExtension towerRoot = towerOf("\\sqrt{x}");
    const Result<TowerExtension> towerRootDerived = towerRoot.derivative(x);
    CHECK_OK(towerRootDerived);
    CHECK_TRUE(pointValue(towerRootDerived.unwrap(), 4) == RealAlgebraicNumber(Fraction(1, 4)));

    // √(1+√x)' = 1/(4√x·√(1+√x))，在 x=4 处为 1/(8√3)
    const TowerExtension nested = towerOf("\\sqrt{1+\\sqrt{x}}");
    const Result<TowerExtension> nestedDerived = nested.derivative(x);
    CHECK_OK(nestedDerived);
    const RealAlgebraicNumber nestedExpected =
        (RealAlgebraicNumber(Fraction(1, 8)) / RealAlgebraicNumber::nthRootOf(Fraction(3, 1), 2).unwrap()).unwrap();
    CHECK_TRUE(pointValue(nestedDerived.unwrap(), 4) == nestedExpected);

    // √(1+√(1+√x))' = 1/(8·y₀·y₁·y₂)（塔里直接判等）
    const TowerExtension triple = towerOf("\\sqrt{1+\\sqrt{1+\\sqrt{x}}}");
    const Result<TowerExtension> tripleDerived = triple.derivative(x);
    CHECK_OK(tripleDerived);
    const TowerExtension generator0 = TowerExtension::generatorOf(triple, 0).unwrap();
    const TowerExtension generator1 = TowerExtension::generatorOf(triple, 1).unwrap();
    const TowerExtension generator2 = TowerExtension::generatorOf(triple, 2).unwrap();
    const TowerExtension oneAtTriple = triple.lifting(RationalFunction(Fraction(1, 1))).unwrap();
    const TowerExtension eightAtTriple = triple.lifting(RationalFunction(Fraction(8, 1))).unwrap();
    const Result<TowerExtension> scaledAtTriple = eightAtTriple * generator0;
    CHECK_OK(scaledAtTriple);
    const Result<TowerExtension> scaledMore = scaledAtTriple.unwrap() * generator1;
    CHECK_OK(scaledMore);
    const Result<TowerExtension> denominatorAtTriple = scaledMore.unwrap() * generator2;
    CHECK_OK(denominatorAtTriple);
    const TowerExtension tripleExpected = oneAtTriple.dividedBy(denominatorAtTriple.unwrap()).unwrap();
    CHECK_TRUE(tripleDerived.unwrap() == tripleExpected);

    // 变量不符：塔只对实际出现的一元变量求导
    CHECK_ERR(nested.derivative(Variable("y")), MathsError::DerivativeNotSupported);
  }

  // ---------- 一元分段 PiecewiseFunction：逐支求导 + 去掉边界点 ----------
  {
    const Variable x("x");

    // |x|'：x>0 为 1，x<0 为 -1；x=0 不可导，不能算进定义域
    const PiecewiseFunction absolute = absoluteValue().unwrap();
    const Result<PiecewiseFunction> absoluteDerived = absolute.derivative(x);
    CHECK_OK(absoluteDerived);
    const PiecewiseFunction slope = absoluteDerived.unwrap();
    CHECK_TRUE(slope.branchCount() == std::size_t(2));
    CHECK_TRUE(slope.variable() == x);
    CHECK_TRUE(slope.at(Fraction(3, 1)).unwrap() == RealAlgebraicNumber(Fraction(1, 1)));
    CHECK_TRUE(slope.at(Fraction(-3, 1)).unwrap() == RealAlgebraicNumber(Fraction(-1, 1)));
    CHECK_ERR(slope.at(Fraction(0, 1)), MathsError::OutsideDomain);
    CHECK_TRUE(!slope.domain().contains(RealAlgebraicNumber(Fraction(0, 1))));
    CHECK_TRUE(slope.domain().contains(RealAlgebraicNumber(Fraction(1, 1))));
    CHECK_TRUE(slope.domain().contains(RealAlgebraicNumber(Fraction(-1, 1))));

    // max(x, 1)：x>1 导数为 1，x<1 导数为 0；分界点 x=1 被去掉
    const PiecewiseFunction ramp = maximumOf(functionOf("x"), functionOf("1")).unwrap();
    const Result<PiecewiseFunction> rampDerived = ramp.derivative(x);
    CHECK_OK(rampDerived);
    CHECK_TRUE(rampDerived.unwrap().at(Fraction(2, 1)).unwrap() == RealAlgebraicNumber(Fraction(1, 1)));
    CHECK_TRUE(rampDerived.unwrap().at(Fraction(0, 1)).unwrap() == RealAlgebraicNumber(Fraction(0, 1)));
    CHECK_ERR(rampDerived.unwrap().at(Fraction(1, 1)), MathsError::OutsideDomain);

    // 含根式规则的分段：√x 单支在 [0,+∞)，导数在 (0,+∞) 上为 1/(2√x)
    const PiecewiseFunction piecewiseRoot =
        PiecewiseFunction::make({RealFunction::make(radicalOf("\\sqrt{x}")).unwrap()}).unwrap();
    const Result<PiecewiseFunction> piecewiseRootDerived = piecewiseRoot.derivative(x);
    CHECK_OK(piecewiseRootDerived);
    CHECK_TRUE(piecewiseRootDerived.unwrap().at(Fraction(4, 1)).unwrap() == RealAlgebraicNumber(Fraction(1, 4)));
    CHECK_ERR(piecewiseRootDerived.unwrap().at(Fraction(0, 1)), MathsError::OutsideDomain);

    // 含塔规则的分段：√(1+√x) 单支
    const TowerExtension piecewiseNestedTower = towerOf("\\sqrt{1+\\sqrt{x}}");
    const RealFunction towerBranch = RealFunction::make(FunctionRule::towerOf(piecewiseNestedTower)).unwrap();
    const PiecewiseFunction piecewiseTower = PiecewiseFunction::make({towerBranch}).unwrap();
    const Result<PiecewiseFunction> piecewiseTowerDerived = piecewiseTower.derivative(x);
    CHECK_OK(piecewiseTowerDerived);
    const RealAlgebraicNumber piecewiseNestedExpected =
        (RealAlgebraicNumber(Fraction(1, 8)) / RealAlgebraicNumber::nthRootOf(Fraction(3, 1), 2).unwrap()).unwrap();
    CHECK_TRUE(piecewiseTowerDerived.unwrap().at(Fraction(4, 1)).unwrap() == piecewiseNestedExpected);
    CHECK_ERR(piecewiseTowerDerived.unwrap().at(Fraction(0, 1)), MathsError::OutsideDomain);

    // 只在孤立点上定义的函数处处不可导 → 明确报错
    const RealFunction isolated =
        RealFunction::make(rationalOf("1"), RealSet::point(RealAlgebraicNumber(Fraction(0, 1))).unwrap()).unwrap();
    const PiecewiseFunction singlePoint = PiecewiseFunction::make({isolated}).unwrap();
    CHECK_ERR(singlePoint.derivative(x), MathsError::DerivativeNotSupported);

    // 自变量不符
    CHECK_ERR(absolute.derivative(Variable("y")), MathsError::DerivativeNotSupported);
  }

  // ---------- Expression 分派 ----------
  {
    const Variable x("x");
    const Result<Expression> derived = Expression::parse("x^2 + 3*x + 1").unwrap().derivative(x);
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

    // 根式：分派到 Radical 表示，variables 跟着结果走，不再回显成绝对值
    const Result<Expression> radicalDerived = Expression::parse("\\sqrt{x}").unwrap().derivative(Variable("x"));
    CHECK_OK(radicalDerived);
    CHECK_TRUE(radicalDerived.unwrap().representation() == Expression::Representation::Radical);
    CHECK_TRUE(radicalDerived.unwrap().variables() == std::set<Variable>({Variable("x")}));
    CHECK_TRUE(!radicalDerived.unwrap().writtenAsAbsoluteValue());
    CHECK_TRUE(pointValue(radicalDerived.unwrap(), 4) == RealAlgebraicNumber(Fraction(1, 4)));

    const Result<Expression> radicalQuadratic = Expression::parse("\\sqrt{x^2+1}").unwrap().derivative(Variable("x"));
    CHECK_OK(radicalQuadratic);
    CHECK_TRUE(radicalQuadratic.unwrap().representation() == Expression::Representation::Radical);
    CHECK_TRUE(pointValue(radicalQuadratic.unwrap(), 0) == RealAlgebraicNumber(Fraction(0, 1)));

    // 一元塔：分派到 Tower 表示
    const Result<Expression> towerDerived = Expression::parse("\\sqrt{1+\\sqrt{x}}").unwrap().derivative(Variable("x"));
    CHECK_OK(towerDerived);
    CHECK_TRUE(towerDerived.unwrap().representation() == Expression::Representation::Tower);
    CHECK_TRUE(towerDerived.unwrap().variables() == std::set<Variable>({Variable("x")}));
    CHECK_TRUE(!towerDerived.unwrap().writtenAsAbsoluteValue());
    const RealAlgebraicNumber expressionTowerExpected =
        (RealAlgebraicNumber(Fraction(1, 8)) / RealAlgebraicNumber::nthRootOf(Fraction(3, 1), 2).unwrap()).unwrap();
    CHECK_TRUE(pointValue(towerDerived.unwrap(), 4) == expressionTowerExpected);

    const Result<Expression> tripleTowerDerived =
        Expression::parse("\\sqrt{1+\\sqrt{1+\\sqrt{x}}}").unwrap().derivative(Variable("x"));
    CHECK_OK(tripleTowerDerived);
    CHECK_TRUE(tripleTowerDerived.unwrap().representation() == Expression::Representation::Tower);
    CHECK_TRUE(tripleTowerDerived.unwrap().variables() == std::set<Variable>({Variable("x")}));
    CHECK_TRUE(!tripleTowerDerived.unwrap().writtenAsAbsoluteValue());
    CHECK_TRUE(tripleTowerDerived.unwrap().asTower() != nullptr);

    // 一元分段：分派到 Piecewise 表示，边界点不可导
    const Expression absoluteExpression = Expression::parse("|x|").unwrap();
    CHECK_TRUE(absoluteExpression.writtenAsAbsoluteValue());
    const Result<Expression> piecewiseDerived = absoluteExpression.derivative(Variable("x"));
    CHECK_OK(piecewiseDerived);
    CHECK_TRUE(piecewiseDerived.unwrap().representation() == Expression::Representation::Piecewise);
    CHECK_TRUE(piecewiseDerived.unwrap().variables() == std::set<Variable>({Variable("x")}));
    CHECK_TRUE(!piecewiseDerived.unwrap().writtenAsAbsoluteValue());
    CHECK_TRUE(pointValue(piecewiseDerived.unwrap(), 2) == RealAlgebraicNumber(Fraction(1, 1)));
    CHECK_TRUE(pointValue(piecewiseDerived.unwrap(), -2) == RealAlgebraicNumber(Fraction(-1, 1)));
    CHECK_ERR(piecewiseDerived.unwrap().evaluate([] {
      Scope point;
      point.assign(Variable("x"), Fraction(0, 1)).unwrap();
      return point;
    }()),
              MathsError::OutsideDomain);
    CHECK_TRUE(piecewiseDerived.unwrap().asPiecewise() != nullptr);
    CHECK_TRUE(!piecewiseDerived.unwrap().asPiecewise()->domain().contains(RealAlgebraicNumber(Fraction(0, 1))));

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

    // 仍未实现的表示与变量不符：明确报专属错误码，不静默给错
    CHECK_ERR(Expression::parse("|x-y|").unwrap().derivative(Variable("x")), MathsError::DerivativeNotSupported);
    CHECK_ERR(Expression::parse("\\sqrt{1+\\sqrt{x}}").unwrap().derivative(Variable("y")),
              MathsError::DerivativeNotSupported);
    CHECK_ERR(Expression::parse("|x|").unwrap().derivative(Variable("y")), MathsError::DerivativeNotSupported);
  }

  TEST_SUMMARY();
}
