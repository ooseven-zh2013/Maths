# maths.algebra:rational_multi — 多元有理函数

对应 `src/algebra/rational_multi.cppm`。一元版本是
[rational_function.md](rational_function.md)（`RationalFunction`）；这里的
`MultiRationalFunction` 是

    P(x₁, …, xₙ) / Q(x₁, …, xₙ)

其中 P、Q 都是多元多项式（[algebraic_expression.md](algebraic_expression.md) 的 `Polynomial`）。

## 与一元的边界

一元 `RationalFunction` 建在 `UnivariatePolynomial` 上，并且自带「天然定义域」与
`discardedConstraints`。多元这一层**只管分式本身**：

- 定义域（`Q ≠ 0`、约掉的变量 ≠ 0）由 [domain_multi.md](domain_multi.md) 的 `domainOf`
  构造为 `ConstraintSystem`
- 带定义域的多元函数是 [function_multi.md](function_multi.md) 的 `MultiFunction`

这样多元塔（[tower_multi.md](tower_multi.md)）可以直接把它当系数域用。

## 构造与两件廉价规范化

| 写法 | 结果 |
| --- | --- |
| `MultiRationalFunction()` | 零（0/1） |
| `MultiRationalFunction(Fraction(3, 4))` | 常数 3/4 |
| `MultiRationalFunction(polynomial)` | 多项式（分母 1） |
| `MultiRationalFunction::make(numerator, denominator)` | 分母为零 → `ZeroDenominator` |

`make` 只做两件便宜的事：

1. **约掉公共单项式** —— 每个变量取分子分母两侧的最小指数；`(x²y)/(xy²)` → `x/y`。
   除不尽就保持原样（`(x²+y)/x` 不动）
2. **分母符号归一** —— 分母首项系数为负时分子分母同时取负，让渲染的符号稳定

**不做完整多元 GCD，也不做最简规范形** —— `(x-y)/(x²-y²)` 保持原样。
判等靠交叉相乘，所以不影响正确性，只影响渲染长度（反复运算会变大）。

约公共单项式会「除掉变量」，被除掉的变量记在 `discardedVariables()` 里：
`x/x` 化成 `1`，但 `x ≠ 0` 这条约束不能丢。`notingDiscarded(...)` 用来合并这些集合
—— 乘除法会把右操作数约掉的变量带过来。

## 接口

| 分类 | 成员 |
| --- | --- |
| 查询 | `numerator()`、`denominator()`、`discardedVariables()`、`variables()`、`isZero()`、`isOne()`、`isPolynomial()` |
| 算术 | `+` / `-` / 一元 `-`（返回 `MultiRationalFunction`）、`*` / `/`（返回 `Result`）、`+=` / `-=` |
| 判等 | `operator==`：交叉相乘 `P₁Q₂ == P₂Q₁`（零单独短路） |
| 求导 | `derivative(Variable)` → `Result<MultiRationalFunction>`；商法则 `(P′Q − PQ′)/Q²` |
| 求值 | `evaluate(Scope)` → `Result<Fraction>`；有理点，分母为零 → `ZeroDenominator` |
| 输出 | `str()`（终端）、`latex()`（`\frac{...}{...}`） |

`*` 的两个多项式乘法可能失败（溢出 → `NumericOverflow`）；`/` 除以零多项式 →
`ZeroDenominator`，并且把除数分子里出现过的变量也记入 `discardedVariables`。

`isPolynomial()` 表示**分母不含变量**（例如 `1/2` 的分母是常数 2）—— 这不等价于
「分母为 1」。渲染是否省略分式线看的是分母是否**恰为 1**；像 `make(x + y, 2)`
这种分母是非 1 常数的式子仍会输出 `\frac{x + y}{2}`。

## 求导

`derivative(variable)` 对变量求（偏）导，系数视为常数：

    P/Q  →  (P′Q − P Q′) / Q²

- 分子、分母都用 `Polynomial::derivative` 求偏导；结果走 `make`（只约公共单项式、
  分母符号归一，不做完整 GCD）
- 原式的 `discardedVariables()` 全部保留——原式没定义的点，导函数同样没定义；
  求导结果的 `make` 若新约掉变量也会并入（所以 `discardedVariables()` 只增不减）
- 分子为零、或分子分母都不含 `variable` 时直接返回零（分母为 1），仍保留原有的
  `discardedVariables()`
- 多项式乘法 / 求导溢出（`NumericOverflow`）等错误原样向上返回
- `isPolynomial()` 与渲染规则不变：分母是常数仍保留分式线（如 `\frac{6x^2}{4}`）

```cpp
frac("x", "y").derivative(Variable("x")).unwrap();   // == 1/y
frac("x", "y").derivative(Variable("y")).unwrap();   // == -x/y^2
frac("x^2*y", "x*y^2")                                 // 化简成 x/y，discarded = {x, y}
    .derivative(Variable("x")).unwrap();               // == 1/y，discarded 仍为 {x, y}
```

## 求值只收有理点

`evaluate` 走 `Polynomial::evaluate(Scope)`，所以点上的赋值必须是有理数。
要在代数点上求值（例如 `x = √2`）得另走 `Polynomial<RealAlgebraicNumber>` 那一派 ——
与塔现在的限制同源；本类不静默转浮点。

## 已知限制

- 不做多元 GCD / 因式分解：`(x²−y²)/(x−y)` 不会自动化成 `x + y`；判等仍正确（交叉相乘）
- 系数域是 ℚ：`√2·x/y` 属于 `AlgebraicRationalFunction` 的领域，不在本类

## 相关

- 一元分式：[rational_function.md](rational_function.md)
- 定义域与判空：[domain_multi.md](domain_multi.md)
- 多元函数：[function_multi.md](function_multi.md)
- 多项式与带余除法：[algebraic_expression.md](algebraic_expression.md)
