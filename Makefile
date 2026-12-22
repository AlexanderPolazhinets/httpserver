CXX := clang++
CXXFLAGS := -std=c++20
CPPFLAGS := -MMD -MP

TARGETS := test_imgbrd
UNITS_test_imgbrd := test_imgbrd imgbrd serverloop tcplistener taskpool http html common/args
LDFLAGS_test_imgbrd := -lpthread

include Makefile.template
