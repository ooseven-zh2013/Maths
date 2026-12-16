# maths.algebra:tower_multi — 多元套嵌根式（多元塔）

对应 `src/algebra/tower_multi.cppm`。与一元的 [tower.md](tower.md)
（`TowerExtension`）**同构**，只有两处不同：

| | 一元 `TowerExtension` | 多元 `MultiTowerExtension` |
| --- | --- | --- |
| 系数 | `RationalFunction` | `MultiRationalFunction` |
| 求值 | 单个有理数 | 一个 `Scope`（点） |

塔表示

    ℚ(x₁, …, xₙ)(y₁)(y₂) … (y_d)      其中  yᵢ² = fᵢ(y₁, …, y_{i−1})

典型例子：

    √(x²+y²)              →  y₁² = x²+y²
    √(1+√(x²+y²))         →  y₁² = x²+y² 、 y₂² = 1 + y₁

平表、约化、乘法表与一元逐字同构 —— 那些逻辑与变量个数无关。

## 元素是「平表之比」

第 d 层元素是分子 / 分母两个**平表**（长度 `2^d` 的 `MultiRationalFunction` 数组，
下标是生成元的掩码）：

    分子 N   掩码第 i 位 = yᵢ 的指数
    分母 D   同上

乘法把指数 `e` 拆成 `e mod 2` 与 `⌊e/2⌋` 份 `fᵢ`（从高编号往低编号约化），
所以 `(√(x²+y²))² = x²+y²`；**除法就是交叉相乘**：`(N₁/D₁) ÷ (N₂/D₂) = (N₁D₂)/(D₁N₂)`，
因此 `1/√(x²+y²)` 也有正常表示（分母含根号的分式），不必解线性系统。

## 构造

| 工厂 | 作用 |
| --- | --- |
| `make(base, relations)` | `relations[i]` 描述 `yᵢ² = …`，长度必须正好是 `2^i` |
| `fromMasks(relations, flat)` | 由已约化的分子平表直接构造（分母为 1） |
| `fromRatios(relations, numerator, denominator)` | 分子分母都是平表 |
| `rational(value)` | 深度 0（ℚ(x₁,…,xₙ) 里的元素） |
| `generatorOf(tower, index)` | 第 index 个生成元本身 |

`make` 的校验：`relations[i]` 长度不是 `2^i` → `NestedRadical`；
整条关系全零（退化层）→ `InvalidRange`。

查询接口：`depth()`、`relations()`、`coefficients()`（分子平表）、
`denominator()`（分母平表）、`isZero()`、`highestGeneratorUsed()`
（用到的最高编号生成元；全在系数里时返回 `size_t(-1)`）、`variables()`。

⚠️ `variables()` 必须**同时扫系数与 `relations`**，并且按值返回：
```cpp
const std::vector<Flat> relations{Flat{mrf("x^2+y^2")}}; // y₁² = x²+y²
MultiTowerExtension root = MultiTowerExtension::fromMasks(relations, Flat{mrf("0"), mrf("1")}).unwrap();
root.variables();   // {x, y} —— 系数里只有 1，x/y 在 relations 里
root.evaluate(point(3, 4)).unwrap() == RealAlgebraicNumber(Fraction(5, 1)); // √25 = 5
```

## 算术与加层

| 操作 | 说明 |
| --- | --- |
| `+` / `-` / `*` / 一元 `-` | 要求 `sameTower`，否则 `InvalidExpression` |
| `dividedBy(rhs)` | 交叉相乘；除零 → `DivisionByZero`；不同塔 → `InvalidExpression` |
| `derivative(variable)` | 对基变量求（偏）导；逐层链式法则 + 商法则，保持同一条塔 |
| `lifting(value)` / `liftedWith(value)` | 把 ℚ(x₁,…,xₙ) 里的有理函数放进塔（第 0 层） |
| `adjoiningElement(radicand)` | 往上接一层，被开方数是整个元素（分子分母都带） |
| `adjoining(Flat)` | 往上接一层，被开方数只给分子平表（长度须 `2^d`，否则 `NestedRadical`） |

## 求值

`evaluate(Scope point)` → `Result<RealAlgebraicNumber>`：从最里层往外逐层算
`relations[i]`（前 i−1 个生成元已经算好），负数被开方数报 `NegativeEvenRoot`，
然后 `nthRoot(2)`。最后分子 / 分母平表逐项乘生成元求值再相除；
分母为零报 `ZeroDenominator`。**只支持有理取值点**（`MultiRationalFunction::evaluate`
收有理 `Scope`）。

## 求导

`derivative(variable)` 按 `relations` 逐层做链式法则：

    yᵢ′ = fᵢ′ / (2 yᵢ)        （yᵢ² = fᵢ）

层号从低到高算，第 i 层只用到更低的生成元；系数里的 `MultiRationalFunction`
用 `MultiRationalFunction::derivative` 求偏导。拿到 `N′`、`D′` 后对元素
`N/D` 用商法则 `(N′D − N D′)/D²`（用 `dividedBy` 交叉相乘）。`relations` 保持不变。

```cpp
MultiTowerExtension root = parseMultiTowerExpression("\\sqrt{x^2+y^2}").unwrap();
MultiTowerExtension dx = root.derivative(Variable("x")).unwrap();
dx == parseMultiTowerExpression("x/\\sqrt{x^2+y^2}").unwrap();  // true（交叉相乘判等）
dx.evaluate(point(3, 4)).unwrap() == RealAlgebraicNumber(Fraction(3, 5)); // 3/5
```

- 不含 `variable` 时返回同塔零元素
- 深度 0（ℚ(x₁,…,xₙ) 里的元素）退化成 `MultiRationalFunction::derivative`
- 逐层除法产生的分母（如 `√(x²+y²)`）保留在平表分母里；在根式为零的点上求值
  报 `ZeroDenominator`
- 系数求导或塔运算的错误（如 `NumericOverflow`）原样向上传播
- 本版的定义域 / 符号判定仍受限制：导数只表示形式元素，`evaluate` 才会检查
  被开方数非负与分母非零

## 判等与渲染

- `sameTower(rhs)`：只比 `relations` 是否逐条相同
- `operator==`：先比 `relations`（逐条比，不能只比条数），再比交叉乘积
  `N₁·D₂ == N₂·D₁`
- `str()` / `latex()`：递归渲染根号 `sqrt(relations[i])`；分母是单位时省略，
  否则输出分式；负号按系数分子首项取

```cpp
MultiTowerExtension reciprocal = parseMultiTowerExpression("1/\\sqrt{x^2+y^2}").unwrap();
reciprocal.latex().find("frac") != std::string::npos;   // 分母带根号
reciprocal.evaluate(point(3, 4)).unwrap() == RealAlgebraicNumber(Fraction(1, 5));
```

解析入口是 `parseMultiTowerExpression`（在 [expression_parser.md](../parser/expression_parser.md)）；
没有 `\sqrt` 的输入不属于这一档（返回 `InvalidExpression`）。

## 已知限制

- **不做定义域与符号判定**：一元塔那套 `whereNonNegativeOverTower` / `domainOf`
  尚未移植到这里（多元的符号判定需要 CAD）
- 求值只收有理点（`Scope` 里是 `Fraction`），没有代数点重载
- 退化检测只做了长度与全零关系（`NestedRadical` / `InvalidRange`）；
  一元那边的 `RadicandIsSquare`（被开方数是完全平方）检查没有搬过来
- 不做最简根式化 / 规范化约分：`1/√x` 与 `√x/x` 作为平表之比是两种形式，
  判等仍靠交叉相乘

## 相关

- 一元塔：[tower.md](tower.md)
- 多元有理函数：[rational_multi.md](rational_multi.md)
- 多元分段（`MultiRule` 可装多元塔）：[piecewise_multi.md](piecewise_multi.md)
- 解析函数：`parseMultiTowerExpression`（[expression_parser.md](../parser/expression_parser.md)）
- 求值结果：[algebraic_number.md](../numeric/algebraic_number.md)
