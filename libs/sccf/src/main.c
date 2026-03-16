#include <sccf_builder.h>

int main(void) {
    sccf_builder_t sccf_builder;
    sccf_builder_init(&sccf_builder);
    sccf_builder_to_file(&sccf_builder, "test.o");
    return 0;
}
