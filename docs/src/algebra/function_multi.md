# maths.algebra:function_multi — 多元函数

对应 `src/algebra/function_multi.cppm`。一元版本是 [function.md](function.md)
（`RealFunction`）。`MultiFunction` = **规则 + 定义域**，只是把三处换掉：

| | 一元 `RealFunction` | 多元 `MultiFunction` |
| --- | --- | --- |
| 变量 | `Variable` | `std::set<Variable>` |
| 定义域 | `RealSet` | `ConstraintSystem` |
| 求值 | `at(Fraction)` | `at(Scope)`（接一个点） |
| 规则 | `FunctionRule`（根式 or 塔） | `MultiRationalFunction`（本版只到有理函数） |

**规则只到 `MultiRationalFunction`** —— 多元的根式扩张与塔还没接到函数层；
现在能表达的是 `x/y`、`(x+y)/(x−y)`、`1/(x²+y²)` 这类。

语义与一元一致：定义域**取交**而不是覆盖 —— 规则算不出来的点永远不属于函数。

## 构造与观察

| 成员 | 说明 |
| --- | --- |
| `make(rule)` | 天然定义域由 `domainOf(rule)` 推出（分母 ≠ 0 + 约掉变量 ≠ 0） |
| `make(rule, domain)` | 显式定义域与天然定义域**取交** |
| `rule()` / `domain()` | 规则与定义域（`MultiRationalFunction` / `ConstraintSystem`） |
| `variables()` | 规则里出现的变量（按值返回） |
| `isZero()` / `isConstant()` / `isTotal()` | 零函数 / 无变量 / 定义域平凡（处处有定义） |

`MultiFunction()` 是零函数（规则 0、定义域整空间）。

## 求值

```cpp
MultiFunction f = MultiFunction::make(frac("x+y", "y-x")).unwrap();

Scope point;
point.assign(Variable("x"), Fraction(3, 1)).unwrap();
point.assign(Variable("y"), Fraction(4, 1)).unwrap();

f.at(point).unwrap();          // 7
f.at(Scope()).isErr();         // 缺变量 / 不在定义域
```

`at(point)` 先问 `domain_.admits(point)`：不在定义域内报 `OutsideDomain` ——
那是「函数在那里没定义」，不是算错，与一元同一个错误码；在定义域内再交给
`rule_.evaluate(point)`。

`atAll(points)` 批量求值，返回 `std::vector<Fraction>`：**任一点出错就返回空
vector**（全有或全无，不给「一半成功」的结果；也不带错误原因，要原因请逐点调 `at`）。

## 收窄与四则

| 操作 | 返回 | 说明 |
| --- | --- | --- |
| `restrict(subset)` | `Result<MultiFunction>` | 定义域 `andWith` 子集（合取） |
| `+` / `-` / `*` / `/` | `Result<MultiFunction>` | 规则合并；定义域取交，再与合并规则的天然定义域取交 |
| `negate()` | `MultiFunction` | 规则取负，定义域不变 |
| `scaledBy(Fraction)` | `Result<MultiFunction>` | 乘以有理常数（等价于 `* 常函数`） |

四则把两侧定义域取交是**关键**：`x/y · x/x` 乘积规则能化简，但
`x ≠ 0` 与 `y ≠ 0` 两条约束都得留着：

```cpp
const MultiFunction product = (function("x", "y") * function("x", "x")).unwrap();
product.domain().atoms().size();                    // 2：y ≠ 0 ∧ x ≠ 0
product.at(point("x=0,y=1")).isErr();               // OutsideDomain
product.at(point("x=2,y=4")).unwrap();              // 1/2
```

除数为零函数时报 `ZeroDenominator`。

## 求导

```cpp
Result<MultiFunction> derivative(const Variable &variable) const;
```

- 规则交给 `MultiRationalFunction::derivative` 求偏导
- 定义域与原定义域**取交**：原有限制不丢，导数规则的天然定义域（含求导新约掉的
  变量约束）也并入；例如 `x/y` 对 `x` 求导后 `y ≠ 0` 仍在，`x/x` 化简出的
  `x ≠ 0` 在导数里也不会消失
- `at(point)` / `atAll(points)` 语义不变：导数定义域外的点仍报 `OutsideDomain`
- 规则求导的错误（如 `NumericOverflow`）原样返回

```cpp
const MultiFunction f = function("x", "y");
const MultiFunction dx = f.derivative(Variable("x")).unwrap();
dx.rule();                                  // 1/y
dx.domain().atoms();                        // y ≠ 0
dx.at(point("x=3,y=4")).unwrap();           // 1/4
dx.at(point("x=3,y=0")).isErr();            // OutsideDomain
```

## 渲染

`str()` / `latex()` 输出规则；定义域不平凡时在后面缀上 ` , ` / ` ,\quad ` 与
定义域本身：

    x + y                                ← 处处有定义
    (x^2)/(y) , y != 0                   ← 带定义域（终端）
    \frac{x^2}{y},\quad y \ne 0     ← 带定义域（LaTeX）

## 已知限制

- 规则只到多元有理函数：多元根式扩张 / 多元塔还没有接进 `MultiFunction`
- `at` 只收有理点，结果也是 `Fraction`；没有代数点的求值接口
- `atAll` 遇错返回空 vector，不报告是哪一点、什么原因
- 定义域判空受 `domain_multi` 的能力限制（非线性约束可能 `DomainNotDecidable`）

## 相关

- 多元有理函数：[rational_multi.md](rational_multi.md)
- 定义域与判空：[domain_multi.md](domain_multi.md)
- 一元函数与 `FunctionRule`：[function.md](function.md)、[rule.md](rule.md)
- 多元分段（分支用 `MultiFunction` 的规则与区域）：[piecewise_multi.md](piecewise_multi.md)
