int main(void) {
    char buff[] = "hello buffer";
    int res = 0;
    for (int i = 0; buff[i] != 0; i += 1) {
        if (i <= 6)
            goto the_continue;
        if (i > 8)
            goto the_break;
        res += buff[i];
    the_continue:;
    }
the_break:
    return res;
}
