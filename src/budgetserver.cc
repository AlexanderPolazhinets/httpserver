#include "budgetserver.hh"
#include "budget.hh"
#include "serverloop.hh"
#include "html.hh"
#include "htmlutils.hh"
#include "pageutils.hh"
#include "common/args.hh"

#include <filesystem>
#include <cctype>

namespace fs = std::filesystem;
using namespace html;

namespace
{
    Http::Response makeContent(int code, std::string content)
    {
        return Http::Response(code)
            .wHeader("content-type", "text/html")
            .wBody(std::move(content));
    }

    bool isValidFilename(std::string_view name)
    {
        return name.size() == 5 && name[0] == 'n' && isdigit(name[1]) && isdigit(name[2]) && isdigit(name[3]) && isdigit(name[4]);
    }
}

struct BudgetServer::Impl
{
    ServerLoop serverLoop_;
    int port_ = 80;
    std::string dirpath_;
    std::map<std::string, Budget> budgets_;

    void init(const Args &args);
    void exec();

    using Handler = Http::Response (Impl::*)(const Http::Request &, std::string_view);
    void setHandler(Http::Method method, std::string uri, Handler handler);

    Http::Response handleGet(const Http::Request &req, std::string_view subURI);
};

void BudgetServer::Impl::init(const Args &args)
{
    port_ = args.getIntO("port").value_or(80);
    dirpath_ = args.getStr("dirpath");

    {
        using M = Http::Method;
        setHandler(M::Get, "/", &Impl::handleGet);
    }

    ServerLoop::initSignalHandling();
}

void BudgetServer::Impl::exec()
{
    serverLoop_.exec(port_, 0);
}

void BudgetServer::Impl::setHandler(Http::Method method, std::string uri, Handler handler)
{
    auto lenBaseURI = uri.size();
    serverLoop_.setHandler(method, std::move(uri),
        [this, handler, lenBaseURI](const auto &req) {
            return ((*this).*handler)(req, req.uri().substr(lenBaseURI)); });
}

Http::Response BudgetServer::Impl::handleGet(const Http::Request &req, std::string_view subURI)
{
    if (subURI.empty()) {
        return makeContent(200,
            makePage("budget",
                hMany()
                << [&](auto &h) {
                    for (const auto &entry : fs::directory_iterator(dirpath_)) {
                        if (entry.is_regular_file()) {
                            if (auto name = std::string(entry.path().filename()); isValidFilename(name)) {
                                h << (hTag("p")
                                    << hTag("a").wAttr("href", name).wTextChild(name)); } } } }
            ).getDump()
        );
    }

    if (isValidFilename(subURI)) {
        auto filename = std::string(subURI);
        auto &budget = budgets_[std::string(subURI)];
        if (!budget) {
            {
                auto file = std::ifstream(dirpath_ + filename);
                budget.loadFromFile(file);
            }
            budget.processLines();
        }
        return makeContent(200,
            makePage("budget",
                hMany().wApplyArg<std::span<const Budget::Line>>(
                    [](this auto self, Html &h, std::span<const Budget::Line> lines) -> void {
                        for (const auto &line : Budget::SkipChildren(lines)) {
                            if (line.numChildLines != 0) {
                                h << (hTag("details")
                                    << (hTag("summary")
                                        << hTextChild(line.source))
                                    << hTag("section")
                                        .wAttr("style", "margin-left: 40px;")
                                        .wApplyArg<std::span<const Budget::Line>>(self, line.childLines()));
                            } else {
                                h << (hTag("div")
                                    << hIf(line.isAssignmentToVar, hAttr("style", "color: blue;"))
                                    << hTextChild(line.source));
                            }
                        }
                    },
                    budget.lines()
                )
            ).getDump()
        );
    }

    return Http::Response(404);
}

BudgetServer::BudgetServer()
{
}

BudgetServer::~BudgetServer()
{
}

void BudgetServer::init(const Args &args)
{
    impl_.reset(new Impl);
    impl_->init(args);
}

void BudgetServer::exec()
{
    impl_->exec();
}
