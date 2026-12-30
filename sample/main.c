#include <stdio.h>
#include "sample.h"

#define MESSAGE "MAX is not replaced in a string // or here"

/* This comment
   covers two lines. */
int add(int a, int b)
{
    return a + b; // add two numbers
}

int main(void)
{
    int MAXIMUM = 7; /* not the macro MAX */

    printf("%s\n", MESSAGE);
    printf("%d %d %d\n", MAX, TOTAL, add(MAX, MAXIMUM));
    return 0;
}
