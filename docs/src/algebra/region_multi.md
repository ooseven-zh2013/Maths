# maths.algebra:region_multi — 多元区域（DNF）

对应 `src/algebra/region_multi.cppm`。依赖 `:constraint_system`、`:domain_multi`。

多元的半代数集在本库里用**析取范式（DNF）**表示：

    区域   = 若干「合取支」的并
    合取支 = ConstraintSystem（若干 多项式 + 关系 的合取）

`branches_` 为空 vector 表示**整空间**（没有约束 = 什么都满足）。

## 为什么是 DNF

一元的 `RealSet` 是「一维区间的组合」，多维不成立：`{x ≥ 0}`、`{x ≥ 0 ∧ y ≥ 0}`、
`{x² + y² ≤ 1}` 都不是区间的笛卡尔积能直接表达的。DNF 的交并补都是机械的
（分配律 / 德摩根），而 CAD 那条路能给出更紧凑的区域但代价是研究级算法。
本库选 DNF + 逐支判空。

## 构造与查询

| 写法 | 含义 |
| --- | --- |
| `Region()` / `Region::wholeSpace()` | 整空间 |
| `Region::fromSystem(system)` | 单支区域 |
| `Region(std::vector<ConstraintSystem>)` | 直接给若干支 |
| `branches()` | 合取支列表 |
| `variables()` | 各支变量的并集（app 靠它知道该问哪些取值） |
| `isWholeSpace()` | 分支列表为空 |
| `isTrivial()` | 整空间，或有一支的约束为空 |

## 集合运算

| 运算 | 做法 | 说明 |
| --- | --- | --- |
| `intersect(rhs)` | 分配律展开 | 交两个各 n / m 支的区域 → 最多 n·m 支 |
| `unite(rhs)` | 直接拼接分支 | 整空间吸收一切；不合并重复支 |
| `complement()` | 两层德摩根 | 支内合取取反成析取，再与各支的补互交 |

补的细节：`¬(A₁ ∧ … ∧ Aₖ) = ¬A₁ ∨ … ∨ ¬Aₖ`（支内），
`¬(A₁ ∨ … ∨ Aₖ) = ¬A₁ ∧ … ∧ ¬Aₖ`（支间）；`¬(P ≥ 0) = P < 0` 那一类由
`opposite` 给出。**整空间的补是空集** —— DNF 不表示空支，所以直接报
`InvalidRange`；某支约束为空（即整空间支）时补也会报同一个码。

```cpp
// ¬(x ≥ 0 ∧ y ≥ 0) = (x < 0) ∨ (y < 0)
const Region quadrant = Region::fromSystem(branch({{"x", Relation::GreaterEqual},
                                                  {"y", Relation::GreaterEqual}})).unwrap();
const Region outside = quadrant.complement().unwrap();
outside.branches().size();            // 2
outside.admits(point(-1, 1)).unwrap(); // true
outside.complement().unwrap().admits(point(1, 1)).unwrap(); // true
```

## 判定与渲染

- `isEmptyRegion()`：逐支调 [domain_multi.md](domain_multi.md) 的 `isEmpty`；
  有一支非空即整体非空。某支判不了时把 `DomainNotDecidable` 原样传出
- `admits(point)`：任一支满足即可；整空间恒真
- `str()` / `latex()`：各支用 `or` / `\cup` 连接；整空间渲染成 `R^n` /
  `\mathbb{R}^{n}`

## 已知限制

- **支数会指数增长**：`n·m` 的组合没有去重、吸收、同形合并；反复交并会在几轮后失控，
  调用方要节制
- 空集不可表示（`complement` 对整空间 / 平凡支报 `InvalidRange`）；判空请用
  `isEmptyRegion()`
- `isEmptyRegion()` 的能力受 `domain_multi` 限制：非线性 / 跨变量支可能报
  `DomainNotDecidable`
- DNF 不做区域简化，两个逻辑等价但写法不同的区域 `operator==` 也不比较（没有该接口）

## 相关

- 约束系统：[constraint_system.md](constraint_system.md)
- 多元定义域与判空：[domain_multi.md](domain_multi.md)
- 多元分段（每支用 `Region` 当定义域）：[piecewise_multi.md](piecewise_multi.md)
