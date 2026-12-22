#pragma once

#include <memory>

class Args;

class BudgetServer
{
public:
    BudgetServer();
    ~BudgetServer();

    void init(const Args &args);
    void exec();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

