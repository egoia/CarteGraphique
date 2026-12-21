CXX ?= g++
GKIT_DIR ?= ../gkit2light
GKIT_ROOT := $(abspath $(GKIT_DIR))

TARGET := tp
GKIT_LIB := $(GKIT_ROOT)/bin/libgkit.a
CPPFLAGS += -I$(GKIT_ROOT)/src/gKit
CXXFLAGS ?= -std=c++14
LDLIBS += -lSDL2 -lGL

.PHONY: all gkit run clean

all: $(TARGET)

gkit:
	$(MAKE) -C "$(GKIT_ROOT)" gkit

$(TARGET): tp.cpp $(GKIT_LIB)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) -o "$@" "$<" "$(GKIT_LIB)" $(LDLIBS)

$(GKIT_LIB):
	$(MAKE) -C "$(GKIT_ROOT)" gkit

run: $(TARGET)
	cd "$(GKIT_ROOT)" && "$(CURDIR)/$(TARGET)"

clean:
	rm -f "$(TARGET)"
