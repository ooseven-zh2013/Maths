# 文档索引

`docs/` 的目录结构镜像源码：`src/` 下的每个模块接口单元对应一篇同名文档，
分类子目录（`core` / `numeric` / `algebra` / `parser`）两边一一对应；`apps/` 下的每个程序对应一篇。

## src（库模块）

### core — 与数学无关的基础设施

| 文档 | 对应模块文件 | 内容 |
| --- | --- | --- |
| [maths_error.md](src/core/maths_error.md) | `src/core/maths_error.cppm` | 统一错误码 `MathsError`、两条传递路径、`MathsException` |
| [result.md](src/core/result.md) | `src/core/result.cppm` | `Result<T>` 的取法、运算短路传播、`Result<void>` 特化 |

### numeric — 精确数值

| 文档 | 对应模块文件 | 内容 |
| --- | --- | --- |
| [numbers.md](src/numeric/numbers.md) | `src/numeric/numbers.cppm` | `Integer`、`Fraction` 的精确数值运算 |
| [algebraic_number.md](src/numeric/algebraic_number.md) | `src/numeric/algebraic_number.cppm` | 实代数数 `RealAlgebraicNumber`（最小多项式 + 隔离区间）、根式解析与渲染 |
| [real_set.md](src/numeric/real_set.md) | `src/numeric/real_set.cppm` | 一维实点集 `RealSet`（区间并集 + 代数端点）、精确解不等式、多项式的全部实根 |
| [random.md](src/numeric/random.md) | `src/numeric/random.cppm` | 区间随机数 |

### algebra — 符号代数

| 文档 | 对应模块文件 | 内容 |
| --- | --- | --- |
| [algebraic_expression.md](src/algebra/algebraic_expression.md) | `src/algebra/expression.cppm` | `Variable`、`Monomial`、`Polynomial`、多项式带余除法 |
| [rational_function.md](src/algebra/rational_function.md) | `src/algebra/rational.cppm` | 分式、三层化简、定义域约束、长除法归约 |
| [rational_multi.md](src/algebra/rational_multi.md) | `src/algebra/rational_multi.cppm` | 多元有理函数 `MultiRationalFunction`：公共单项式约分、符号归一、交叉相乘判等 |
| [scope.md](src/algebra/scope.md) | `src/algebra/scope.cppm` | 变量绑定表 `Scope`、代入与求值的实现 |
| [algebraic.md](src/algebra/algebraic.md) | `src/algebra/algebraic.cppm` | 系数取实代数数的代数式（代数栈按系数参数化、`toAlgebraic` 提升）|
| [radical.md](src/algebra/radical.md) | `src/algebra/radical.cppm` | 根式扩张 `RadicalExtension`：`√x`、`√(x²+1) + √(x²+2)` 这类含变量根号 |
| [constraint.md](src/algebra/constraint.md) | `src/algebra/constraint.cppm` | 取值范围约束 `RangeConstraint`、解不等式、定义域、`Scope` 的集合约束 |
| [constraint_system.md](src/algebra/constraint_system.md) | `src/algebra/constraint_system.cppm` | 多维点集：原子约束 `AtomConstraint` 与合取 `ConstraintSystem`、成员判定、可分离情形 |
| [domain_multi.md](src/algebra/domain_multi.md) | `src/algebra/domain_multi.cppm` | 多元定义域：`ConstraintSystem` 表示、判空（可分离 / Fourier–Motzkin）、可分离取值范围 |
| [region_multi.md](src/algebra/region_multi.md) | `src/algebra/region_multi.cppm` | 多元区域 `Region`：合取支的并（DNF）、交并补、逐支判空 |
| [groebner.md](src/algebra/groebner.md) | `src/algebra/groebner.cppm` | Gröbner 基：等式组的一致性、消元 / 参数化 / 投影（Buchberger）|
| [function.md](src/algebra/function.md) | `src/algebra/function.cppm` | 一元实函数 `RealFunction`（规则 + `RealSet` 定义域）：求值、四则、复合、集合拉回、像集 |
| [function_multi.md](src/algebra/function_multi.md) | `src/algebra/function_multi.cppm` | 多元函数 `MultiFunction`：规则 + `ConstraintSystem` 定义域、点求值、四则 |
| [rule.md](src/algebra/rule.md) | `src/algebra/rule.cppm` | 函数规则 `FunctionRule`：根式扩张或塔的包装、混合算术 |
| [piecewise.md](src/algebra/piecewise.md) | `src/algebra/piecewise.cppm` | 分段函数 `PiecewiseFunction`：绝对值 `|x|`、逐点取大取小、分支归一化与四则 |
| [aggregate.md](src/algebra/aggregate.md) | `src/algebra/aggregate.cppm` | 集合 → 数：求和 / 求积 / 最值 / 平均 / 方差 / 标准差、上确界与下确界 |
| [tower.md](src/algebra/tower.md) | `src/algebra/tower.cppm` | 套嵌根号（单变量）：塔的构造、逐层条件、代入求值 |
| [tower_multi.md](src/algebra/tower_multi.md) | `src/algebra/tower_multi.cppm` | 多元套嵌根号 `MultiTowerExtension`：平表之比、加层、求值、渲染 |
| [piecewise_multi.md](src/algebra/piecewise_multi.md) | `src/algebra/piecewise_multi.cppm` | 多元分段：区域 + 规则、多元绝对值 |

### parser — 文本 → 式子

| 文档 | 对应模块文件 | 内容 |
| --- | --- | --- |
| [expression_parser.md](src/parser/expression_parser.md) | `src/parser/parser.cppm` | 表达式与代入条件的解析、相关性判定 |

### 顶层 — `Expression`

| 文档 | 对应模块文件 | 内容 |
| --- | --- | --- |
| [value.md](src/value.md) | `src/value.cppm`（模块 `maths.value`） | `Expression`：调用方看到的那一个值类型 —— 一个 `parse` 入口 + 变量/化简/代入/求值/渲染 |

### 横切

| 文档 | 对应模块文件 | 内容 |
| --- | --- | --- |
| [latex.md](src/latex.md) | — | `str()` 与 `latex()` 两套输出的对照与排版规则 |

伞模块 `src/maths.cppm` 一次引入全部模块，不单独对应一篇文档。

## apps（程序）

| 文档 | 对应程序 | 内容 |
| --- | --- | --- |
| [simplify.md](apps/simplify.md) | `apps/simplify/main.cpp` → 产物 `target/dist/simplify/` | 交互式表达式化简：语法、条件写法、结果说明 |

## examples（示例教程）

| 教程 | 对应程序 | 内容 |
| --- | --- | --- |
| [一元方程求解器.md](examples/一元方程求解器.md) | `apps/polynomial/`（gitignore，是练习不是交付物） | 面向新手：怎么用这个库做一个一元一次至四次方程求解器 —— 公式法的边界、精确根怎么拿、隔离区间怎么收紧、测试怎么写 |

## 其他

| 文档 | 对应目录 | 内容 |
| --- | --- | --- |
| [test.md](test.md) | `tests/` | 断言宏、跑测试、新增测试的注意事项 |
| [packaging.md](packaging.md) | — | `mcpp pack` 打包（产物落 `target/dist/`）与打标签发布 |

## 怎么读

- 想「这个库能干什么」→ 仓库根目录的 `README.md`
- 想「某个类型怎么用」→ 上表按模块名找
- 想「报错是什么意思」→ [maths_error.md](src/core/maths_error.md)
- 想「化简能做到哪一步」→ [rational_function.md](src/algebra/rational_function.md) 的「化简做到什么程度」
