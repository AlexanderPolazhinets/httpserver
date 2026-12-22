#pragma once

#include <vector>
#include <string>
#include <memory>
#include <functional>
#include "common/classutils.hh"

class Html : public EnableMoveGetter<Html>
{
public:
    Html();
    ~Html();

    Html(Html &&);
    Html &operator=(Html &&);

    Html(const Html &);
    Html &operator=(const Html &);

    void setRawHtml(std::string raw);
    void setText(std::string text);
    void setName(std::string name);
    void addAttr(std::string_view name, std::string_view value);
    void addChild(const Html &child);
    void addRawChild(std::string_view raw);
    void addTextChild(std::string_view text);

    void apply(const std::function<void(Html&)> &fn) {
        fn(*this);
    }

    template<class T>
    void applyArg(const std::function<void(Html&, T)> &fn, T arg) {
        fn(*this, arg);
    }
    template<class T>
    Html &wApplyArg(const std::function<void(Html&, T)> &fn, T arg) & {
        fn(*this, arg);
        return *this;
    }
    template<class T>
    Html &&wApplyArg(const std::function<void(Html&, T)> &fn, T arg) && {
        fn(*this, arg);
        return std::move(*this);
    }

    void selfClose();
    void noClose();

    std::string getDump() const;
    void dump(std::string &dst) const;

    CHAIN_METHOD_AUTO(wRaw, setRawHtml);
    CHAIN_METHOD_AUTO(wText, setText);
    CHAIN_METHOD_AUTO(wName, setName);
    CHAIN_METHOD_AUTO(wAttr, addAttr);
    CHAIN_METHOD_AUTO(wChild, addChild);
    CHAIN_METHOD_AUTO(wRawChild, addRawChild);
    CHAIN_METHOD_AUTO(wTextChild, addTextChild);
    CHAIN_METHOD_AUTO(wApply, apply);
    CHAIN_METHOD_AUTO(wSelfClose, selfClose);
    CHAIN_METHOD_AUTO(wNoClose, noClose);

    struct Attr { std::string_view name, value; };
    void addAttr(Attr attr) { addAttr(attr.name, attr.value); }
    CHAIN_METHOD_FOR_TYPE_AUTO(operator<<, addAttr, Attr);

    struct RawChild { std::string_view src; };
    void addRawChild(RawChild raw) { addRawChild(raw.src); }

    struct TextChild { std::string_view src; };
    void addTextChild(TextChild text) { addTextChild(text.src); }

    CHAIN_METHOD_FOR_TYPE_AUTO(operator<<, addChild, Html);
    CHAIN_METHOD_FOR_TYPE_AUTO(operator<<, addRawChild, RawChild);
    CHAIN_METHOD_FOR_TYPE_AUTO(operator<<, addTextChild, TextChild);

    CHAIN_METHOD_FOR_TYPE_AUTO(operator<<, apply, std::function<void(Html&)>);

    template<class T>
    struct If { bool cond; T arg; };
    template<class T>
    Html &operator<<(If<T> ifArg) & {
        if (ifArg.cond) {
            return *this << ifArg.arg;
        } else {
            return *this;
        }
    }
    template<class T>
    Html &&operator<<(If<T> ifArg) && {
        if (ifArg.cond) {
            return std::move(*this << ifArg.arg);
        } else {
            return std::move(*this);
        }
    }

    CHAIN_METHOD_FOR_TYPE_NO_ARG_AUTO(operator<<, selfClose, SelfClose);
    CHAIN_METHOD_FOR_TYPE_NO_ARG_AUTO(operator<<, noClose, NoClose);

    struct Dump { std::string &dst; };
    void dump(Dump dst) { dump(dst.dst); }
    CHAIN_METHOD_FOR_TYPE_AUTO(operator<<, dump, Dump);

    struct GetDump {};
    std::string operator<<(GetDump) const { return getDump(); }

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

