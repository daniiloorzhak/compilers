# Lab 2 Solutions

Актуализировано под текущую WSL-среду:

- `llvm-config 18.1.3`
- `clang 18.1.3`
- `cmake 4.2.3`

Принятое допущение: под "7 заданий" я сгруппировал все пункты из `lab2-tasks.txt`
в 7 логических секций и подготовил под них примеры и ответы.

## 1. Сборка и запуск `gcd.mod`

Команды для сборки проекта:

```bash
cd tinylang
cmake -S . -B build -DLLVM_DIR="$(llvm-config --cmakedir)"
cmake --build build -j4
./build/tools/driver/tinylang example/Gcd.mod
```

Готовый пример: `tinylang/example/Gcd.mod`.

Проверено в WSL:

- используется системный toolchain WSL
- проект успешно сконфигурирован и собран
- `Gcd.mod` запускается через `build/tools/driver/tinylang` без ошибок

## 2. Проверка типов: число + строка

Тестовая программа: `tinylang/example/TypeErrorIntPlusString.mod`

Что сделано:

- В AST добавлен `StringLiteral`.
- В `Sema` добавлен типизированный обработчик строкового литерала.
- Парсер теперь принимает `string_literal` как `factor`.

Ожидаемая диагностика для `1 + "abc"`:

`types not compatible for operator +`

Проверено запуском: ошибка действительно выдаётся на строке `x := 1 + "abc";`.

## 3. Как хранится и проверяется тип выражения

Тип выражения хранится прямо в узле AST:

- Базовый класс `Expr` содержит поле `TypeDeclaration *Ty`.
- Доступ к нему идёт через `getType()` и `setType()`.

Где это видно:

- `tinylang/include/tinylang/AST/AST.h`
- `tinylang/lib/Sema/Sema.cpp`

Как идёт анализ:

- Для литералов тип задаётся в `actOnIntegerLiteral()`, `actOnStringLiteral()`,
  а для `TRUE`/`FALSE` используются заранее созданные булевы литералы.
- Для бинарных выражений проверки выполняются в
  `actOnExpression()`, `actOnSimpleExpression()`, `actOnTerm()`.
- Для присваивания типы сравниваются в `actOnAssignment()`.
- Для `WHILE` условие проверяется в `actOnWhileStatement()`.

Тест с условием типа `INTEGER`:

- `tinylang/example/WhileIntegerCond.mod`
- ожидаемая ошибка: `expression of IF statement must have type BOOLEAN`
  Сообщение сформулировано с опечаткой в `Diagnostic.def`, но вызывается именно для `WHILE`.

Проверено запуском: ошибка действительно возникает на строке `WHILE i DO`.

Где регистрируются `INTEGER` и `BOOLEAN`:

- `tinylang/lib/Sema/Sema.cpp`, метод `Sema::initialize()`
- там создаются `TypeDeclaration("INTEGER")` и `TypeDeclaration("BOOLEAN")`
  и вставляются в глобальную область видимости через `CurrentScope->insert(...)`

## 4. Проверка `RETURN 10` внутри процедуры

Тестовая программа: `tinylang/example/ReturnValueFromProcedure.mod`

Где выполняется проверка:

- `tinylang/lib/Parser/Parser.cpp`: `parseReturnStatement()` разбирает `RETURN`
- `tinylang/lib/Sema/Sema.cpp`: `actOnReturnStatement()` проверяет контекст использования

Логика проверки:

- если у процедуры нет возвращаемого типа, а `RETURN` содержит значение,
  выдаётся `err_procedure_requires_empty_return`
- если у функции тип есть, а значения нет, выдаётся `err_function_requires_return`
- если тип значения не совпадает с типом функции, выдаётся `err_function_and_return_type`

Для `RETURN 10` внутри обычной процедуры ожидаемое сообщение:

`Procedure does not allow RETURN with value`

Проверено запуском: ошибка действительно возникает на строке `RETURN 10;`.

## 5. Области видимости и поиск имён

Тестовая программа с одинаковыми именами в разных scope:

- `tinylang/example/ScopeShadowing.mod`

Как осуществляется поиск имени:

- `tinylang/lib/Sema/Scope.cpp`, метод `Scope::lookup(StringRef Name)`
- поиск начинается с текущей области видимости
- если имя не найдено, код поднимается по цепочке `Scope *Parent`
- поиск останавливается на первом совпадении

То есть локальная переменная процедуры перекрывает одноимённую переменную модуля.

Проверено запуском: `ScopeShadowing.mod` разбирается без диагностик.

## 6. Одинаковые имена формальных параметров и хранение символов

Тестовая программа:

- `tinylang/example/DuplicateFormalNames.mod`

Где возникает ошибка:

- `tinylang/lib/Sema/Sema.cpp`, метод `actOnFormalParameterDeclaration()`
- каждый параметр вставляется в текущий `Scope`
- повторная вставка с тем же именем вызывает
  `diag::err_symbold_declared`

Как хранятся имена:

- `tinylang/include/tinylang/Sema/Scope.h`
- внутри `Scope` есть поле `StringMap<Decl *> Symbols`

То есть имя переменной хранится как ключ в таблице символов текущей области видимости,
а значением является указатель на соответствующее объявление `Decl`.

Проверено запуском: `DuplicateFormalNames.mod` выдаёт `symbol a already declared`.

## 7. Диагностики и поддержка BOOLEAN-литералов

Где определены диагностические сообщения:

- `tinylang/include/tinylang/Basic/Diagnostic.def`

Как они используются:

- перечисление диагностик формируется в
  `tinylang/include/tinylang/Basic/Diagnostic.h`
- текст и уровень (`Error`, `Warning`, `Note`) подхватываются в
  `tinylang/lib/Basic/Diagnostic.cpp`

Поддержка `BOOLEAN`-литералов:

- Да, компилятор поддерживает `TRUE` и `FALSE`
- Они не выделены отдельными токенами, а заведены как предопределённые константы
  в `Sema::initialize()`
- При обращении к имени `TRUE` или `FALSE` `actOnVariable()` возвращает
  заранее созданные `TrueLiteral` и `FalseLiteral`

Тестовая программа:

- `tinylang/example/BooleanLiterals.mod`

Проверено запуском: `BooleanLiterals.mod` разбирается без диагностик.
