#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"

extern "C" void *__real_malloc (size_t c);
extern "C" void *
__wrap_malloc (size_t c)
{
    return __real_malloc (c);
}


int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
