CXX := clang++
CXXFLAGS := -std=c++23
CPPFLAGS := -MMD -MP

TARGETS := test_imgbrd test_budgetserver
UNITS_test_imgbrd := test_imgbrd imgbrd serverloop tcplistener taskpool http html common/args
LDFLAGS_test_imgbrd := -lpthread
UNITS_test_budgetserver := test_budgetserver budgetserver budget serverloop tcplistener taskpool http html common/args
LDFLAGS_test_budgetserver := -lpthread

include Makefile.template
