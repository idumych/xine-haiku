# xine (native Haiku player). Haiku/Renku for now; other platforms come with onboarding.
#   make            the app
#   make test       host checks of the portable core (any OS)
XINE_PREFIX ?= $(HOME)/xine-sys
CXX ?= g++
override CXXFLAGS += -std=c++17 -O2 -Wall
APP := xine

CORE := src/skin.cpp src/runtime.cpp src/playlist.cpp src/filters.cpp
HAIKU_SRC := $(CORE) src/SkinPainter.cpp src/SkinView.cpp src/PanelWindow.cpp \
	src/SkinList.cpp src/PlaylistWindow.cpp src/ControlWindows.cpp src/MrlWindow.cpp src/SetupWindow.cpp src/EventSender.cpp src/Keys.cpp src/VideoWindow.cpp src/Player.cpp src/App.cpp

$(APP): $(HAIKU_SRC) src/*.h
	$(CXX) $(CXXFLAGS) -I$(XINE_PREFIX)/include $(HAIKU_SRC) -o $@ \
		-L$(XINE_PREFIX)/lib -lxine -lbe -ltracker -ltranslation $(LDFLAGS)

build/skin_test: src/skin.cpp test/skin_test.cpp src/skin.h
	@mkdir -p build
	$(CXX) $(CXXFLAGS) src/skin.cpp test/skin_test.cpp -o $@
build/runtime_test: src/runtime.cpp test/runtime_test.cpp src/runtime.h
	@mkdir -p build
	$(CXX) $(CXXFLAGS) src/runtime.cpp test/runtime_test.cpp -o $@

build/playlist_test: src/playlist.cpp test/playlist_test.cpp src/playlist.h
	@mkdir -p build
	$(CXX) $(CXXFLAGS) src/playlist.cpp test/playlist_test.cpp -o $@

build/filters_test: src/filters.cpp test/filters_test.cpp src/filters.h
	@mkdir -p build
	$(CXX) $(CXXFLAGS) src/filters.cpp test/filters_test.cpp -o $@

SKIN ?= data/skins/xinetic
test: build/skin_test build/runtime_test build/playlist_test build/filters_test
	build/skin_test $(SKIN)
	build/runtime_test
	build/playlist_test
	build/filters_test

clean:
	rm -rf build $(APP)

.PHONY: test clean
