# Lab 4 Solutions

Что сделано
-----------

- В генераторе кода `BOOLEAN` теперь отображается в LLVM `i1`.
- Кодогенератор и драйвер адаптированы под LLVM 18.
- Добавлен пример `tinylang/examples/BooleanProc.mod` для демонстрации.

Ответы на вопросы
-----------------

1. `if-then-else-end` порождает 3 базовых блока:

- `if.body`
- `else.body`
- `after.if`

2. `while-end` порождает 3 базовых блока:

- `while.cond`
- `while.body`
- `after.while`

3. SSA это форма, в которой каждое значение присваивается ровно один раз.
   `phi`-функция выбирает, из какого предшествующего базового блока пришло
   текущее значение.

4. В TinyLang `phi` используются в `CGProcedure.cpp` при чтении локальных
   переменных на границах ветвлений и циклов:

- `readLocalVariableRecursive`
- `addEmptyPhi`
- `addPhiOperands`
- `optimizePhi`

Сборка
------

```bash
cd tinylang
cmake -S . -B build -DLLVM_DIR="$(llvm-config --cmakedir)"
cmake --build build -j4
```

Как показать преподавателю
--------------------------

1. Сгенерировать LLVM IR для примера с `BOOLEAN`:

```bash
./build/tools/driver/tinylang \
  --filetype=asm --emit-llvm \
  -o /tmp/BooleanProc.ll \
  examples/BooleanProc.mod

sed -n '1,40p' /tmp/BooleanProc.ll
```

Что должно быть видно:

```llvm
define i1 @_t4Bool2Id(i1 %flag)
```

Значит `BOOLEAN` действительно понижается до `i1`.

Где смотреть реализацию
-----------------------

- Понижение `BOOLEAN -> i1`: `tinylang/lib/CodeGen/CGModule.cpp`
- Привязка target triple к LLVM 18: `tinylang/lib/CodeGen/CodeGenerator.cpp`
- Совместимость драйвера с LLVM 18: `tinylang/tools/driver/Driver.cpp`

