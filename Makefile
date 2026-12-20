CXX = clang++
TARGET = TEexp
SOURCE = main.cpp

PREFIX ?= /usr/local
BINDIR = $(PREFIX)/bin

CPPFLAGS += -D_DEFAULT_SOURCE
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -Wpedantic
LDLIBS = -lncursesw

.PHONY: all clean install uninstall debug

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SOURCE) -o $(TARGET) $(LDFLAGS) $(LDLIBS)

install: $(TARGET)
	install -d $(DESTDIR)$(BINDIR)
	install -m 755 $(TARGET) $(DESTDIR)$(BINDIR)/$(TARGET)
	ln -sf $(TARGET) $(DESTDIR)$(BINDIR)/teexp

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/$(TARGET)
	rm -f $(DESTDIR)$(BINDIR)/teexp

debug: CXXFLAGS = -std=c++17 -O0 -g -Wall -Wextra -Wpedantic
debug: clean all

clean:
	rm -f $(TARGET)
