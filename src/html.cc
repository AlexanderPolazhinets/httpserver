#include "html.hh"
#include "common/count_reserve_append.hh"

namespace
{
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
        countReserveAppend(attrs_, [&](auto &&out){
            out << ' ' << name;
            if (!value.empty()) {
                out << "=\"";
                escapeStr(out, value);
                out << '\"';
            }
        });
    }

    void addChild(const Impl &child)
    {
        countReserveAppend(children_, [&](auto &&out){
            child.dump(out);
        });
    }

    void addRawChild(std::string_view raw)
    {
        countReserveAppend(children_, [&](auto &&out){
            out << raw << '\n';
        });
    }

    void addTextChild(std::string_view text)
    {
        countReserveAppend(children_, [&](auto &&out){
            escapeStr(out, text);
            out << '\n';
        });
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

void Html::addRawChild(std::string_view raw)
{
    impl_->addRawChild(raw);
}

void Html::addTextChild(std::string_view text)
{
    impl_->addTextChild(text);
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
    std::string res;

    countReserveAppend(res, [&](auto &&out){
        out << "<!DOCTYPE html>\n";
        impl_->dump(out);
    });

    return res;
}
