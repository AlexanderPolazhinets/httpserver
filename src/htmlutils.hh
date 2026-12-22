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
    Html::If<T> hIf(bool cond, T arg)
    {
        return {cond, arg};
    }

    inline Html::SelfClose hSelfClose() { return {}; }
    inline Html::NoClose hNoClose() { return {}; }
    inline Html::Dump hDump(std::string &dst) { return {dst}; }
    inline Html::GetDump hGetDump() { return {}; }
}

