#pragma once

#include <fstream>
#include <string>
#include <vector>
#include <span>
#include <map>
#include <optional>
#include <cstdint>

struct AmountPair {
    int actual;
    int expected;

    AmountPair()
        : actual(0)
        , expected(0)
    {
    }

    AmountPair &operator+=(const AmountPair &other) {
        actual += other.actual;
        expected += other.expected;
        return *this;
    }
    AmountPair &operator-=(const AmountPair &other) {
        actual -= other.actual;
        expected -= other.expected;
        return *this;
    }
    AmountPair &operator*=(int mul) {
        actual *= mul;
        expected *= mul;
        return *this;
    }
    AmountPair &operator/=(int div) {
        actual /= div;
        expected /= div;
        return *this;
    }
};

class Budget {
public:
    struct Line {
        struct Value {
            AmountPair amount;
            bool updated;
            bool has_expected;
            bool expected_is_const;
            bool is_assigned_from_var;

            Value()
                : updated(false)
                , has_expected(false)
                , expected_is_const(false)
                , is_assigned_from_var(false)
            {
            }

            void update(AmountPair new_amount)
            {
                if (amount.actual != new_amount.actual) {
                    amount.actual = new_amount.actual;
                    updated = true;
                }
                if (has_expected && !expected_is_const && amount.expected != new_amount.expected) {
                    amount.expected = new_amount.expected;
                    updated = true;
                }
            }
        };
        std::optional<Value> value;
        std::string_view source;
        uint16_t depth;
        uint16_t remaining_substr_pos;
        uint16_t numChildLines;
        bool isAssignmentToVar;

        Line()
            : depth(0)
            , remaining_substr_pos(0)
            , numChildLines(0)
            , isAssignmentToVar(false)
        {
        }

        Line(std::string_view s)
            : source(s)
            , depth(0)
            , remaining_substr_pos(0)
            , numChildLines(0)
            , isAssignmentToVar(false)
        {
        }

        std::string_view remaining() const
        {
            return source.substr(remaining_substr_pos);
        }

        std::span<const Line> childLines() const
        {
            return std::span<const Line>(this + 1, numChildLines);
        }
    };

    struct SkipChildren {
        struct Iterator {
            struct End {};

            std::span<const Line>::iterator it_, end_;

            Iterator(std::span<const Line> lines)
                : it_(lines.begin())
                , end_(lines.end())
            {
            }

            const Line &operator*() {
                return *it_;
            }
            Iterator &operator++() {
                it_ += 1 + it_->numChildLines;
                return *this;
            }
            bool operator!=(End) {
                return it_ != end_;
            }
        };

        std::span<const Line> lines_;

        SkipChildren(std::span<const Line> lines)
            : lines_(lines)
        {
        }

        Iterator begin() {
            return Iterator(lines_);
        }
        Iterator::End end() {
            return {};
        }
    };

    void loadFromFile(std::istream &file);
    void processLines();

    std::span<const Line> lines() { return lines_; }

    operator bool() const { return loaded_; }
    
private:
    struct AssignmentToVar {
        enum class Op {
            Assign, Add, Subtract
        };
        std::string_view name;
        Op op;

        static std::optional<AssignmentToVar> parse(std::string_view line);
    };

    void processAssignmentToVar(const AssignmentToVar &assignToVar, AmountPair amount);
    size_t processChildLines(Line &parent_line, std::span<Line> lines);
    void processValue(Line &line);
    std::optional<AmountPair> processAssignmentFromVar(std::string_view src);

private:
    std::string buf_;
    std::vector<Line> lines_;
    std::map<std::string_view, AmountPair> vars_;
    bool loaded_ = false;
};
