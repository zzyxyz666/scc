int main(void) {
    char buff[] = "hi";
    int res = 0;
    for (int i = 0; buff[i] != 0; i += 1) {
        res += buff[i];
    }
    return res;
}
