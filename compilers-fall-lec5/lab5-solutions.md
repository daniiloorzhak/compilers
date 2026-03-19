# Lab 5 Solutions

Что сделано
-----------

- Проект `tinylang` собран в WSL на LLVM 18.
- Драйвер адаптирован под актуальный API `TargetMachine`.
- В `CGModule` добавлено вычисление константных выражений для длины массива,
  поэтому `ARRAY [10 + 4] OF INTEGER` теперь поддерживается.
- Добавлены примеры:
  - `tinylang/examples/Array10.mod`
  - `tinylang/examples/Cursor.mod`
  - `tinylang/examples/ArrayExpr.mod`

Где искать разбор и генерацию
-----------------------------

- `TYPE ARRAY`: `tinylang/lib/Parser/Parser.cpp`, `parseTypeDeclaration`
- `TYPE RECORD`: `tinylang/lib/Parser/Parser.cpp`, `parseTypeDeclaration`
- Генерация ARRAY/RECORD типов: `tinylang/lib/CodeGen/CGModule.cpp`, `convertType`
- Генерация обращений к элементам и полям: `tinylang/lib/CodeGen/CGProcedure.cpp`

Сборка
------

```bash
cd tinylang
cmake -S . -B build -DLLVM_DIR="$(llvm-config --cmakedir)"
cmake --build build -j4
```

Как показать преподавателю
--------------------------

У драйвера этой версии нет `-o`, поэтому удобнее запускать его прямо из
каталога `examples`.

1. Массив `ARRAY [10] OF INTEGER`:

```bash
cd tinylang/examples
../build/tools/driver/tinylang --filetype=asm --emit-llvm Array10.mod
sed -n '1,20p' Array10.ll
```

Что должно быть видно:

```llvm
@_t10ExampleMod1v = private global [10 x i64]
```

2. Запись `Cursor`:

```bash
../build/tools/driver/tinylang --filetype=asm --emit-llvm Cursor.mod
sed -n '1,20p' Cursor.ll
```

Что должно быть видно:

```llvm
%Cursor = type { i1, i64, i64 }
```

3. Массив с выражением в длине:

```bash
../build/tools/driver/tinylang --filetype=asm --emit-llvm ArrayExpr.mod
sed -n '1,20p' ArrayExpr.ll
```

Что должно быть видно:

```llvm
@_t10ExampleMod1v = private global [14 x i64]
```

4. Структура на C через Clang:

```bash
cat > /tmp/cstruct.c <<'EOF'
#include <stdint.h>
struct C {
  uint8_t visible;
  uint64_t x, y;
};
struct C c;
int main(void) { return (int)c.visible; }
EOF

clang -S -emit-llvm /tmp/cstruct.c -o /tmp/cstruct.ll
sed -n '1,20p' /tmp/cstruct.ll
```

Что должно быть видно:

```llvm
%struct.C = type { i8, i64, i64 }
```

Ответы по выравниванию
----------------------

- TinyLang не печатает padding как отдельные поля, но тип `%Cursor = type { i1, i64, i64 }`
  не является `packed`, поэтому выравнивание учитывается layout-ом целевой платформы.
- Clang ведет себя так же для `%struct.C = type { i8, i64, i64 }`.
- То есть физически padding между первым полем и `i64` есть, но в IR он не обязан
  быть показан явным `[7 x i8]`.

Ответ на задание 5
------------------

Теперь текущая версия TinyLang допускает арифметические выражения в длине массива.
Это сделано в `tinylang/lib/CodeGen/CGModule.cpp`.

