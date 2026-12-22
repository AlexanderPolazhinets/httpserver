#include "budgetserver.hh"
#include "common/args.hh"

int main(int argc, char **argv)
{
  BudgetServer bs;
  bs.init(Args(argc, argv, {{"p", "port"}, {"d", "dirpath"}}, {}));
  bs.exec();

  return 0;
}
