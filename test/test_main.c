#include "unity.h"
#include "mock_example.h"

void setUp(void) {
}

void tearDown(void) {
}

void test_exampleFunction(void) {
    TEST_ASSERT_EQUAL(1, exampleFunction());
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_exampleFunction);
    return UNITY_END();
}