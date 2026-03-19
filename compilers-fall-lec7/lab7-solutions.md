# Lab 7 Solutions

Что сделано
-----------

- `02-jit` переписан на современный ORC-интерфейс `llvm::orc::LLJIT`.
- Убрана ручная сборка стека из `ExecutionSession`, `RTDyldObjectLinkingLayer`
  и `IRCompileLayer`.
- Символ `main` теперь ищется через `lookup`, который возвращает `ExecutorAddr`.
- CMake обновлен для сборки на LLVM 18 и чтения `.ll` через `IRReader`.

Локальная проверка
------------------

В этой WSL установлен `llvm-config 18.1.3`. Локально проект собран и запущен
на этой версии. Код при этом переведен на более современный `LLJIT`-подход,
который ближе к новым версиям LLVM, чем исходный низкоуровневый вариант.

Сборка
------

```bash
cd src/02-jit
cmake -S . -B build -DLLVM_DIR="$(llvm-config --cmakedir)"
cmake --build build -j4
```

Как показать преподавателю
--------------------------

```bash
clang++ -S -emit-llvm main.cpp -o /tmp/main.ll
./build/JIT /tmp/main.ll
```

Ожидаемый результат:

```text
Hello world!
```

Что объяснить на показе
----------------------

- `main.cpp` сначала переводится в LLVM IR (`main.ll`)
- `JIT` загружает IR в память через `parseIRFile`
- модуль добавляется в `LLJIT`
- по имени ищется символ `main`
- адрес функции приводится к `int (*)(int, char **)` и вызывается напрямую

Где смотреть реализацию
-----------------------

- Класс JIT: `src/02-jit/JIT.h`
- Загрузка IR и вызов `main`: `src/02-jit/JIT.cpp`
- Тестовый вход: `src/02-jit/main.cpp`
