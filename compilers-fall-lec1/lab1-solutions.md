# Lab 1 Solutions

Используемый toolchain в WSL:

- `clang/llvm 18.1.3`
- `cmake 4.2.3`

Что сделано
-----------

- Собран пример `07-calc`.
- В `07-calc/src/Sema.cpp` добавлена семантическая проверка деления на ноль
  для константных выражений.
- Подготовлена схема AST для выражения `with x: 1 - 2 * x`.

Сборка
------

```bash
cd 07-calc
cmake -S . -B build -DLLVM_DIR="$(llvm-config --cmakedir)"
cmake --build build -j4
```

Как показать преподавателю
--------------------------

1. Сгенерировать LLVM IR для выражения:

```bash
./build/src/calc "with x, y: x + y / 2" > /tmp/calc.ll
sed -n '1,20p' /tmp/calc.ll
```

Что должно быть видно: вызовы `@calc_read` для `x` и `y`, затем `sdiv` и `add`.

2. Показать новую семантическую проверку:

```bash
./build/src/calc "with x: x / 0"
```

Ожидаемая диагностика:

```text
Division by zero in constant expression
Semantic errors occured
```

3. Показать AST-схему для `with x: 1 - 2 * x`:

```text
WithDecl(x)
└── BinaryOp(-)
    ├── Number(1)
    └── BinaryOp(*)
        ├── Number(2)
        └── Ident(x)
```

Где смотреть реализацию
-----------------------

- Семантическая проверка деления на ноль: `07-calc/src/Sema.cpp`
- Основная сборка калькулятора: `07-calc/CMakeLists.txt`

