#include <iostream>
#include <string>
#include <clocale>
#include <cmath>
#include <stdexcept>
#include "Structures.h" // подключаем файл со Stack и Queue

enum class TokenType {
    NONE, // пустой/неинициализированный токен
    NUMBER, // это число(операнд), например: "23.12" или "5"
    FUNCTION, // функция, например: "sin", "cos", "exp"
    OPERATOR, // это знак действия, например: "+", "*", "**"
    LPAREN, // это открывающая скобка "(" (Left Parenthesis)
    RPAREN // это закрывающая скобка ")" (Right Parenthesis)
};

struct Token {
    TokenType type = TokenType::NONE;
    std::string value;
};

//  SLA - StatusLexAnalysis
enum class SLA {
    START,
    INT,
    FRAC_START,
    FRAC,
    WORD,
    ERROR
};

bool isDigit(char c) {
    return c >= '0' && c <= '9';
}

bool isSpace(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f';
}

bool isAlpha(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

size_t getLength(const std::string& str) {
    size_t len = 0;
    while (str[len] != '\0') {
        len++;
    }
    return len;
}

void clearString(std::string& str) {
    str = "";
}

std::string charToString(char c) {
    std::string res = "";
    res += c;
    return res;
}

// 1. ЛЕКСИЧЕСКИЙ АНАЛИЗАТОР -> возвращает Queue<Token>
Queue<Token> tokenize(const std::string& expr) {
    Queue<Token> tokens;
    SLA state = SLA::START;
    std::string currentToken = "";
    std::string errorMsg = "";
    size_t len = getLength(expr);

    for (size_t i = 0; i < len && state != SLA::ERROR; i++) {
        char c = expr[i];

        if (isSpace(c)) {
            if (state == SLA::INT || state == SLA::FRAC) {
                Token temp;                     // 1. Создаём структуру
                temp.type = TokenType::NUMBER;  // 2. Заполняем 1-е поле
                temp.value = currentToken;      // 3. Заполняем 2-е поле
                tokens.Push(temp);
                clearString(currentToken);
                state = SLA::START;
            }
            else if (state == SLA::WORD) {
                tokens.Push({ TokenType::FUNCTION, currentToken });
                clearString(currentToken);
                state = SLA::START;
            }
            else if (state == SLA::FRAC_START) {
                errorMsg = "Лексическая ошибка: точка в конце числа";
                state = SLA::ERROR;
            }
            continue;
        }

        switch (state) {
        case SLA::START: // ветка, когда ждём первый символ токена
            if (isDigit(c)) {
                state = SLA::INT; //здесь, например, автомат переключается из режима ожидания (START) в режим чтения целой части числа
                currentToken += c;
            }
            else if (isAlpha(c)) {
                state = SLA::WORD;
                currentToken += c;
            }
            else if (c == '(') {
                tokens.Push({ TokenType::LPAREN, "(" });
            }
            else if (c == ')') {
                tokens.Push({ TokenType::RPAREN, ")" });
            }
            else if (c == '+' || c == '-' || c == '*' || c == '/' || c == '^') {
                if (c == '*' && i + 1 < len && expr[i + 1] == '*') {
                    tokens.Push({ TokenType::OPERATOR, "**" });
                    i++;
                }
                else {
                    tokens.Push({ TokenType::OPERATOR, charToString(c) });
                }
            }
            else {
                errorMsg = "Недопустимый символ: " + charToString(c);
                state = SLA::ERROR;
            }
            break;

        case SLA::INT:
            if (isDigit(c)) {
                currentToken += c;
            }
            else if (c == '.') {
                state = SLA::FRAC_START;
                currentToken += c;
            }
            else {
                tokens.Push({ TokenType::NUMBER, currentToken });
                clearString(currentToken);
                state = SLA::START;
                i--;
            }
            break;

        case SLA::FRAC_START: // состояние после того, как автомат встретил . полсе состояния INT
            if (isDigit(c)) {
                state = SLA::FRAC; // переводим автомат в режим чтения обычной дробной части 
                currentToken += c;
            }
            else {
                errorMsg = "Лексическая ошибка: после точки должна идти цифра";
                state = SLA::ERROR;
            }
            break;

        case SLA::FRAC:
            if (isDigit(c)) {
                currentToken += c;
            }
            else if (c == '.') {
                errorMsg = "Лексическая ошибка: лишняя точка в числе";
                state = SLA::ERROR;
            }
            else {
                tokens.Push({ TokenType::NUMBER, currentToken });
                clearString(currentToken);
                state = SLA::START;
                i--;
            }
            break;

        case SLA::WORD:
            if (isAlpha(c)) {
                currentToken += c;
            }
            else {
                tokens.Push({ TokenType::FUNCTION, currentToken });
                clearString(currentToken);
                state = SLA::START;
                i--;
            }
            break;

        case SLA::ERROR:
            break;
        }
    }

    // Проверка финального состояния после выхода из цикла
    if (state == SLA::ERROR) {
        throw std::runtime_error(errorMsg);
    }
    else if (state == SLA::INT || state == SLA::FRAC) {
        tokens.Push({ TokenType::NUMBER, currentToken });
    }
    else if (state == SLA::WORD) {
        tokens.Push({ TokenType::FUNCTION, currentToken });
    }
    else if (state == SLA::FRAC_START) {
        throw std::runtime_error("Лексическая ошибка: незавершенное дробное число");
    }

    return tokens;
}

// 2. СИНТАКСИЧЕСКИЙ АНАЛИЗАТОР  
void validateSyntax(Queue<Token>& tokens) {
    if (tokens.IsEmpty()) {
        throw std::runtime_error("Пустое выражение");
    }

    int state = 0; // 0: '(', число, функцию или унарный +/-; 1: ждём ')' или бинар. оператор; после имени функции ждём строго '('
    int bracketBalance = 0; // Считает незакрытые скобки. На каждую( прибавляем 1, на каждую) вычитаем 1.

    for (size_t i = 0; i < tokens.size(); i++) {
        Token& t = tokens[i];

        if (state == 0) {
            if (t.type == TokenType::LPAREN) {
                bracketBalance++;
                state = 0;
            }
            else if (t.type == TokenType::NUMBER) {
                state = 1;
            }
            else if (t.type == TokenType::FUNCTION) {
                state = 2;
            }
            else if (t.type == TokenType::OPERATOR && (t.value == "-" || t.value == "+")) {
                t.value = (t.value == "-") ? "u-" : "u+"; // помечаем как унарный оператор
                state = 0;
            }
            else {
                // Сюда же попадёт TokenType::NONE, бинарные *, /, ^ или лишняя ')'
                throw std::runtime_error("Синтаксическая ошибка: ожидалось число, функция или '(' перед '" + t.value + "'");
            }

        }
        else if (state == 1) {
            if (t.type == TokenType::RPAREN) {
                bracketBalance--;
                if (bracketBalance < 0) {
                    throw std::runtime_error("Синтаксическая ошибка: лишняя закрывающая скобка");
                }
                state = 1;
            }
            else if (t.type == TokenType::OPERATOR) {
                state = 0;
            }
            else {
                throw std::runtime_error("Синтаксическая ошибка: ожидался оператор или ')' перед '" + t.value + "'");
            }
        }
        else if (state == 2) {
            if (t.type == TokenType::LPAREN) {
                bracketBalance++;
                state = 0;
            }
            else {
                throw std::runtime_error("Синтаксическая ошибка: после функции '" + tokens[i - 1].value + "' ожидалась '('");
            }
        }
    }

    if (state != 1) {
        throw std::runtime_error("Синтаксическая ошибка: выражение обрывается на операторе или '('");
    }
    if (bracketBalance != 0) {
        throw std::runtime_error("Синтаксическая ошибка: не совпадает количество скобок");
    }
}

// Вспомогательная функция приоритетов 
int getPriority(const std::string& op) {
    if (op == "+" || op == "-") return 1;
    if (op == "*" || op == "/") return 2;
    if (op == "u-" || op == "u+") return 3;
    if (op == "^" || op == "**") return 4;
    return 0;
}

// 3. ПЕРЕВОД В ПОСТФИКСНУЮ ФОРМУ (Queue -> Stack -> Queue)
Queue<Token> toPostfix(Queue<Token>& infix) {
    Queue<Token> postfix; // выходная очередь, где всё в постфиксной форме
    Stack<Token> opStack; // вспомогательный стек-остановка для операторов, функций и скобок

    while (!infix.IsEmpty()) {
        Token t = infix.Pop();

        if (t.type == TokenType::NUMBER) {
            postfix.Push(t);
        }
        else if (t.type == TokenType::LPAREN || t.type == TokenType::FUNCTION) {
            opStack.Push(t); // 1. Функции кладём в стек вместе со скобками
        }
        else if (t.type == TokenType::RPAREN) {
            while (!opStack.IsEmpty() && opStack[opStack.size() - 1].type != TokenType::LPAREN) {
                postfix.Push(opStack.Pop());
            }
            if (!opStack.IsEmpty()) {
                opStack.Pop(); // Удаляем '(' из стека
            }
            // 2. Если сразу перед скобкой в стеке лежала функция, переносим её в очередь
            if (!opStack.IsEmpty() && opStack[opStack.size() - 1].type == TokenType::FUNCTION) {
                postfix.Push(opStack.Pop());
            }
        }
        else if (t.type == TokenType::OPERATOR) {
            // 3. Добавляем u- и u+ в правоассоциативные операторы
            bool isRightAssoc = (t.value == "^" || t.value == "**" || t.value == "u-" || t.value == "u+");
            while (!opStack.IsEmpty() && opStack[opStack.size() - 1].type == TokenType::OPERATOR) {
                std::string topOp = opStack[opStack.size() - 1].value;
                if ((!isRightAssoc && getPriority(topOp) >= getPriority(t.value)) ||
                    (isRightAssoc && getPriority(topOp) > getPriority(t.value))) {
                    postfix.Push(opStack.Pop());
                }
                else {
                    break;
                }
            }
            opStack.Push(t);
        }
    }

    while (!opStack.IsEmpty()) {
        postfix.Push(opStack.Pop());
    }

    return postfix;
}


double stringToDouble(const std::string& str) {
    double result = 0.0;
    double fraction = 0.0;
    double divisor = 1.0;
    bool isFraction = false;

    size_t len = getLength(str);
    for (size_t i = 0; i < len; i++) {
        char c = str[i];
        if (c == '.') {
            isFraction = true;
        }
        else if (isDigit(c)) {
            int digit = c - '0'; // Превращаем символ '0'..'9' в число 0..9
            if (!isFraction) {
                result = result * 10.0 + digit;
            }
            else {
                divisor *= 10.0;
                fraction += digit / divisor;
            }
        }
    }

    return result + fraction;
}


// 4. ВЫЧИСЛЕНИЕ ПОСТФИКСНОГО ВЫРАЖЕНИЯ (Queue -> Stack<double>)
double evaluatePostfix(Queue<Token>& postfix) {
    Stack<double> valStack;

    while (!postfix.IsEmpty()) {
        Token t = postfix.Pop();

        if (t.type == TokenType::NUMBER) {
            valStack.Push(stringToDouble(t.value));
        }
        else if (t.type == TokenType::FUNCTION) {
            double arg = valStack.Pop(); // Функция берёт 1 аргумент со стека

            if (t.value == "sin") valStack.Push(std::sin(arg));
            else if (t.value == "cos") valStack.Push(std::cos(arg));
            else if (t.value == "tan") valStack.Push(std::tan(arg));
            else if (t.value == "exp") valStack.Push(std::exp(arg));
            else if (t.value == "log") {
                if (arg <= 0.0) throw std::runtime_error("Математическая ошибка: логарифм от неположительного числа");
                valStack.Push(std::log(arg));
            }
            else if (t.value == "sqrt") {
                if (arg < 0.0) throw std::runtime_error("Математическая ошибка: корень из отрицательного числа");
                valStack.Push(std::sqrt(arg));
            }
            else if (t.value == "abs") valStack.Push(std::fabs(arg));
            else {
                throw std::runtime_error("Неизвестная функция: " + t.value);
            }
        }
        else if (t.type == TokenType::OPERATOR) {
            // Сначала проверяем унарные операторы (берут 1 число со стека)
            if (t.value == "u-") {
                valStack.Push(-valStack.Pop());
            }
            else if (t.value == "u+") {
                // Унарный плюс ничего не меняет
            }
            // Иначе это бинарный оператор (берёт 2 числа со стека)
            else {
                double right = valStack.Pop();
                double left = valStack.Pop();

                if (t.value == "+") valStack.Push(left + right);
                else if (t.value == "-") valStack.Push(left - right);
                else if (t.value == "*") valStack.Push(left * right);
                else if (t.value == "/") {
                    if (right == 0.0) throw std::runtime_error("Математическая ошибка: деление на ноль");
                    valStack.Push(left / right);
                }
                else if (t.value == "^" || t.value == "**") {
                    double res = std::pow(left, right);
                    if (std::isnan(res) || std::isinf(res)) {
                        throw std::runtime_error("Математическая ошибка при возведении в степень");
                    }
                    valStack.Push(res);
                }
            }
        }
    }

    return valStack.Pop();
}

double calculateExpression(const std::string& expr) {
    Queue<Token> tokens = tokenize(expr);
    validateSyntax(tokens);
    Queue<Token> postfix = toPostfix(tokens);
    return evaluatePostfix(postfix);
}
