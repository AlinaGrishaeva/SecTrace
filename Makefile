CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic
CXXFLAGS += $(shell pkg-config --cflags sfml-graphics)

LDLIBS = -lcrypto
LDLIBS += $(shell pkg-config --libs sfml-graphics)

SOURCES = main.cpp Event.cpp Auth.cpp EventStorage.cpp GUI.cpp GUI_Draw.cpp

TARGET = sectrace
TEST_TARGET = sectrace_tests
TEST_CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic

all: $(TARGET)

$(TARGET): $(SOURCES) Backup.cpp Backup.h GUI.h GUIHelpers.h Auth.h Event.h EventStorage.h
	$(CXX) $(CXXFLAGS) $(SOURCES) Backup.cpp -o $(TARGET) $(LDLIBS)

$(TEST_TARGET): Tests.cpp Event.cpp EventStorage.cpp Auth.cpp Backup.cpp Event.h EventStorage.h Auth.h Backup.h
	$(CXX) $(TEST_CXXFLAGS) Tests.cpp Event.cpp EventStorage.cpp Auth.cpp Backup.cpp -o $(TEST_TARGET) -lcrypto

test: $(TEST_TARGET)
	./$(TEST_TARGET)

clean:
	rm -f $(TARGET) $(TEST_TARGET)
	rm -rf test_data

.PHONY: all test clean
