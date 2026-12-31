#include "evaluator.hpp"

#include <charconv>
#include <algorithm>
#include <cmath>
#include <iostream>

namespace {
using T = TokenType;

[[noreturn]] void error(const Token& token, const std::string& message) {
    throw RuntimeError("Line " + std::to_string(token.line) + ", column " +
                       std::to_string(token.column) + ": " + message);
}

std::string decodeString(const Token& token) {
    const auto& text = token.lexeme;
    std::string result;
    for (std::size_t i = 1; i + 1 < text.size(); ++i) {
        if (text[i] != '\\') {
            result += text[i];
            continue;
        }
        switch (text[++i]) {
            case 'n': result += '\n'; break;
            case 'r': result += '\r'; break;
            case 't': result += '\t'; break;
            case '"': result += '"'; break;
            case '\\': result += '\\'; break;
            default: error(token, "Invalid string escape");
        }
    }
    return result;
}

Value literal(const Token& token) {
    switch (token.type) {
        case T::Null: return std::monostate{};
        case T::True: return true;
        case T::False: return false;
        case T::String: return decodeString(token);
        case T::Number: {
            double value;
            const auto& text = token.lexeme;
            const auto end = text.data() + text.size();
            const auto parsed = std::from_chars(text.data(), end, value);
            if (parsed.ec != std::errc{} || parsed.ptr != end || !std::isfinite(value)) {
                error(token, "Invalid or out-of-range number");
            }
            return value;
        }
        default: error(token, "Invalid literal");
    }
}

bool truthy(const Value& value) {
    if (auto boolean = std::get_if<bool>(&value)) return *boolean;
    return !std::holds_alternative<std::monostate>(value);
}

double number(const Value& value, const Token& op) {
    if (auto n = std::get_if<double>(&value)) return *n;
    error(op, "Expected numeric operand for '" + op.lexeme + "'");
}

enum class Flow { Normal, Break, Continue, Return };

struct Evaluator {
    Environment& globals;
    std::ostream& output;
    unsigned depth = 0;
    Value result{};

    Value evaluate(const ast::Expr& expression, Environment& env);
    Value binary(const ast::Binary& expr, Environment& env);
    Value call(const ast::Call& expr, Environment& env);
    Flow executeStatement(const ast::Stmt& statement, Environment& env);
    Flow executeStatements(const ast::Program& program, Environment& env);
};

Value Evaluator::call(const ast::Call& expr, Environment& env) {
    const Value callee = evaluate(*expr.callee, env);
    if (!std::holds_alternative<FunctionPtr>(callee)) error(expr.paren, "Expected a function");
    const auto& closure = *std::get<FunctionPtr>(callee);
    const auto& fn = *closure.declaration;
    if (fn.parameters.size() != expr.arguments.size()) {
        error(expr.paren, "Expected " + std::to_string(fn.parameters.size()) +
              " arguments, got " + std::to_string(expr.arguments.size()));
    }
    if (depth >= 128) error(expr.paren, "Maximum call depth exceeded");

    Environment captured(&globals);
    captured.importCaptures(std::get<FunctionPtr>(callee));
    Environment locals(&captured);
    for (std::size_t i = 0; i < fn.parameters.size(); ++i) {
        locals.declare(fn.parameters[i], evaluate(*expr.arguments[i], env));
    }
    Evaluator frame{globals, output, depth + 1};
    frame.executeStatements(fn.body, locals);
    return frame.result;
}

Value Evaluator::binary(const ast::Binary& expr, Environment& env) {
    const auto& op = expr.op;
    const Value left = evaluate(*expr.left, env);
    // Keep right-hand evaluation inside the short-circuit operators.
    if (op.type == T::And) return truthy(left) && truthy(evaluate(*expr.right, env));
    if (op.type == T::Or) return truthy(left) || truthy(evaluate(*expr.right, env));

    const Value right = evaluate(*expr.right, env);
    if (op.type == T::Equal) return left == right;
    if (op.type == T::NotEqual) return left != right;
    if (op.type == T::Plus) {
        auto a = std::get_if<std::string>(&left);
        auto b = std::get_if<std::string>(&right);
        if (a && b) return *a + *b;
        if (a || b) error(op, "Expected two numbers or two strings for '+'");
    }

    const double a = number(left, op);
    const double b = number(right, op);
    double result;
    switch (op.type) {
        case T::Less: return a < b;
        case T::LessEqual: return a <= b;
        case T::Greater: return a > b;
        case T::GreaterEqual: return a >= b;
        case T::Plus: result = a + b; break;
        case T::Minus: result = a - b; break;
        case T::Star: result = a * b; break;
        case T::Slash:
            if (b == 0) error(op, "Division by zero");
            result = a / b;
            break;
        case T::Percent:
            if (b == 0) error(op, "Remainder by zero");
            result = std::fmod(a, b);
            break;
        default: error(op, "Invalid binary operator");
    }
    if (!std::isfinite(result)) error(op, "Numeric overflow");
    return result;
}
} // namespace

Value evaluate(const ast::Expr& expression) {
    Environment env;
    return evaluate(expression, env);
}

Value evaluate(const ast::Expr& expression, Environment& env) {
    return Evaluator{env, std::cout}.evaluate(expression, env);
}

Value Evaluator::evaluate(const ast::Expr& expression, Environment& env) {
    const auto& node = expression.node;
    if (auto value = std::get_if<ast::Literal>(&node)) return literal(value->value);
    if (auto expr = std::get_if<ast::Binary>(&node)) return binary(*expr, env);
    if (auto expr = std::get_if<ast::Unary>(&node)) {
        const Value operand = evaluate(*expr->operand, env);
        if (expr->op.type == T::Not) return !truthy(operand);
        if (expr->op.type == T::Minus) return -number(operand, expr->op);
        error(expr->op, "Invalid unary operator");
    }
    if (auto variable = std::get_if<ast::Variable>(&node)) {
        return env.lookup(variable->name);
    }
    if (auto expr = std::get_if<ast::Call>(&node)) return call(*expr, env);
    const auto& assign = std::get<ast::Assign>(node);
    auto& slot = env.lookup(assign.name);
    slot = evaluate(*assign.value, env);
    return slot;
}

void Environment::declare(const Token& name, Value value) {
    if (!variables.emplace(name.lexeme, std::make_shared<Value>(std::move(value))).second) {
        error(name, "Duplicate declaration '" + name.lexeme + "'");
    }
}

Environment::~Environment() {
    // A captured variable can itself hold the closure. Break cycles at session end.
    for (auto& entry : closures) {
        if (auto fn = entry.lock()) fn->captured.clear();
    }
}

void Environment::defineFunction(std::shared_ptr<const ast::Function> declaration) {
    auto fn = std::make_shared<Closure>();
    fn->declaration = std::move(declaration);
    // Freeze visible local names, sharing their mutable values. Globals stay live.
    auto scope = this;
    while (scope->parent) {
        fn->captured.insert(scope->variables.begin(), scope->variables.end());
        scope = scope->parent;
    }
    declare(fn->declaration->name, fn);
    if (fn->captured.empty()) return;
    auto& entries = scope->closures;
    if (entries.size() == entries.capacity()) {
        entries.erase(std::remove_if(entries.begin(), entries.end(),
            [](const auto& entry) { return entry.expired(); }), entries.end());
    }
    entries.push_back(fn);
}

void Environment::importCaptures(const FunctionPtr& fn) {
    variables = fn->captured;
    // Bind recursion only during the call to avoid a permanent self-reference.
    variables[fn->declaration->name.lexeme] = std::make_shared<Value>(fn);
}

Value& Environment::lookup(const Token& name) {
    for (auto scope = this; scope; scope = scope->parent) {
        auto it = scope->variables.find(name.lexeme);
        if (it != scope->variables.end()) return *it->second;
    }
    error(name, "Undefined variable '" + name.lexeme + "'");
}

static std::string display(const Value& value) {
    if (auto text = std::get_if<std::string>(&value)) return *text;
    if (auto boolean = std::get_if<bool>(&value)) return *boolean ? "true" : "false";
    if (auto n = std::get_if<double>(&value)) {
        char buffer[64];
        const auto result = std::to_chars(buffer, buffer + sizeof buffer, *n,
                                          std::chars_format::general);
        if (result.ec != std::errc{}) throw RuntimeError("Cannot format number");
        return std::string(buffer, result.ptr);
    }
    if (auto fn = std::get_if<FunctionPtr>(&value)) return "<fun " + (*fn)->declaration->name.lexeme + ">";
    return "null";
}

namespace {
Flow Evaluator::executeStatement(const ast::Stmt& statement, Environment& env) {
    const auto& node = statement.node;
    if (auto fn = std::get_if<std::shared_ptr<const ast::Function>>(&node)) {
        env.defineFunction(*fn);
        return Flow::Normal;
    }
    if (auto ret = std::get_if<ast::Return>(&node)) {
        if (ret->value) result = evaluate(*ret->value, env);
        return Flow::Return;
    }
    if (std::holds_alternative<ast::Break>(node)) return Flow::Break;
    if (std::holds_alternative<ast::Continue>(node)) return Flow::Continue;
    if (auto block = std::get_if<ast::Block>(&node)) {
        Environment local(&env);
        return executeStatements(block->statements, local);
    } else if (auto decl = std::get_if<ast::Let>(&node)) {
        env.declare(decl->name, evaluate(*decl->initializer, env));
    } else if (auto print = std::get_if<ast::Print>(&node)) {
        output << display(evaluate(*print->expression, env)) << '\n';
    } else if (auto expr = std::get_if<ast::Expression>(&node)) {
        evaluate(*expr->expression, env);
    } else if (auto branch = std::get_if<ast::If>(&node)) {
        const auto& selected = truthy(evaluate(*branch->condition, env))
            ? branch->thenBranch : branch->elseBranch;
        if (selected) return executeStatement(*selected, env);
    } else if (auto loop = std::get_if<ast::While>(&node)) {
        while (truthy(evaluate(*loop->condition, env))) {
            const auto flow = executeStatement(*loop->body, env);
            if (flow == Flow::Return) return flow;
            if (flow == Flow::Break) break;
        }
    } else if (auto loop = std::get_if<ast::For>(&node)) {
        Environment local(&env);
        if (loop->initializer) executeStatement(*loop->initializer, local);
        while (!loop->condition || truthy(evaluate(*loop->condition, local))) {
            const auto flow = executeStatement(*loop->body, local);
            if (flow == Flow::Return) return flow;
            if (flow == Flow::Break) break;
            // A continue still runs the update before the next condition check.
            if (loop->update) evaluate(*loop->update, local);
        }
    }
    return Flow::Normal;
}

Flow Evaluator::executeStatements(const ast::Program& program, Environment& env) {
    for (const auto& statement : program) {
        auto flow = executeStatement(*statement, env);
        if (flow != Flow::Normal) return flow;
    }
    return Flow::Normal;
}
} // namespace

void execute(const ast::Program& program, Environment& env, std::ostream& output) {
    Evaluator{env, output}.executeStatements(program, env);
}
