#include <iostream>
#include <string>
#include <clocale>
#include <cmath>
#include <stdexcept>
#include "main.h"

int main() {
    setlocale(LC_ALL, ".UTF8");

    std::string expr;
    std::cout << "Доступные функции: sin, cos, tan, exp, log, sqrt, abs\n";
    std::cout << "Можно вводить выражения (2*5+1) или равенства для проверки (2*5+1 = 11)\n";
    std::cout << "Введите выражение (или 'exit' для выхода):\n";

    while (true) {
        std::cout << "\n> ";
        if (!std::getline(std::cin, expr) || expr == "exit") {
            break;
        }

        try {
            size_t len = getLength(expr);
            size_t eqPos = len; // позиция знака '='

            // Ищем первый знак '=' в строке
            for (size_t i = 0; i < len; i++) {
                if (expr[i] == '=') {
                    eqPos = i;
                    break;
                }
            }

            if (eqPos == len) {
                // Обычный режим: знака '=' нет, просто считаем выражение
                double result = calculateExpression(expr);
                std::cout << "Результат: " << result << "\n";
            }
            else {
                // Режим сравнения: режем строку на левую и правую части
                std::string leftExpr = "";
                for (size_t i = 0; i < eqPos; i++) {
                    leftExpr += expr[i];
                }

                // Если ввели '==' вместо '=', перепрыгиваем второй знак '='
                size_t rightStart = eqPos + 1;
                if (rightStart < len && expr[rightStart] == '=') {
                    rightStart++;
                }

                std::string rightExpr = "";
                for (size_t i = rightStart; i < len; i++) {
                    rightExpr += expr[i];
                }

                double leftVal = calculateExpression(leftExpr);
                double rightVal = calculateExpression(rightExpr);

                // Сравниваем числа double с учётом погрешности вычислений (1e-9)
                bool isEqual = std::fabs(leftVal - rightVal) < 1e-9;

                std::cout << "Левая часть: " << leftVal << ", правая часть: " << rightVal << "\n";
                std::cout << "Равенство: " << (isEqual ? "ВЕРНО (true)" : "НЕВЕРНО (false)") << "\n";
            }
        }
        catch (const std::exception& e) {
            std::cerr << e.what() << "\n";
        }
    }
}