#include "html.hh"
#include <iterator>
#include <sstream>
#include <iostream>

namespace
{
    template<class Out>
    void escapeStr(Out &out, std::string_view str)
    {
        for (auto ch : str) {
            switch (ch) {
                case '<':  out << "&lt;"; break;
                case '>':  out << "&gt;"; break;
                case '&':  out << "&amp;"; break;
                case '"':  out << "&quot;"; break;
                case '\\': out << "&bsol;"; break;
                default:   out << ch; break;
            }
        }
    }
}

struct Html::Impl
{
    enum class Type { Many, Tag, Text, Raw };
    enum class TagType { Pair, SelfClose, NoClose };

    template<class Out>
    void dump(Out &out)
    {
        switch (type_) {
            case Type::Many:
                for (auto &child : children_) {
                    child.impl_->dump(out);
                }
            break;
            case Type::Tag:
                out << '<' << str_;
                for (auto &[name, value] : attribs_) {
                    out << ' ' << name;
                    if (!value.empty()) {
                        out << "=\"";
                        escapeStr(out, value);
                        out << '\"';
                    }
                }
                switch (tagType_) {
                    case TagType::Pair:
                        out << '>';
                        if (!children_.empty()) {
                            out << '\n';
                            for (auto &child : children_) {
                                child.impl_->dump(out);
                            }
                        }
                        out << "</" << str_ << ">\n";
                    break;
                    case TagType::SelfClose:
                        out << "/>\n";
                    break;
                    case TagType::NoClose:
                        out << ">\n";
                    break;
                }
            break;
            case Type::Text:
                escapeStr(out, str_);
                out << '\n';
            break;
            case Type::Raw:
                out << str_ << '\n';
            break;
        }
    }

    Type type_ = Type::Many;
    TagType tagType_ = TagType::Pair;

    std::string str_;
    std::vector<std::pair<std::string, std::string>> attribs_;
    std::vector<Html> children_;
};

Html::Html()
{
    impl_ = std::make_unique<Impl>();
}

Html::~Html()
{
}

Html::Html(Html &&other)
{
    impl_ = std::move(other.impl_);
}

Html &Html::operator=(Html &&other)
{
    impl_ = std::move(other.impl_);
    return *this;
}

Html::Html(const Html &other)
{
    impl_ = std::make_unique<Impl>(*other.impl_);
}

Html &Html::operator=(const Html &other)
{
    *impl_ = *other.impl_;
    return *this;
}

void Html::setRawHtml(std::string raw)
{
    impl_->type_ = Impl::Type::Raw;
    impl_->str_ = std::move(raw);
}

void Html::setText(std::string text)
{
    impl_->type_ = Impl::Type::Text;
    impl_->str_ = std::move(text);
}

void Html::setName(std::string name)
{
    impl_->type_ = Impl::Type::Tag;
    impl_->str_ = std::move(name);
}

void Html::addAttr(std::string name, std::string value)
{
    impl_->attribs_.emplace_back(std::move(name), std::move(value));
}

void Html::addChild(Html child)
{
    impl_->children_.emplace_back(std::move(child));
}

void Html::selfClose()
{
    impl_->tagType_ = Impl::TagType::SelfClose;
}

void Html::noClose()
{
    impl_->tagType_ = Impl::TagType::NoClose;
}

std::string Html::dump()
{
    struct Counter {
        size_t n;
        Counter &operator<<(std::string_view s) {
            n += s.size();
            return *this;
        }
        Counter &operator<<(char c) {
            n += 1;
            return *this;
        }
    };
    struct Appender {
        std::string &dst;
        Appender &operator<<(std::string_view s) {
            dst += s;
            return *this;
        }
        Appender &operator<<(char c) {
            dst += c;
            return *this;
        }
    };

    Counter counter = {.n = 0};
    counter << "<!DOCTYPE html>\n";
    impl_->dump(counter);

    std::string res;
    res.reserve(counter.n);

    Appender appender = {.dst = res};
    appender << "<!DOCTYPE html>\n";
    impl_->dump(appender);

    return res;
}
