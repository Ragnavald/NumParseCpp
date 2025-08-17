#include <iostream>
#include <string>
#include <cctype>
#include <cmath>
#include <stdexcept>
#include <unordered_map>
#include <limits>

// === Declarações ===
double parseStatement(const std::string &expr, int &pos);
double parseExpression(const std::string &expr, int &pos);
double parseTerm(const std::string &expr, int &pos);
double parsePower(const std::string &expr, int &pos);
double parseFactor(const std::string &expr, int &pos);

static std::unordered_map<std::string, double> symbols; // tabela de variáveis

// Helpers
inline void skipSpaces(const std::string &s, int &pos)
{
    while (pos < (int)s.size() && std::isspace((unsigned char)s[pos]))
        pos++;
}
inline bool peekChar(const std::string &s, int pos, char c)
{
    return pos < (int)s.size() && s[pos] == c;
}
inline char currentChar(const std::string &s, int pos)
{
    return (pos < (int)s.size() ? s[pos] : '\0');
}

// Avalia 1 linha como "statement" (atribuição, print, read ou expressão)
double evaluate(const std::string &line)
{
    int pos = 0;
    double result = parseStatement(line, pos);
    skipSpaces(line, pos);
    if (pos != (int)line.size())
        throw std::runtime_error("Erro de sintaxe próximo de: '" + line.substr(pos) + "'");
    return result;
}

// statement := identificador '=' expressão | 'print' expressão | 'read' identificador | expressão
double parseStatement(const std::string &expr, int &pos)
{
    skipSpaces(expr, pos);

    // --- comando print ---
    if ((int)expr.size() - pos >= 5)
    {
        std::string cmd = expr.substr(pos, 5);
        for (auto &ch : cmd)
            ch = std::tolower(ch);
        if (cmd == "print")
        {
            pos += 5;
            double v = parseExpression(expr, pos);
            std::cout << v << "\n"; // saída explícita
            return v;
        }
    }

    // --- comando read ---
    if ((int)expr.size() - pos >= 4)
    {
        std::string cmd = expr.substr(pos, 4);
        for (auto &ch : cmd)
            ch = std::tolower(ch);
        if (cmd == "read")
        {
            pos += 4;
            skipSpaces(expr, pos);

            if (!(pos < (int)expr.size() &&
                  (std::isalpha((unsigned char)expr[pos]) || expr[pos] == '_')))
            {
                throw std::runtime_error("Esperado nome de variável após 'read'.");
            }

            int start = pos++;
            while (pos < (int)expr.size() &&
                   (std::isalnum((unsigned char)expr[pos]) || expr[pos] == '_'))
                pos++;
            std::string name = expr.substr(start, pos - start);

            double value;
            std::cout << "Digite valor para " << name << ": ";
            if (!(std::cin >> value))
            {
                throw std::runtime_error("Falha na leitura de valor.");
            }
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); // limpa resto da linha

            symbols[name] = value;
            return value;
        }
    }

    // --- atribuição ---
    int save = pos;
    if (pos < (int)expr.size() && (std::isalpha((unsigned char)expr[pos]) || expr[pos] == '_'))
    {
        int start = pos++;
        while (pos < (int)expr.size() &&
               (std::isalnum((unsigned char)expr[pos]) || expr[pos] == '_'))
            pos++;
        std::string name = expr.substr(start, pos - start);
        skipSpaces(expr, pos);

        // verifica := em vez de =
        if ((pos + 1 < (int)expr.size()) && expr[pos] == ':' && expr[pos + 1] == '=')
        {
            pos += 2; // consome ':='
            double value = parseExpression(expr, pos);
            symbols[name] = value;
            return value;
        }

        // não era atribuição; restaura pos
        pos = save;
    }

    // --- expressão ---
    try
    {
        return parseExpression(expr, pos);
    }
    catch (const std::exception &e)
    {
        throw std::runtime_error("Erro de sintaxe perto de: '" + expr.substr(pos) + "'");
    }
}

// expressão: soma/subtração
double parseExpression(const std::string &expr, int &pos)
{
    double value = parseTerm(expr, pos);
    while (true)
    {
        skipSpaces(expr, pos);
        char c = currentChar(expr, pos);
        if (c == '+' || c == '-')
        {
            pos++;
            double rhs = parseTerm(expr, pos);
            value = (c == '+') ? value + rhs : value - rhs;
        }
        else
        {
            break;
        }
    }
    return value;
}

// termo: multiplicação/divisão
double parseTerm(const std::string &expr, int &pos)
{
    double value = parsePower(expr, pos);
    while (true)
    {
        skipSpaces(expr, pos);
        char c = currentChar(expr, pos);
        if (c == '*' || c == '/')
        {
            pos++;
            double rhs = parsePower(expr, pos);
            if (c == '/')
            {
                if (rhs == 0.0)
                    throw std::runtime_error("Divisão por zero.");
                value /= rhs;
            }
            else
            {
                value *= rhs;
            }
        }
        else
        {
            break;
        }
    }
    return value;
}

// potência (associatividade à direita)
double parsePower(const std::string &expr, int &pos)
{
    double base = parseFactor(expr, pos);
    while (true)
    {
        skipSpaces(expr, pos);
        if (peekChar(expr, pos, '^'))
        {
            pos++;
            double exp = parsePower(expr, pos); // direita
            base = std::pow(base, exp);
        }
        else
            break;
    }
    return base;
}

// fator: número | '(' expressão ')' | identificador | unário +/- fator
// fator: número | '(' expressão ')' | identificador | função | unário +/- fator
double parseFactor(const std::string &expr, int &pos)
{
    skipSpaces(expr, pos);
    char c = currentChar(expr, pos);

    // unário
    if (c == '+' || c == '-')
    {
        pos++;
        double v = parseFactor(expr, pos);
        return (c == '-') ? -v : v;
    }

    // parênteses
    if (c == '(')
    {
        pos++;
        double v = parseExpression(expr, pos);
        skipSpaces(expr, pos);
        if (!peekChar(expr, pos, ')'))
            throw std::runtime_error("Parêntese não fechado.");
        pos++;
        return v;
    }

    // identificador (variável ou função)
    if (std::isalpha((unsigned char)c) || c == '_')
    {
        int start = pos++;
        while (pos < (int)expr.size() &&
               (std::isalnum((unsigned char)expr[pos]) || expr[pos] == '_'))
            pos++;
        std::string name = expr.substr(start, pos - start);

        skipSpaces(expr, pos);

        // --- chamada de função matemática ---
        if (peekChar(expr, pos, '('))
        {
            pos++; // abre parêntese
            double arg = parseExpression(expr, pos);
            skipSpaces(expr, pos);
            if (!peekChar(expr, pos, ')'))
                throw std::runtime_error("Parêntese não fechado em chamada de função.");
            pos++; // fecha parêntese

            if (name == "sqrt")
                return std::sqrt(arg);
            if (name == "sin")
                return std::sin(arg);
            if (name == "cos")
                return std::cos(arg);
            if (name == "tan")
                return std::tan(arg);
            if (name == "log")
                return std::log(arg); // log natural
            if (name == "log10")
                return std::log10(arg); // log base 10
            if (name == "exp")
                return std::exp(arg);
            if (name == "abs")
                return std::fabs(arg);

            throw std::runtime_error("Função desconhecida: " + name);
        }

        // --- variável ---
        auto it = symbols.find(name);
        if (it == symbols.end())
            throw std::runtime_error("Variável não definida: " + name);
        return it->second;
    }

    // número (aceita ponto inicial/término, ex.: .5 ou 10.)
    int start = pos;
    bool hasDigit = false, hasDot = false;
    while (pos < (int)expr.size())
    {
        char ch = expr[pos];
        if (std::isdigit((unsigned char)ch))
        {
            hasDigit = true;
            pos++;
        }
        else if (ch == '.')
        {
            if (hasDot)
                break;
            hasDot = true;
            pos++;
        }
        else
            break;
    }
    if (pos > start && (hasDigit || hasDot))
    {
        return std::stod(expr.substr(start, pos - start));
    }

    throw std::runtime_error("Esperado número, variável ou '(' em: '" +
                             expr.substr(pos) + "'");
}

int main() {
    std::cout << "Digite comandos (read, print, atribuicoes, expressoes). Vazio para sair.\n";
    std::string input;

    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, input)) break;

        if (input.find_first_not_of(" \t\r\n") == std::string::npos) break;

        for (char &ch : input) if (ch == ',') ch = '.'; // vírgula decimal

        try {
            evaluate(input); // avalia e imprime internamente se for print
        } catch (const std::exception &e) {
            std::cout << "Erro: " << e.what() << "\n";
        }
    }

    return 0;
}
