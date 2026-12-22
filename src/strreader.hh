#pragma once

#include <string>

class StrReader
{
public:
    StrReader(std::string_view str)
        : str_(str)
        , pos_(0)
    {
    }

    size_t tell() const
    {
        return pos_;
    }

    operator bool() const
    {
        return pos_ < str_.size();
    }

    char viewc() const
    {
        return str_[pos_];
    }

    std::string_view view() const
    {
        return str_.substr(pos_);
    }

    std::string_view viewN(size_t n)
    {
        return str_.substr(pos_, n);
    }

    std::string_view viewUntilFirstOf(std::string_view delim) const
    {
        auto pos1 = str_.find_first_of(delim, pos_);
        if (pos1 == std::string_view::npos) {
            pos1 = str_.size();
        }

        return str_.substr(pos_, pos1 - pos_);
    }

    std::string_view viewUntilFirstNotOf(std::string_view delim) const
    {
        auto pos1 = str_.find_first_not_of(delim, pos_);
        if (pos1 == std::string_view::npos) {
            pos1 = str_.size();
        }

        return str_.substr(pos_, pos1 - pos_);
    }

    void seek(size_t pos)
    {
        pos_ = pos;
    }

    char getc()
    {
        return str_[pos_++];
    }

    void ungetc()
    {
        if (pos_ > 0) {
            pos_--;
        }
    }

    bool getcIf(char ch)
    {
        if (str_[pos_] == ch) {
            pos_++;
            return true;
        }
        return false;
    }

    std::string_view get()
    {
        auto ret = view();
        pos_ += ret.size();

        return ret;
    }

    std::string_view getN(size_t n)
    {
        auto ret = viewN(n);
        pos_ += ret.size();

        return ret;
    }

    std::string_view getUntilFirstOf(std::string_view delim)
    {
        auto ret = viewUntilFirstOf(delim);
        pos_ += ret.size();

        return ret;
    }

    std::string_view getUntilFirstNotOf(std::string_view delim)
    {
        auto ret = viewUntilFirstNotOf(delim);
        pos_ += ret.size();

        return ret;
    }

private:
    std::string_view str_;
    size_t pos_;
};

