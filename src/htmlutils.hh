#pragma once

#include "html.hh"

namespace html
{
    inline Html hMany()
    {
        return Html();
    }

    inline Html hTag(std::string name)
    {
        return Html().wName(std::move(name));
    }

    inline Html hText(std::string text)
    {
        return Html().wText(std::move(text));
    }

    inline Html hRaw(std::string raw)
    {
        return Html().wRaw(std::move(raw));
    }

    inline Html::TextChild hTextChild(std::string_view text)
    {
        return {text};
    }

    inline Html::RawChild hRawChild(std::string_view raw)
    {
        return {raw};
    }

    inline Html::Attr hAttr(std::string_view name, std::string_view value)
    {
        return {name, value};
    }

    template<class T>
    std::optional<T> hIf(bool cond, T arg)
    {
        if (cond) {
            return {std::move(arg)};
        } else {
            return {};
        }
    }

    template<class T1, class T2>
    std::variant<T1, T2> hIfElse(bool cond, T1 arg1, T2 arg2)
    {
        if (cond) {
            return {std::move(arg1)};
        } else {
            return {std::move(arg2)};
        }
    }

    inline Html::SelfClose hSelfClose() { return {}; }
    inline Html::NoClose hNoClose() { return {}; }
    inline Html::Dump hDump(std::string &dst) { return {dst}; }
    inline Html::GetDump hGetDump() { return {}; }
}

// Unlike `hIf`, doesn't always evaluate the argument.
// Only evaluates if `cond` is true.
#define H_IF(cond, arg) (               \
    (cond)                              \
    ? std::optional<decltype((a))>{arg} \
    : std::optional<decltype((a))>{}    \
)

// Unlike `hIfElse`, doesn't always evaluate both arguments.
// Only evaluates the one that will be used.
#define H_IF_ELSE(cond, arg1, arg2) (                           \
    (cond)                                                      \
    ? std::variant<decltype((arg1)), decltype((arg2))>{arg1}    \
    : std::variant<decltype((arg1)), decltype((arg2))>{arg2}    \
)

