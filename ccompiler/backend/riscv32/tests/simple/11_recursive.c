// #include <stdio.h>

int factorial(int num);

int main() {
    int num = 5;
    int result = factorial(num);
    // printf("%d", result);
    return result;
}

int factorial(int num) {
    if (num == 0) {
        return 1;
    } else {
        return num * factorial(num - 1);
    }
}
