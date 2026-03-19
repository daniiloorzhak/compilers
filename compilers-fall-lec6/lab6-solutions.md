# Lab 6 Solutions

Что сделано
-----------

- Базовый `PPProfiler` собран и проверен на примере `proc.c`.
- Реализован новый pass `PPProfiler2Args.cpp` для инструментирования только
  функций с двумя аргументами.
- Реализован `CallProfiler.cpp` для логирования вызовов функции по имени.
- Добавлен runtime для `CallProfiler`: `ppprofiler/runtime/call_runtime.c`.
- Добавлены примеры:
  - `ppprofiler/examples/proc.c`
  - `ppprofiler/examples/call_getpid.c`

Сборка
------

```bash
cd ppprofiler
cmake -S . -B build -DLLVM_DIR="$(llvm-config --cmakedir)"
cmake --build build -j4
```

Как показать преподавателю
--------------------------

1. Базовый `PPProfiler`:

```bash
TMP=$(mktemp -d)
cp examples/proc.c runtime/runtime.c build/PPProfiler.so "$TMP"/
cd "$TMP"

clang -S -emit-llvm -O1 proc.c -o proc.ll
opt --load-pass-plugin=./PPProfiler.so \
    --passes="ppprofiler" proc.ll -o proc_instr.bc
llvm-dis proc_instr.bc -o proc_instr.ll
rg "__ppp_enter|__ppp_exit" proc_instr.ll

clang proc_instr.bc runtime.c -o proc
./proc
cat ppprofile.csv
```

Что показывать:

- в `proc_instr.ll` появились вызовы `__ppp_enter` и `__ppp_exit`
- в `ppprofile.csv` появились строки `enter|main|...` и `exit|main|...`

2. `PPProfiler2Args`:

```bash
TMP=$(mktemp -d)
cp build/PPProfiler2Args.so runtime/runtime.c "$TMP"/
cat > "$TMP/two_args.c" <<'EOF'
#include <stdio.h>
static int inc(int x) { return x + 1; }
static int add(int a, int b) { return a + b; }
int main(int argc, char **argv) {
  printf("%d\n", inc(add(argc, 5)));
  return 0;
}
EOF
cd "$TMP"

clang -S -emit-llvm -O1 two_args.c -o two_args.ll
opt --load-pass-plugin=./PPProfiler2Args.so \
    --passes="ppprofiler-2args" two_args.ll -o two_args_instr.bc
llvm-dis two_args_instr.bc -o two_args_instr.ll
rg "define|__ppp_enter|__ppp_exit" two_args_instr.ll

clang two_args_instr.bc runtime.c -o two_args
./two_args
cat ppprofile.csv
```

Что показывать:

- инструментируется только `main(int argc, char **argv)`, потому что у нее
  ровно два аргумента
- функция `inc(int x)` без инструментирования

3. `CallProfiler`:

```bash
TMP=$(mktemp -d)
cp build/CallProfiler.so runtime/call_runtime.c examples/call_getpid.c "$TMP"/
cd "$TMP"

clang -S -emit-llvm -O1 call_getpid.c -o call_getpid.ll
opt --load-pass-plugin=./CallProfiler.so \
    --passes="callprofiler" \
    --callprofiler-target=getpid \
    call_getpid.ll -o call_getpid_instr.bc
llvm-dis call_getpid_instr.bc -o call_getpid_instr.ll
rg "__callprofiler_log|getpid" call_getpid_instr.ll

clang call_getpid_instr.bc call_runtime.c -o call_getpid
./call_getpid
cat callprofile.csv
```

Что показывать:

- перед каждым вызовом `getpid()` вставлен `__callprofiler_log`
- в `callprofile.csv` появляются строки `call|main|getpid|...`

Где смотреть реализацию
-----------------------

- Базовый pass: `ppprofiler/PPProfiler.cpp`
- Pass для двух аргументов: `ppprofiler/PPProfiler2Args.cpp`
- Логирование вызовов по имени: `ppprofiler/CallProfiler.cpp`
- Runtime для enter/exit: `ppprofiler/runtime/runtime.c`
- Runtime для call-profiler: `ppprofiler/runtime/call_runtime.c`

