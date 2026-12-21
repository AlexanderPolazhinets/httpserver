#pragma once

#include "htmlutils.hh"

namespace
{
    Html makePage(std::string title, Html body)
    {
        using namespace html;

        return
            hTag("html")
            .wAttr("lang", "en")
            << (hTag("head")
                << hTag("meta")
                    .wAttr("charset", "utf-8")
                << (hTag("title")
                    << hText(title)))
            << (hTag("body")
                << body.move());
    }
}
