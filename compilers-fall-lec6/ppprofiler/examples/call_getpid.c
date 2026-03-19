#include <stdio.h>
#include <unistd.h>

static int twice_pid(void) {
    int a = getpid();
    int b = getpid();
    return a + b;
}

int main(void)
{
    printf("%d\n", twice_pid());
    return 0;
}
