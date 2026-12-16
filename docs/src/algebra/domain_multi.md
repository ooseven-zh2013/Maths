# maths.algebra:domain_multi — 多元定义域与判空

对应 `src/algebra/domain_multi.cppm`。依赖 `:constraint_system`、`:rational_multi`。

一元定义域是 `RealSet`（ℝ 上的区间并 + 有限点集）。多元没有那个表示 ——
`{x ≥ 0 ∧ y ≥ 0}` 这样的半代数区域装不进区间模型。本模块**直接用 `ConstraintSystem`**：
「若干 `Polynomial + Relation` 的合取」正好就是多元定义域的形状：

    P / Q 的定义域    = {Q ≠ 0} ∧ {化简时约掉的变量 ≠ 0}

代价是区域本身**不是对象**：拿到的是一个约束式，不是展开好的点集。
要问「这个区域空不空」「每个变量各自能取哪些值」得另外调这里的函数。

## 接口

| 函数 | 作用 |
| --- | --- |
| `domainOf(MultiRationalFunction)` | 构造定义域约束 `{Q ≠ 0} ∧ {discardedVariables ≠ 0}` |
| `whereNonNegativeOverMulti(Polynomial)` | 构造 `{P ≥ 0}` 约束（`P` 恒为零时返回空约束） |
| `isEmpty(ConstraintSystem)` | 判空，三条路按代价从低到高（见下） |
| `separableRanges(ConstraintSystem)` | 可分离时给出每个变量的精确 `RealSet`；不可分离报 `DomainNotDecidable` |

### domainOf

`domainOf(frac("x", "y"))` 得到一条 `y ≠ 0`；分母是常数（不含变量）时约束为空。

**约掉的变量必须有**：`x/x` 化简成 `1`，但 `x ≠ 0` 这条约束跟着化简一起消失了。
少了它，函数会在 `x = 0` 处静默给出 `1` —— 这是本库最不能接受的一类错误。
一元那边靠 `discardedConstraints` 记着，多元这边是 `discardedVariables()`。

定义域与别的条件取交就是 `ConstraintSystem::andWith`：

```cpp
const ConstraintSystem domain = domainOf(frac("x", "y")).unwrap();   // y ≠ 0
const ConstraintSystem narrowed =
    domain.andWith(ConstraintSystem({AtomConstraint(poly("x"), Relation::GreaterEqual)})).unwrap();
// y ≠ 0 ∧ x ≥ 0，两条原子
```

### whereNonNegativeOverMulti

`P` 为零多项式 → 空约束（恒 ≥ 0）；否则返回单原子 `P ≥ 0`。
它只**构造约束**，不做符号判定。

### isEmpty：三条路

| 路 | 条件 | 结果 |
| --- | --- | --- |
| 1 | **逐变量可分离**（每个原子只含一个变量） | 任一变量允许集为空 → 空；全非空 → 非空。精确 |
| 2 | **全线性** | Fourier–Motzkin（`projectLinear`）逐个消元到只剩常数约束，逐条判。精确 |
| 3 | 其余（真·非线性、跨变量） | `DomainNotDecidable` —— **不猜** |

```cpp
// x ≥ 0 与 −1 − x ≥ 0 同时 → 空
isEmpty(system({{"x", Relation::GreaterEqual}, {"-1-x", Relation::GreaterEqual}})).unwrap(); // true

// x + y ≥ 0 与 −x − 1 ≥ 0 → 非空（走到 Fourier–Motzkin）
isEmpty(system({{"x+y", Relation::GreaterEqual}, {"-x-1", Relation::GreaterEqual}})).unwrap(); // false

// x − y² ≤ 0：非线性跨变量 → 判不了
isEmpty(system({{"x-y^2", Relation::LessEqual}}));   // Err(DomainNotDecidable)
```

### separableRanges

只走第 1 条路。可分离时给出 `std::map<Variable, RealSet>`（每个变量的精确取值范围）；
跨变量原子直接报 `DomainNotDecidable`。

## 已知限制

- 判空与逐变量范围只覆盖**可分离**与**全线性**；非线性 / 跨变量的约束只能报
  `DomainNotDecidable`（对应的研究级算法是 CAD，本库不做）
- 不展开成区域、不做量词消去；要做「区域的并 / 交 / 补」用
  [region_multi.md](region_multi.md)（DNF，逐支借这里的 `isEmpty` 判空）
- `domainOf` 收的是 `MultiRationalFunction`；一元有理函数的定义域在
  [constraint.md](constraint.md)

## 相关

- 约束系统与成员判定：[constraint_system.md](constraint_system.md)
- 一维点集：[real_set.md](../numeric/real_set.md)
- 多元区域：[region_multi.md](region_multi.md)
- 多元有理函数：[rational_multi.md](rational_multi.md)
