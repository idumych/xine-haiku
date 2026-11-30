# xine (native Haiku player). Haiku/Renku for now; other platforms come with onboarding.
#   make            the app
#   make test       host checks of the portable core (any OS)
# xine-lib through pkg-config: the xine_lib_devel package, or a build of your own
# (PKG_CONFIG_PATH=$HOME/xine-sys/lib/pkgconfig)
XINE_CFLAGS ?= $(shell pkg-config --cflags libxine 2>/dev/null)
XINE_LIBS ?= $(shell pkg-config --libs libxine 2>/dev/null || echo -lxine)
CXX ?= g++
override CXXFLAGS += -std=c++17 -O2 -Wall
APP := xine

CORE := src/skin.cpp src/runtime.cpp src/playlist.cpp src/filters.cpp src/geometry.cpp
HAIKU_SRC := $(CORE) src/SkinPainter.cpp src/SkinView.cpp src/PanelWindow.cpp \
	src/SkinList.cpp src/PlaylistWindow.cpp src/ControlWindows.cpp src/MrlWindow.cpp src/SetupWindow.cpp src/EventSender.cpp src/Keys.cpp src/VideoWindow.cpp src/Player.cpp src/App.cpp

$(APP): $(HAIKU_SRC) src/*.h obj/$(APP).rsrc
	$(CXX) $(CXXFLAGS) $(XINE_CFLAGS) $(HAIKU_SRC) -o $@ \
		$(XINE_LIBS) -lbe -ltracker -ltranslation $(LDFLAGS)
	xres -o $@ obj/$(APP).rsrc
	mimeset -f $@

obj/$(APP).rsrc: xine.rdef xine-icon.rdef
	@mkdir -p obj
	rc -o $@ xine.rdef

# the icon is drawn in tools/make-icon.py
xine-icon.rdef: tools/make-icon.py
	python3 tools/make-icon.py $@

build/skin_test: src/skin.cpp test/skin_test.cpp src/skin.h
	@mkdir -p build
	$(CXX) $(CXXFLAGS) src/skin.cpp test/skin_test.cpp -o $@
build/runtime_test: src/runtime.cpp test/runtime_test.cpp src/runtime.h
	@mkdir -p build
	$(CXX) $(CXXFLAGS) src/runtime.cpp test/runtime_test.cpp -o $@

build/playlist_test: src/playlist.cpp test/playlist_test.cpp src/playlist.h
	@mkdir -p build
	$(CXX) $(CXXFLAGS) src/playlist.cpp test/playlist_test.cpp -o $@

build/geometry_test: src/geometry.cpp test/geometry_test.cpp src/geometry.h
	@mkdir -p build
	$(CXX) $(CXXFLAGS) src/geometry.cpp test/geometry_test.cpp -o $@

build/filters_test: src/filters.cpp test/filters_test.cpp src/filters.h
	@mkdir -p build
	$(CXX) $(CXXFLAGS) src/filters.cpp test/filters_test.cpp -o $@

SKIN ?= data/skins/xinetic
test: build/skin_test build/runtime_test build/playlist_test build/filters_test build/geometry_test
	build/skin_test $(SKIN)
	build/runtime_test
	build/playlist_test
	build/filters_test
	build/geometry_test

clean:
	rm -rf build obj $(APP)

.PHONY: test clean
