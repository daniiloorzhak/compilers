#include <stdio.h>
#include <stdlib.h>
#include <time.h>

typedef unsigned long long Time;

static FILE *FileFD = NULL;

static void cleanup() {
  if (FileFD != NULL) {
    fclose(FileFD);
    FileFD = NULL;
  }
}

static void init() {
  if (FileFD == NULL) {
    FileFD = fopen("callprofile.csv", "w");
    atexit(&cleanup);
  }
}

static Time get_time() {
  struct timespec ts;
  clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts);
  return 1000000000L * ts.tv_sec + ts.tv_nsec;
}

void __callprofiler_log(const char *Caller,
                        const char *Callee) {
  init();
  fprintf(FileFD, "call|%s|%s|%llu\n", Caller, Callee,
          get_time());
  fflush(FileFD);
}
