// Mini-C 测试程序
// 覆盖所有关键字、运算符和语句类型

// 全局变量定义
int globalVar;
float floatArray[10];
real realNum;

// 计算阶乘函数
int factorial(int n)
{
    int result;
    result = 1;
    
    // while循环
    while (n > 0)
    {
        result = result * n;
        n = n - 1;
    }
    
    return result;
}

// 计算数组和
float arraySum(float arr[], int size)
{
    float sum;
    int i;
    sum = 0.0;
    
    // for循环
    for (i = 0; i < size; i = i + 1)
    {
        sum = sum + arr[i];
    }
    
    return sum;
}

// 测试各种运算符
int testOperators(int a, int b)
{
    int result;
    
    // 算术运算符: + - * / % ^
    result = a + b;
    result = a - b;
    result = a * b;
    result = a / b;
    result = a % b;
    result = a ^ b;
    
    // 自增自减运算符
    ++a;
    --b;
    
    return result;
}

// 测试关系运算符
int testRelop(int x, int y)
{
    // 关系运算符: < <= > >= == !=
    if (x < y)
    {
        return 1;
    }
    
    if (x <= y)
    {
        return 2;
    }
    
    if (x > y)
    {
        return 3;
    }
    
    if (x >= y)
    {
        return 4;
    }
    
    if (x == y)
    {
        return 5;
    }
    
    if (x != y)
    {
        return 6;
    }
    
    return 0;
}

// 测试条件语句
int testCondition(int value)
{
    int result;
    
    // if-else语句
    if (value > 0)
    {
        result = 1;
    }
    else
    {
        result = 0;
    }
    
    return result;
}

// 测试void函数
void printMessage(void)
{
    // 空函数体
    ;
}

// 主函数
int main(void)
{
    int a;
    int b;
    int result;
    float fval;
    
    // 变量赋值
    a = 5;
    b = 3;
    
    // 函数调用
    result = factorial(a);
    result = testOperators(a, b);
    result = testRelop(a, b);
    result = testCondition(a);
    
    // 数组操作
    floatArray[0] = 1.5;
    floatArray[1] = 2.5;
    fval = arraySum(floatArray, 2);
    
    // void函数调用
    printMessage();
    
    // 返回语句
    return 0;
}
