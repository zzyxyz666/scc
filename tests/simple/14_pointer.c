
void exchange(int *a, int *b) {
    int tmp = *a;
    *a = *b;
    *b = tmp;
}

int main(void) {
    int a = 1, b = 3;
    exchange(&a, &b);
    return a - b;
}
