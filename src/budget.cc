#include "budget.hh"
#include "strreader.hh"
#include <iostream>
#include <algorithm>

namespace
{
    template<class K, class V, class C>
    V *mapFindOrNull(std::map<K, V, C> &m, const K& k)
    {
        if (auto it = m.find(k); it != m.end()) {
            return &it->second;
        }
        return nullptr;
    }
}

void Budget::loadFromFile(std::istream &file)
{
    file.seekg(0, std::ios::end);
    buf_.resize(file.tellg());
    file.seekg(0, std::ios::beg);
    file.read(&buf_[0], buf_.size());

    auto src = std::string_view(buf_);
    if (auto lines_count = std::count(src.begin(), src.end(), '\n')) {
        lines_.reserve(lines_count);
        while (true) {
            auto eol = src.find('\n');
            if (eol == std::string_view::npos) {
                break;
            }
            lines_.emplace_back(src.substr(0, eol));
            src.remove_prefix(eol + 1);
        }
    }

    loaded_ = true;
}

namespace
{
    bool isVarName(std::string_view str)
    {
        if (str.empty()) {
            return false;
        }
        if (auto ch = str[0];
            !(('A' <= ch && ch <= 'Z')
              || ('a' <= ch && ch <= 'z')
              || (ch == '_')))
        {
            return false;
        }
        for (auto ch : str.substr(1)) {
            if (!(('A' <= ch && ch <= 'Z')
                  || ('a' <= ch && ch <= 'z')
                  || (ch == '_')
                  || ('0' <= ch && ch <= '9')))
            {
                return false;
            }
        }
        return true;
    }
}

std::optional<Budget::AssignmentToVar> Budget::AssignmentToVar::parse(std::string_view line)
{
    if (line.size() >= 3 && line.front() == '$' && line.back() == '=') {
        auto varname = line.substr(1, line.size() - 2);
        auto op = Op::Assign;
        if (varname.back() == '+') {
            op = Op::Add;
            varname.remove_suffix(1);
        } else if (varname.back() == '-') {
            op = Op::Subtract;
            varname.remove_suffix(1);
        }
        if (isVarName(varname)) {
            return {AssignmentToVar{.name = varname, .op = op}};
        }
    }
    return {};
}

void Budget::processAssignmentToVar(const AssignmentToVar &assignToVar, AmountPair amount)
{
    auto &var = vars_[assignToVar.name];
    switch (assignToVar.op) {
        case AssignmentToVar::Op::Assign:
            var = amount;
        break;
        case AssignmentToVar::Op::Add:
            var += amount;
        break;
        case AssignmentToVar::Op::Subtract:
            var -= amount;
        break;
    }
}

namespace
{
    int charToSign(char ch)
    {
        if (ch == '-') {
            return -1;
        }
        if (ch == '+') {
            return 1;
        }
        return 0;
    }
    
    constexpr bool isDigit(char c)
    {
        return '0' <= c && c <= '9';
    }

    constexpr int toDigit(char c)
    {
        return c - '0';
    }

    constexpr bool isAmount(char c)
    {
        return isDigit(c) || c == '?';
    }

    std::optional<int> parseNumber(StrReader &ss)
    {
        if (ss && isDigit(ss.viewc())) {
            int ret = 0;
            do {
                ret = ret * 10 + toDigit(ss.getc());
            } while (ss && isDigit(ss.viewc()));

            return {ret};
        }
        return {};
    }

    std::optional<int> parseAmount(StrReader &ss)
    {
        if (auto n = parseNumber(ss)) {
            if (auto fs = ss.viewN(3); fs.size() == 3 && fs[0] == '.' && isDigit(fs[1]) && isDigit(fs[2])) {
                ss.getN(3);
                return {*n * 100 + toDigit(fs[1]) * 10 + toDigit(fs[2])};
            } else {
                return {*n * 100};
            }
        }
        if (ss && ss.getcIf('?')) {
            return {0};
        }
        return {};
    }
}

void Budget::processValue(Line &line)
{
    auto ss = StrReader(line.remaining());
    if (!ss) {
        return;
    }
    int sign_actual = charToSign(ss.getc());
    if (sign_actual == 0) {
        sign_actual = 1;
        ss.ungetc();
    }
    if (auto amount_actual = parseAmount(ss)) {
        auto &value = line.value.emplace();
        value.amount.actual = *amount_actual * sign_actual;

        auto pos = ss.tell();
        if (ss.getcIf('/')) {
            auto expected_is_const = ss.getcIf('_');
            int sign_expected = charToSign(ss.getc());
            if (sign_expected == 0) {
                sign_expected = sign_actual;
                ss.ungetc();
            }
            if (auto amount_expected = parseAmount(ss)) {
                value.amount.expected = *amount_expected * sign_expected;
                value.has_expected = true;
                value.expected_is_const = expected_is_const;
            } else {
                ss.seek(pos);
            }
        }

        if (auto assigned_value = processAssignmentFromVar(ss.view())) {
            value.update(*assigned_value);
            value.is_assigned_from_var = true;
        }

        if (!value.has_expected) {
            value.amount.expected = value.amount.actual;
        }
    }
    line.remaining_substr_pos += ss.tell();
}

std::optional<AmountPair> Budget::processAssignmentFromVar(std::string_view src)
{
    if (!src.starts_with(" =")) {
        return {};
    }
    src.remove_prefix(1);
    auto assignment = src.substr(0, src.find(' '));

    AmountPair sum;
    for (auto ss = StrReader(assignment); ss;) {
        auto op = ss.getc();
        auto item = ss.getUntilFirstOf("+-");
        if (item.empty()) {
            continue;
        }
        int sign = (op == '-') ? -1 : 1;
        auto ss_item = StrReader(item);
        auto varname = ss_item.getUntilFirstOf("*/");
        if (auto *var = mapFindOrNull(vars_, varname)) {
            auto amount = *var;
            amount *= sign;
            if (ss_item) {
                auto op = ss_item.getc();
                auto op_rval = parseNumber(ss_item);
                if (!op_rval || ss_item) {
                    std::cerr << "A number and nothing else is expected after '" << op << "'!\n" << src << '\n';
                    exit(-1);
                }
                if (op == '*') {
                    amount *= *op_rval;
                } else {
                    amount /= *op_rval;
                }
            }
            sum += amount;
        } else {
            std::cerr << "Var '" << varname << "' doesn't exist!\n" << src << '\n';
            exit(-1);
        }
    }
    return {sum};
}

size_t Budget::processChildLines(Line &parent_line, std::span<Line> lines)
{
    size_t i = 0;
    AmountPair sum = {};

    std::optional<AssignmentToVar> currentAssignToVar;

    for (; i < lines.size(); ++i) {
        auto &line = lines[i];
        auto depth = line.source.find_first_not_of('\t');
        if (depth != parent_line.depth + 1) {
            break;
        }
        line.depth = line.remaining_substr_pos = depth;

        if (auto assignToVar = AssignmentToVar::parse(line.remaining())) {
            line.isAssignmentToVar = true;
            currentAssignToVar = assignToVar;
            continue;
        }

        processValue(line);
        if (!line.value) {
            break;
        }
        auto &value = *line.value;

        if (!value.is_assigned_from_var) {
            i += processChildLines(line, lines.subspan(i+1));
        }
        if (currentAssignToVar) {
            processAssignmentToVar(*currentAssignToVar, value.amount);
            currentAssignToVar.reset();
        }
        sum += value.amount;
    }

    if (i > 0) {
        parent_line.value->update(sum);
        parent_line.numChildLines = i;
    }

    return i;
}

void Budget::processLines()
{
    std::optional<AssignmentToVar> currentAssignToVar;

    for (size_t i = 0; i < lines_.size(); ++i) {
        auto &line = lines_[i];
        auto depth = line.source.find_first_not_of('\t');
        if (depth == std::string_view::npos) {
            continue;
        }
        line.depth = line.remaining_substr_pos = depth;

        if (auto assignToVar = AssignmentToVar::parse(line.remaining())) {
            line.isAssignmentToVar = true;
            currentAssignToVar = assignToVar;
            continue;
        }

        processValue(line);

        if (auto &value = line.value) {
            if (!value->is_assigned_from_var) {
                i += processChildLines(line, std::span(lines_).subspan(i+1));
            }
            if (currentAssignToVar) {
                processAssignmentToVar(*currentAssignToVar, value->amount);
                currentAssignToVar.reset();
            }
        }
    }
}
