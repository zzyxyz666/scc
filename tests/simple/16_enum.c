
int main(void) {
    enum {
        ENUM_0,
        ENUM_2 = 2,
        ENUM_3,
    };
    return ENUM_0 + ENUM_2 + ENUM_3;
}
