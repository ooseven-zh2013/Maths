#include "../check.hpp"

#include <iostream>
#include <limits>
#include <set>
#include <string>

import maths;

using namespace maths;

namespace {

MultiRationalFunction mrf(const char *numerator, const char *denominator = "1") {
  return MultiRationalFunction::make(parseExpression(numerator).unwrap().getNumerator(),
                                     parseExpression(denominator).unwrap().getNumerator())
      .unwrap();
}

using Flat = MultiTowerExtension::Flat;

// 深度 1：y₁² = x²+y²
const std::vector<Flat> kRootSumSquares = {Flat{mrf("x^2+y^2")}};

// 深度 2：y₁² = x²+y²、y₂² = 1 + y₁
const std::vector<Flat> kNested = {Flat{mrf("x^2+y^2")}, Flat{mrf("1"), mrf("1")}};

MultiTowerExtension element(const std::vector<Flat> &relations, const Flat &flat) {
  return MultiTowerExtension::fromMasks(relations, flat).unwrap();
}

MultiTowerExtension rootOfSumSquares() { return element(kRootSumSquares, Flat{mrf("0"), mrf("1")}); }

MultiTowerExtension rootOfNested() { return element(kNested, Flat{mrf("0"), mrf("0"), mrf("1"), mrf("0")}); }

Scope point(long long x, long long y) {
  Scope scope;
  scope.assign(Variable("x"), Fraction(x, 1)).unwrap();
  scope.assign(Variable("y"), Fraction(y, 1)).unwrap();
  return scope;
}

RealAlgebraicNumber valueAt(const MultiTowerExtension &value, long long x, long long y) {
  return value.evaluate(point(x, y)).unwrap();
}

} // namespace

int main() {
  std::cout << "=== 多元塔 MultiTowerExtension 测试 ===" << '\n';
  std::cout << std::unitbuf;

  // ---------- 深度 1：√(x²+y²) ----------
  {
    const MultiTowerExtension root = rootOfSumSquares();
    CHECK_TRUE(root.depth() == std::size_t(1));
    CHECK_TRUE(!root.isZero());
    CHECK_TRUE(root.variables() == std::set<Variable>({Variable("x"), Variable("y")}));
    // 在 (3,4) 上是 5
    CHECK_TRUE(valueAt(root, 3, 4) == RealAlgebraicNumber(Fraction(5, 1)));
    // (√(x²+y²))² = x²+y² —— 乘法要把 y₁² 换回 f₁
    const MultiTowerExtension squared = (root * root).unwrap();
    CHECK_TRUE(squared == element(kRootSumSquares, Flat{mrf("x^2+y^2"), mrf("0")}));
    CHECK_TRUE(valueAt(squared, 3, 4) == RealAlgebraicNumber(Fraction(25, 1)));
  }

  // ---------- 深度 2：√(1+√(x²+y²)) ----------
  {
    const MultiTowerExtension nested = rootOfNested();
    CHECK_TRUE(nested.depth() == std::size_t(2));
    // y₂·y₂ = 1 + y₁ —— 塔与「独立生成元」唯一真正的差别
    CHECK_TRUE((nested * nested).unwrap() == element(kNested, Flat{mrf("1"), mrf("1"), mrf("0"), mrf("0")}));
    // 在 (0,0) 上：√(1+0) = 1
    CHECK_TRUE(valueAt(nested, 0, 0) == RealAlgebraicNumber(Fraction(1, 1)));
    // 在 (3,4) 上：√(1+5) = √6
    const RealAlgebraicNumber six = RealAlgebraicNumber::nthRootOf(Fraction(6, 1), 2).unwrap();
    CHECK_TRUE(valueAt(nested, 3, 4) == six);
  }

  // ---------- 加减与取负 ----------
  {
    const MultiTowerExtension root = rootOfSumSquares();
    const MultiTowerExtension twice = (root + root).unwrap();
    CHECK_TRUE(twice == element(kRootSumSquares, Flat{mrf("0"), mrf("2")}));
    CHECK_TRUE((root + root.negate()).unwrap() == element(kRootSumSquares, Flat{mrf("0"), mrf("0")}));
    CHECK_TRUE(valueAt(root.negate(), 3, 4) == RealAlgebraicNumber(Fraction(-5, 1)));
  }

  // ---------- 判等与同塔 ----------
  {
    const MultiTowerExtension a = rootOfSumSquares();
    const MultiTowerExtension b = rootOfSumSquares();
    CHECK_TRUE(a == b);
    CHECK_TRUE(a.sameTower(b));
    // 不同的塔不能运算
    const MultiTowerExtension other = element(kNested, Flat{mrf("0"), mrf("0"), mrf("1"), mrf("0")});
    CHECK_ERR(a + other, MathsError::InvalidExpression);
    CHECK_TRUE(!a.sameTower(other));
  }

  // ---------- 往上接一层 ----------
  {
    const MultiTowerExtension base = rootOfSumSquares();
    // y₂² = 1 + y₁
    const MultiTowerExtension two = base.adjoining(Flat{mrf("1"), mrf("1")}).unwrap(); // 长度 2^1 = 2 ✓
    CHECK_TRUE(two.depth() == std::size_t(2));
    // 长度不对 → 拒收
    CHECK_ERR(base.adjoining(Flat{mrf("1")}), MathsError::NestedRadical);
    // 整条关系全零 → √0 之后那层退化
    CHECK_ERR(MultiTowerExtension::make(mrf("0"), {Flat{mrf("0")}}), MathsError::InvalidRange);
    // relations[1] 长度必须是 2^1
    CHECK_ERR(MultiTowerExtension::make(mrf("0"), {Flat{mrf("x")}, Flat{mrf("1")}}), MathsError::NestedRadical);
  }

  // ---------- ℚ(x,y) 里的元素放进塔 ----------
  {
    const MultiTowerExtension base = rootOfSumSquares();
    const MultiTowerExtension lifted = base.lifting(mrf("x")).unwrap();
    CHECK_TRUE(lifted == element(kRootSumSquares, Flat{mrf("x"), mrf("0")}));
    CHECK_TRUE(valueAt(lifted, 3, 4) == RealAlgebraicNumber(Fraction(3, 1)));
  }

  // ---------- 塔分母：多元塔的除法也有正常表示 ----------
  {
    // 1/(x²+y²) 在 (3,4) 上是 1/25；1/√(x²+y²) 显示成分母含根号的分式
    const MultiTowerExtension reciprocal = parseMultiTowerExpression("1/\\sqrt{x^2+y^2}").unwrap();
    CHECK_TRUE(reciprocal.latex().find("frac") != std::string::npos);
    CHECK_TRUE(valueAt(reciprocal, 3, 4) == RealAlgebraicNumber(Fraction(1, 5)));
    // 乘回去等于 1
    const MultiTowerExtension root = parseMultiTowerExpression("\\sqrt{x^2+y^2}").unwrap();
    CHECK_TRUE((reciprocal * root).unwrap().evaluate(point(3, 4)).unwrap() == RealAlgebraicNumber(Fraction(1, 1)));
    // 没有根号的输入不走这个入口（那是多元有理函数的事）
    CHECK_ERR(parseMultiTowerExpression("x/(x^2+y^2)"), MathsError::InvalidExpression);
  }

  // ---------- 渲染 ----------
  {
    const MultiTowerExtension root = rootOfSumSquares();
    CHECK_TRUE(root.latex().find("sqrt") != std::string::npos);
    CHECK_TRUE(rootOfNested().latex().find("sqrt") != std::string::npos);
  }

  // ---------- 求导：逐层链式法则 ----------
  {
    const MultiTowerExtension root = rootOfSumSquares();
    const Result<MultiTowerExtension> dx = root.derivative(Variable("x"));
    CHECK_OK(dx);
    CHECK_TRUE(dx.unwrap().sameTower(root));
    CHECK_TRUE(dx.unwrap() == parseMultiTowerExpression("x/\\sqrt{x^2+y^2}").unwrap());
    CHECK_TRUE(valueAt(dx.unwrap(), 3, 4) == RealAlgebraicNumber(Fraction(3, 5)));
    // 导数在 (0,0) 没有定义：分母 √(x²+y²) 为零 → ZeroDenominator
    CHECK_ERR(dx.unwrap().evaluate(point(0, 0)), MathsError::ZeroDenominator);

    const Result<MultiTowerExtension> dy = root.derivative(Variable("y"));
    CHECK_OK(dy);
    CHECK_TRUE(dy.unwrap() == parseMultiTowerExpression("y/\\sqrt{x^2+y^2}").unwrap());
    CHECK_TRUE(valueAt(dy.unwrap(), 3, 4) == RealAlgebraicNumber(Fraction(4, 5)));

    // 不含求导变量 → 零，仍是同一条塔
    const Result<MultiTowerExtension> dz = root.derivative(Variable("z"));
    CHECK_OK(dz);
    CHECK_TRUE(dz.unwrap().isZero());
    CHECK_TRUE(dz.unwrap().sameTower(root));
    CHECK_TRUE(dz.unwrap().evaluate(point(3, 4)).unwrap() == RealAlgebraicNumber(Fraction(0, 1)));
  }

  // 深度 2：√(1+√(x²+y²)) 的导数要逐层穿过 y₁ 与 y₂
  {
    const MultiTowerExtension nested = rootOfNested();
    const Result<MultiTowerExtension> dx = nested.derivative(Variable("x"));
    CHECK_OK(dx);
    CHECK_TRUE(dx.unwrap().sameTower(nested));
    // 在 (3,4)：x / (2 √(x²+y²) √(1+√(x²+y²))) = 3/(10√6) = √(3/200)
    CHECK_TRUE(dx.unwrap().evaluate(point(3, 4)).unwrap() ==
               RealAlgebraicNumber::nthRootOf(Fraction(3, 200), 2).unwrap());
  }

  // 深度 0：ℚ(x,y) 里的元素
  {
    const MultiTowerExtension rational = MultiTowerExtension::rational(mrf("x^2")).unwrap();
    const Result<MultiTowerExtension> dx = rational.derivative(Variable("x"));
    CHECK_OK(dx);
    CHECK_TRUE(dx.unwrap().depth() == std::size_t(0));
    CHECK_TRUE(dx.unwrap() == MultiTowerExtension::rational(mrf("2*x")).unwrap());

    const Result<MultiTowerExtension> constant =
        MultiTowerExtension::rational(mrf("3")).unwrap().derivative(Variable("x"));
    CHECK_OK(constant);
    CHECK_TRUE(constant.unwrap().isZero());
    CHECK_TRUE(constant.unwrap() == MultiTowerExtension::rational(mrf("0")).unwrap());

    const Result<MultiTowerExtension> zero = MultiTowerExtension::rational(mrf("0")).unwrap().derivative(Variable("x"));
    CHECK_OK(zero);
    CHECK_TRUE(zero.unwrap().isZero());
  }

  // ---------- 求导：错误传播 ----------
  {
    const unsigned long long huge = static_cast<unsigned long long>(std::numeric_limits<long long>::max()) + 1ULL;
    const Polynomial hugePolynomial = Monomial(Fraction(1, 1), VarPowers{{Variable("x"), huge}});
    const MultiTowerExtension hugeTower = MultiTowerExtension::rational(MultiRationalFunction(hugePolynomial)).unwrap();
    CHECK_ERR(hugeTower.derivative(Variable("x")), MathsError::NumericOverflow);
  }

  TEST_SUMMARY();
}
