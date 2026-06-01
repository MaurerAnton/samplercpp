CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -pthread
TARGET := samplercpp
SRCDIR := src; OBJDIR := build
SRCS := $(SRCDIR)/main.cpp; OBJS := $(OBJDIR)/main.o
all: $(TARGET)
$(TARGET): $(OBJS); $(CXX) $(CXXFLAGS) -o $@ $^
$(OBJDIR)/%.o: $(SRCDIR)/%.cpp | $(OBJDIR); $(CXX) $(CXXFLAGS) -I$(SRCDIR) -c $< -o $@
$(OBJDIR):; mkdir -p $(OBJDIR)
clean:; rm -rf $(OBJDIR) $(TARGET)
