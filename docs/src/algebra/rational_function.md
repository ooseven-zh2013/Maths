# maths.algebra:rational — 分式

对应 `src/algebra/rational.cppm`。

有理函数 `RationalFunction`：两个多项式之比 P/Q，Q 恒不为零多项式。

类型关系上它是最宽的一层：`Integer` ⊂ `Fraction` ⊂ `Polynomial` ⊂ `RationalFunction`。
`Scope` 的值也统一用它存储。

## 接口

| 分类 | 成员 |
| --- | --- |
| 构造 | 默认（0/1）、由 `Polynomial` / `Monomial` / `Fraction` **隐式提升**（分母为 1） |
| 完整构造 | `static make(Polynomial, Polynomial) -> Result<RationalFunction>` |
| 访问 | `getNumerator()`、`getDenominator()`、`containsVariable()`、`variables()`、`isZero()` |
| 约束 | `discardedConstraints() -> const std::set<Variable> &` |
| 化简 | `simplify()`（幂等） |
| 运算 | `+ - *`（返回 `RationalFunction`）、`/`（返回 `Result`）、一元 `-`、`+= -= *=` |
| 判等 | `operator==` —— **交叉相乘**，不依赖化简 |
| 求导 | `derivative(variable) -> Result<RationalFunction>` |
| 代入 | `substitute(scope) -> Result<RationalFunction>`、`evaluate(scope) -> Result<Fraction>` |
| 归约 | `toPolynomial() -> Result<Polynomial>`、`tryReduce() -> std::optional<ReducedForm>` |
| 输出 | `str()`、`latex()` |

`make` 在分母为零多项式时返回 `ZeroDenominator`。

只提供 `Fraction` 的常量构造，**没有 `Integer` 版本** —— 否则 `RationalFunction(5)` 会有歧义
（`int`→`Fraction` 与 `int`→`Integer` 都是一次用户定义转换）。需要时显式写
`RationalFunction(Fraction::fromInteger(value))`。

```cpp
Result<RationalFunction> r = RationalFunction::make(numerator, denominator);

r.unwrap().getNumerator();             // 分子
r.unwrap().getDenominator();           // 分母
r.unwrap().discardedConstraints();     // 化简中被丢掉的「变量非零」约束
```

## 化简做到什么程度

| 层级 | 内容 | 是否产生约束 |
| --- | --- | --- |
| L1 | **数值内容约分** —— 分子分母所有系数的 gcd，按有理数算。`6x^2y / 4xy^2 → 3x^2y / 2xy^2` | 否 —— 常数非零恒成立 |
| L2 | **单项式公因子约分** —— 变量指数逐项取 min 后同除。`→ 3x / 2y` | **是** —— 每约一个变量记一条 |
| L3 | **分母符号归一** —— 分母首项系数取正，消除 `1/(-x-1)` 与 `-1/(x+1)` 两种写法 | 否 |

`simplify()` **幂等**：已化简的分式再次调用不产生变化，也不重复记录约束。
`+ - * /` 内部都会调用它，约束跨运算传播。

L3 取首项必须用 `leadingMonomial`（字典序），**不能用 `getTerms().begin()`** ——
存储序下常数项的键最小，会把常数项的符号当成首项符号，
`(x^2 - 1)/(x - 1)` 会被整体取反成 `(-x^2 + 1)/(-x + 1)`。

### 明确不做

| 不做 | 原因 |
| --- | --- |
| 多项式因式分解 | 多元复杂、系数爆炸 |
| `simplify()` 里的多项式 GCD | 保持 `simplify()` 的幂等语义与 `discardedConstraints` 设计；一般公因式改由派生视图 `tryReduce()` 处理 |
| 多元多项式 GCD | 多元环不是欧几里得环；`groebner.cppm` 的 `polynomialGcd` 依赖 Buchberger + 启发式补生成元，有已知限制，不复用 |

**`simplify()` 不做因式分解，所以 `(x^2-1)/(x-1)` 靠 L1/L2 约不掉。** 分子 `x^2 - 1` 的公共变量因子为空
（常数项不含 x），分母也是，L2 无从下手。

需要更简的等价形式时显式调用 `tryReduce()`：一元（变量数 ≤1）会用 Euclidean 辗转相除
求出并约掉公因式，同时把「被约掉的多项式因子 ≠ 0」作为 `cancelled` 返回（见下文约分一节）。

## 约分的代价：定义域

L2 会改变定义域：约掉变量 `x` 等价于默认 `x ≠ 0`，也就是丢掉了「原式在 `x = 0` 处无定义」。

```cpp
RationalFunction r = ...;      // (x^2 + x) / (x^2 - x)
r.simplify();                  // (x + 1) / (x - 1)
r.discardedConstraints();      // {x}  —— 结果仅在 x ≠ 0 时与原式等价
```

`discardedConstraints()` 的语义是：**以上化简在这些变量非零的前提下成立**。
关心定义域就检查它；忽略则相当于接受「化简后定义域更宽」。

L1 和 L3 不产生任何约束。

## 相等判断不依赖化简

`operator==` 内部用**交叉相乘**：`a/b == c/d ⟺ a·d == c·b`。

即使两个分式写法不同、靠 L1/L2 约不到一起，判等依然正确 ——
这正是判等不依赖 GCD 的原因：即使多元分式没有约成最简形式，语义仍然可靠。

## 求导

```cpp
Result<RationalFunction> derivative(const Variable &variable) const;
```

对 `variable` 求（偏）导，系数视为常数，按商法则计算：`P/Q → (P′Q − PQ′)/Q²`。

- 分子、分母分别调用 `Polynomial::derivative(variable)`，支持多元偏导
- 结果通过 `RationalFunction::make` 构造，因此照常走 L1/L2/L3 化简
- 原式的 `discardedConstraints` 会原样带到结果上；`make` 化简中新产生的约束也照常记录
  —— 原式没定义的点，导函数同样没定义
- 分子为零、或分子分母都不含 `variable` 时，直接返回零分式（同样保留 `discardedConstraints`）
- 中间求导或多项式相乘失败时（如 `NumericOverflow`、`ExponentOverflow`）原样返回错误码

模板类 `RationalFunctionOf<Coefficient>` 提供该方法，所以 `AlgebraicRationalFunction`
（系数为 `RealAlgebraicNumber`）同样可用。

```cpp
const Result<RationalFunction> d = r.derivative(Variable("x"));
```

| 原式 | 对 x 求导 | 说明 |
| --- | --- | --- |
| `x^3 + 2x^2 - 5x + 7` | `3x^2 + 4x - 5` | 多项式逐项求导 |
| `1/x` | `-\frac{1}{x^2}` | 商法则 |
| `(x^2 + 1)/x` | `\frac{x^2 - 1}{x^2}` | 分子、分母都含 x |
| `x/(x + 1)` | `\frac{1}{x^2 + 2x + 1}` | 商法则；不做因式分解，分母展开 |
| `x^2 y` | 对 x：`2xy`；对 y：`x^2` | 多元偏导 |
| `x^2/x`（化简为 `x`，约束 `x ≠ 0`） | `1`，且仍带约束 `x ≠ 0` | 定义域约束随导数保留 |

## 化为多项式（长除法）

```cpp
Result<Polynomial> toPolynomial() const;
```

当且仅当**分母整除分子**时成功，返回商；否则 `NotAPolynomial`。

```cpp
// (x^2 - 1) / (x - 1)  →  x + 1
// 1 / x                →  Err(分式无法化简为多项式)
```

内部是多项式带余除法（见 [algebraic_expression.md](algebraic_expression.md#多项式带余除法)），
按**字典序**确定首项。

### 这与「不做因式分解」不矛盾

长除法不需要通用的因式分解算法：

- 因式分解是「给你 `x^2-1`，找出它等于 `(x-1)(x+1)`」—— 得自己找出因子
- 长除法是「**已知**分母 `x-1`，判断它是否整除 `x^2-1`」—— 因子是现成的，只需做一次带余除法

判断整除比找因子容易得多，风险也可控（余式非零就直接失败）。
换成 `(x^2-1)/(x-2)` 余式非零，`toPolynomial()` 立刻失败 —— 那才是因式分解真正会派上用场的地方。

### 定义域

这种归约会丢掉「原式在分母零点处无定义」这一信息：
`(a^2-1)/(a+1)` 化为 `a-1` 的前提是 `a ≠ -1`，归约后的式子在那里**有定义**，原式没有。

分母零点一般求不出（= 解方程），所以不像 L2 那样能给出精确的 `discardedConstraints`。
务实做法是调用方自行补上「原式要求 ⟨分母⟩ ≠ 0」——
`apps/simplify` 就是这么做的（分母是常数时不补，因为常数恒非零）。

## 约分：`tryReduce()`

```cpp
struct ReducedForm {
  RationalFunction value; // 更简单的等价形式
  Polynomial cancelled;   // 被约掉的因子；等价性要求 cancelled ≠ 0
};
std::optional<ReducedForm> tryReduce() const;
```

`tryReduce()` 是 **const 派生视图**，不改动原式，也不动原式的 `discardedConstraints`。
它按以下顺序尝试，成功即返回；没有可约内容时返回 `std::nullopt`：

1. **分母整除分子**：`P ÷ Q` 余式为 0 ⇒ `P/Q = 商`，`cancelled = Q`。
2. **分子整除分母**：`Q ÷ P` 余式为 0 ⇒ `P/Q = 1/商`，`cancelled = P`。
3. **一元多项式 GCD**：变量数 ≤1 且前两方向都不整除时，用 Euclidean 辗转相除求首一
   `g = gcd(P, Q)`；`g` 非常数时返回 `P/g` 与 `Q/g` 之比，`cancelled = g`。

```cpp
// (x^2 - 1)/(x - 1)
//   value = x + 1, cancelled = x - 1

// (x^3 - 1)/(x^2 - 1)
//   value = (x^2 + x + 1)/(x + 1), cancelled = x - 1

// (x^2 - 16)/(x^4 - 16x^2)
//   value = 1/x^2, cancelled = x^2 - 16
```

### `cancelled` 与定义域

`cancelled` 一定取**首一形式**（首项系数为 1），例如公共因子 `2x + 2` 会报成 `x + 1`；
二者非零条件等价。调用方要还原原式定义域，需同时补上：

- `cancelled ≠ 0`（被约掉的多项式因子非零）；
- 化简时 L2 丢掉的变量非零条件 `discardedConstraints()`（如有）。

`cancelled` 不塞进 `discardedConstraints()`：后者的类型是 `std::set<Variable>`，只能表达
「某个变量 ≠ 0」，表达不了一般多项式因子；只有系数非零的常数因子无需补条件。
`apps/simplify` 把两者合并成「原式要求 `cancelled ≠ 0`（且已丢变量 ≠ 0）」。

### 边界与限制

- **分母为常数**：结果本来就是多项式，返回 `nullopt`，不重复抄写原式。
- **分子为零或为常数**：返回 `nullopt`（除非方向一已能整除）。
- **互素或只有一个常数公因子**：返回 `nullopt`。
- **多元分式（变量数 >1）**：只保留前两个方向的长除行为，不做 GCD 约分，
  避免在多元环上误约；例如 `(x-y)(x+2y) / ((x-y)(x+3y))` 保持原式不报。
- 零分母无法通过 `make` 构造（返回 `ZeroDenominator`）。

## 代入与求值

```cpp
Scope scope;
scope.assign(Variable("x"), Integer(2));

Result<RationalFunction> reduced = r.substitute(scope);   // 代入后仍是分式
Result<Fraction> value = r.evaluate(scope);               // 完全求值
```

- `substitute` **迭代到不动点**，处理链式绑定，详见 [scope.md](scope.md#迭代到不动点)
- 代入后分母可能退化成零多项式（`1/(x-1)` 代入 `x = 1`）→ `ZeroDenominator`。
  **那不是程序错误，而是原式的极点**
- `evaluate` 要求代入后分子分母都化为常数，否则 `UndefinedVariable`
- 代入**不改变**此前化简已丢掉的约束，`discarded` 照旧保留

## 输出

`str()` 面向终端阅读，`latex()` 面向排版，两者并存：

| 情形 | `str()` | `latex()` |
| --- | --- | --- |
| 一般分式 | `(x + 1) / (x - 1)` | `\frac{x + 1}{x - 1}` |
| 常数分式 | `5/6` | `\frac{5}{6}` |
| 分母为 1 | `x` | `x`（不写成 `\frac{x}{1}`） |

格式细节见 [latex.md](../latex.md)。

`str()` 判断「分母为 1」时**必须同时要求 `isConstant()`** ——
只检查系数等于 1 的话，分母是 `x` 这种系数为 1 的单项式会被误判成 1，整个分式被输出成多项式。
