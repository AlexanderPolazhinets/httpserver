#include "html.hh"

namespace
{
    struct CharCounter {
        size_t n;
        CharCounter &operator<<(std::string_view s) {
            n += s.size();
            return *this;
        }
        CharCounter &operator<<(char c) {
            n += 1;
            return *this;
        }
    };

    struct StrAppender {
        std::string &dst;
        StrAppender &operator<<(std::string_view s) {
            dst += s;
            return *this;
        }
        StrAppender &operator<<(char c) {
            dst += c;
            return *this;
        }
    };

    template<class Out>
    void escapeStr(Out &&out, std::string_view str)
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

    template<class Out>
    void dumpAttr(Out &&out, std::string_view name, std::string_view value)
    {
        out << ' ' << name;
        if (!value.empty()) {
            out << "=\"";
            escapeStr(out, value);
            out << '\"';
        }
    }
}

struct Html::Impl
{
    enum class Type { Many, Tag, Text, Raw };
    enum class TagType { Pair, SelfClose, NoClose };

    template<class Out>
    void dump(Out &&out) const
    {
        switch (type_) {
            case Type::Many:
                out << children_;
            break;
            case Type::Tag:
                out << '<' << str_ << attrs_;
                switch (tagType_) {
                    case TagType::Pair:
                        out << '>';
                        if (!children_.empty()) {
                            out << '\n' << children_;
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

    void addAttr(std::string_view name, std::string_view value)
    {
        CharCounter counter = {.n = 0};
        dumpAttr(counter, name, value);
        attrs_.reserve(attrs_.size() + counter.n);

        StrAppender appender = {.dst = attrs_};
        dumpAttr(appender, name, value);
    }

    void addChild(const Impl &child)
    {
        CharCounter counter = {.n = 0};
        child.dump(counter);
        children_.reserve(children_.size() + counter.n);

        StrAppender appender = {.dst = children_};
        child.dump(appender);
    }

    Type type_ = Type::Many;
    TagType tagType_ = TagType::Pair;

    std::string str_;
    std::string attrs_;
    std::string children_;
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

void Html::addAttr(std::string_view name, std::string_view value)
{
    impl_->addAttr(name, value);
}

void Html::addChild(const Html &child)
{
    impl_->addChild(*child.impl_);
}

void Html::selfClose()
{
    impl_->tagType_ = Impl::TagType::SelfClose;
}

void Html::noClose()
{
    impl_->tagType_ = Impl::TagType::NoClose;
}

std::string Html::dump() const
{
    CharCounter counter = {.n = 0};
    counter << "<!DOCTYPE html>\n";
    impl_->dump(counter);

    std::string res;
    res.reserve(counter.n);

    StrAppender appender = {.dst = res};
    appender << "<!DOCTYPE html>\n";
    impl_->dump(appender);

    return res;
}
