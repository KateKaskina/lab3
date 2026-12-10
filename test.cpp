#include <gtest/gtest.h>
#include <cmath>
#include "main.h"

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
// 1. Базовая арифметика и дробные числа
TEST(CalculatorTest, BasicArithmetic) {
    EXPECT_DOUBLE_EQ(calculateExpression("2 + 3"), 5.0);
    EXPECT_DOUBLE_EQ(calculateExpression("10 - 4"), 6.0);
    EXPECT_DOUBLE_EQ(calculateExpression("3 * 4"), 12.0);
    EXPECT_DOUBLE_EQ(calculateExpression("15 / 2"), 7.5);
    EXPECT_DOUBLE_EQ(calculateExpression("2.5 + 1.25"), 3.75);
}

// 2. Приоритет операций и скобки
TEST(CalculatorTest, PrecedenceAndParentheses) {
    EXPECT_DOUBLE_EQ(calculateExpression("2 + 3 * 4"), 14.0);
    EXPECT_DOUBLE_EQ(calculateExpression("(2 + 3) * 4"), 20.0);
    EXPECT_DOUBLE_EQ(calculateExpression("((10 - 2) / (1 + 3)) * 5"), 10.0);
    EXPECT_DOUBLE_EQ(calculateExpression("2 + 3 * 2 ^ 3"), 26.0);
    EXPECT_DOUBLE_EQ(calculateExpression("2 ** 3"), 8.0);
}

// 3. Правая ассоциативность возведения в степень
TEST(CalculatorTest, PowerRightAssociativity) {
    // 2 ^ (3 ^ 2) = 2 ^ 9 = 512, а не (2^3)^2 = 64
    EXPECT_DOUBLE_EQ(calculateExpression("2 ^ 3 ^ 2"), 512.0);
    EXPECT_DOUBLE_EQ(calculateExpression("2 ** 3 ** 2"), 512.0);
}

// 4. Унарный минус и унарный плюс
TEST(CalculatorTest, UnaryOperators) {
    EXPECT_DOUBLE_EQ(calculateExpression("-5 + 3"), -2.0);
    EXPECT_DOUBLE_EQ(calculateExpression("+5 - 2"), 3.0);
    EXPECT_DOUBLE_EQ(calculateExpression("2 * -3"), -6.0);
    EXPECT_DOUBLE_EQ(calculateExpression("-(2 + 3) * 2"), -10.0);
    EXPECT_DOUBLE_EQ(calculateExpression("--5"), 5.0);
    EXPECT_DOUBLE_EQ(calculateExpression("-2 ^ 2"), -4.0); // степень старше унарного минуса
}

// 5. Математические функции из <cmath>
TEST(CalculatorTest, MathFunctions) {
    EXPECT_NEAR(calculateExpression("sin(0)"), 0.0, 1e-9);
    EXPECT_NEAR(calculateExpression("cos(0)"), 1.0, 1e-9);
    EXPECT_NEAR(calculateExpression("tan(0)"), 0.0, 1e-9);
    EXPECT_NEAR(calculateExpression("exp(0)"), 1.0, 1e-9);
    EXPECT_NEAR(calculateExpression("exp(1)"), std::exp(1.0), 1e-9);
    EXPECT_NEAR(calculateExpression("log(1)"), 0.0, 1e-9);
    EXPECT_DOUBLE_EQ(calculateExpression("sqrt(16)"), 4.0);
    EXPECT_DOUBLE_EQ(calculateExpression("abs(-7.5)"), 7.5);
    EXPECT_NEAR(calculateExpression("sqrt(abs(-9)) + exp(0) * 2"), 5.0, 1e-9);
}

// 6. Игнорирование пробелов
TEST(CalculatorTest, WhitespaceHandling) {
    EXPECT_DOUBLE_EQ(calculateExpression("   12   +   34  *  ( 2 -  1 )  "), 46.0);
    EXPECT_DOUBLE_EQ(calculateExpression("sqrt   (   25   )"), 5.0);
}

// 7. Проверка лексических ошибок (tokenize)
TEST(CalculatorTest, LexicalErrors) {
    EXPECT_THROW(calculateExpression("2..5 + 1"), std::runtime_error);
    EXPECT_THROW(calculateExpression("5. + 2"), std::runtime_error);
    EXPECT_THROW(calculateExpression("3."), std::runtime_error);
    EXPECT_THROW(calculateExpression("2,5 + 1"), std::runtime_error);
    EXPECT_THROW(calculateExpression("2 @ 3"), std::runtime_error);
}

// 8. Проверка синтаксических ошибок (validateSyntax)
TEST(CalculatorTest, SyntaxErrors) {
    EXPECT_THROW(calculateExpression(""), std::runtime_error);
    EXPECT_THROW(calculateExpression("   "), std::runtime_error);
    EXPECT_THROW(calculateExpression("(2 + 3"), std::runtime_error);
    EXPECT_THROW(calculateExpression("2 + 3)"), std::runtime_error);
    EXPECT_THROW(calculateExpression("()"), std::runtime_error);
    EXPECT_THROW(calculateExpression("2 + * 3"), std::runtime_error);
    EXPECT_THROW(calculateExpression("2 +"), std::runtime_error);
    EXPECT_THROW(calculateExpression("sin 0"), std::runtime_error);   // нет скобки после функции
    EXPECT_THROW(calculateExpression("sin()"), std::runtime_error);   // пустые скобки функции
    EXPECT_THROW(calculateExpression("2 3"), std::runtime_error);     // два числа подряд
}

// 9. Проверка математических ошибок (evaluatePostfix)
TEST(CalculatorTest, MathErrors) {
    EXPECT_THROW(calculateExpression("10 / 0"), std::runtime_error);
    EXPECT_THROW(calculateExpression("10 / (5 - 5)"), std::runtime_error);
    EXPECT_THROW(calculateExpression("sqrt(-4)"), std::runtime_error);
    EXPECT_THROW(calculateExpression("log(0)"), std::runtime_error);
    EXPECT_THROW(calculateExpression("log(-5)"), std::runtime_error);
    EXPECT_THROW(calculateExpression("(-4) ^ 0.5"), std::runtime_error);
    EXPECT_THROW(calculateExpression("0 ^ -1"), std::runtime_error);
    EXPECT_THROW(calculateExpression("unknownFunc(5)"), std::runtime_error);
}

// 10. Проверка отдельных этапов (Очередь токенов и ОПЗ)
TEST(CalculatorTest, PipelineStages) {
    Queue<Token> tokens = tokenize("2 + 3 * 4");
    EXPECT_EQ(tokens.size(), 5);
    validateSyntax(tokens);

    Queue<Token> postfix = toPostfix(tokens);
    EXPECT_EQ(postfix.size(), 5);
    EXPECT_EQ(postfix[0].value, "2");
    EXPECT_EQ(postfix[1].value, "3");
    EXPECT_EQ(postfix[2].value, "4");
    EXPECT_EQ(postfix[3].value, "*");
    EXPECT_EQ(postfix[4].value, "+");
}