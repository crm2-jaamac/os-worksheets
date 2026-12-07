/* C functions called from loader.asm */

int sum_of_three(int arg1, int arg2, int arg3)
{
    return arg1 + arg2 + arg3;
}

int factorial(int n)
{
    int result = 1;
    for (int i = 2; i <= n; i++)
        result = result * i;
    return result;
}

int max_of_two(int a, int b)
{
    if (a > b)
        return a;
    return b;
}
