# maths.algebra:rule — 函数规则 FunctionRule

对应 `src/algebra/rule.cppm`。一元函数的「规则」有两种形态：

1. **`RadicalExtension`** —— 代数函数域里的元素：`√x`、`√(x²+1)`、`√x + √(x+1)`
2. **`TowerExtension`** —— 一条塔：`√(1+√x)` 这种根号里再套根号

`FunctionRule` 把两者统一包装起来，供 [function.md](function.md) 的 `RealFunction`
与 [piecewise.md](piecewise.md) 的分支使用。

## 为什么不是 variant 直接换

调用方（`RealFunction`、`PiecewiseFunction`、app）已经习惯 `RadicalExtension` 的
方法名（`variables` / `isRadicalFree` / `toRationalFunction` / `evaluate` /
`substitute` / 四则 / `latex`）。`FunctionRule` **沿用同一套方法名**，内部用两个
`optional` 字段（`radical_` 与 `tower_`）二选一，换字段类型时调用点几乎不用改；
`holdsTower()` 查询是哪一种。

## 构造

| 工厂 | 结果 |
| --- | --- |
| `FunctionRule::rational(RationalFunction)` | 有理函数规则（零生成元的根式扩张） |
| `FunctionRule::radicalOf(RadicalExtension)` | 根式扩张规则 |
| `FunctionRule::towerOf(TowerExtension)` | 塔规则 |
| `explicit FunctionRule(RadicalExtension)` / `(TowerExtension)` | 同上，但构造刻意 explicit |

构造刻意 **explicit**：隐式转换叠加重载会让 `make(有理函数, 定义域)` 这类调用
在「RationalFunction 版」与「RadicalExtension 版」之间含糊，也拼不出
`RationalFunction → RadicalExtension → FunctionRule` 的两次转换。要用就调工厂。

## 观察与求值

| 成员 | 说明 |
| --- | --- |
| `holdsTower()` / `asRadical()` / `asTower()` | 当前载荷哪一种 |
| `variables()` | 变量集合（**按值返回** —— 转发 getter 返回引用会悬垂） |
| `isZero()` | 是不是零规则 |
| `isRadicalFree()` | 无根号；塔恒为 false |
| `toRationalFunction()` | 降回有理函数；塔没有单一有理函数 → `NestedRadical` |
| `domain()` | `Result<RealSet>`；把载荷交给 `domainOf` 算定义域 |
| `evaluate(AlgebraicScope)` | `Result<RealAlgebraicNumber>` |
| `substitute(Scope)` | 代入；根式走 `RadicalExtension::substitute`，塔 → `NestedRadical` |
| `str()` / `latex()` | 委托给当前载荷 |
| `operator==` | 同种载荷才比内容；根式 vs 塔恒不等 |

`evaluate` 收的是 `AlgebraicScope`（`ScopeOf<RealAlgebraicNumber>`）：
根式直接算；塔会先把作用域里的值**落回有理数**（`toFraction`），
所以塔规则只接受有理取值点（非有理点 → `NotARational` 一类错误）。

## 算术：塔是更大的代数

所有关系都在第 0 层的塔正好就是多生成元的 `RadicalExtension`，所以：

| 组合 | 走法 |
| --- | --- |
| radical ⊗ radical | 原 `RadicalExtension` 路径，一行代码不变（绝大多数输入） |
| radical ⊗ tower | 把 radical 用 `TowerExtension::liftedWith` 挂到塔顶再算 |
| tower ⊗ tower | 塔自己的算术；**两条塔必须相同**（`sameTower`），否则 `InvalidExpression` |

`+` / `-` / `*` / `/` 返回 `Result<FunctionRule>`；一元 `-` 直接返回
`FunctionRule`。两边都是塔但不是同一条时拒绝，不拿左边的塔当公用地悄悄丢掉右边的关系。

```cpp
const RationalFunction rational = parseExpression("x").unwrap();
const RadicalExtension root =
    RadicalExtension::make(parseExpression("x^2+1").unwrap()).unwrap();

FunctionRule mixed = (FunctionRule::rational(rational) +
                      FunctionRule::radicalOf(root)).unwrap();
mixed.latex();                       // x + \sqrt{x^2 + 1}

const TowerExtension tower = parseTowerExpression("\\sqrt{1+\\sqrt{x}}").unwrap();
FunctionRule nested = FunctionRule::towerOf(tower);
nested.holdsTower();                 // true
nested.isRadicalFree();              // false
nested.toRationalFunction().isErr(); // true（塔降不成有理函数）
```

## 与其它模块的分工

- `RealFunction` = `FunctionRule` + 变量推断 + `RealSet` 定义域 + 四则 / 复合 / 像集
- `PiecewiseFunction` 的分支也是 `RealFunction`，共用同一个规则类型
- 解析器 `parseTowerExpression` 产出一条塔，再由 `FunctionRule::towerOf` 包起来

## 已知限制

- 塔规则不支持 `substitute`、`toRationalFunction`（明确报错，不静默降级）
- 塔规则的 `evaluate` 只接受有理点；代数点要先把值化成有理数
- `variables()` 按值返回（看过热悬垂引用坑后定的），拷贝集合的开销可忽略

## 相关

- 根式扩张：[radical.md](radical.md)
- 一元套嵌根号：[tower.md](tower.md)
- 一元函数：[function.md](function.md)
- 分段函数：[piecewise.md](piecewise.md)
