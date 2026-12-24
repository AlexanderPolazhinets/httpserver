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

    template<class T, class E>
    Html::IfElse<T, E> hIfElse(bool cond, T thenArg, E elseArg)
    {
        return {cond, std::move(thenArg), std::move(elseArg)};
    }

    template<class T>
    Html::IfElse<T, Html::Nop> hIf(bool cond, T thenArg)
    {
        return {cond, std::move(thenArg), {}};
    }

    inline Html::SelfClose hSelfClose() { return {}; }
    inline Html::NoClose hNoClose() { return {}; }
    inline Html::Nop hNop() { return {}; }
    inline Html::Dump hDump(std::string &dst) { return {dst}; }
    inline Html::GetDump hGetDump() { return {}; }
}

// Unlike `hIfElse`, doesn't always evaluate both arguments.
// Only evaluates the one that will be used. Both types must be default constructible.
#define H_IF_ELSE(_cond, a, b) (                                                \
    (_cond)                                                                     \
    ? Html::IfElse<decltype((a)), decltype((b))>{.cond = true, .thenArg = a}    \
    : Html::IfElse<decltype((a)), decltype((b))>{.cond = false, .elseArg = b}   \
)

// Unlike `hIf`, doesn't always evaluate the argument.
// Only evaluates if `cond` is true. The type must be default constructible.
#define H_IF(_cond, a) {                                                    \
    (_cond)                                                                 \
    ? Html::IfElse<decltype((a)), Html::Nop>{.cond = true, .thenArg = a}    \
    : Html::IfElse<decltype((a)), Html::Nop>{.cond = false}                 \
}

