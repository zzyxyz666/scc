
// int __print_str(char* str);
int f(void);

int main(void) {
    int a;
    // f();
    // a = 1 + 2 * 3 + 4;
    // __print_str("Hello, world!\n");
    a = 3 - f() * (3 + 2) % 6;
    // 测试用例：
    // if (a) if (2) 3; else b;
    // 是否正确解析为 if (a) { if (b) c else d }
}
