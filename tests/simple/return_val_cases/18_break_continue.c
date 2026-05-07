
int main(void) {
    char buff[] = "hello buffer";
    int res = 0;
    for (int i = 0; buff[i] != 0; i += 1) {
        if (i <= 6)
            continue;
        if (i > 8)
            break;
        res += buff[i];
    }
    return res;
}
