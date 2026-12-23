CXX ?= g++
CXXFLAGS ?= -O3 -march=native -ffast-math -std=c++20 -Wall -Wno-missing-field-initializers -Wno-unused-parameter
SRC := $(wildcard src/*.cpp)
OBJ := $(SRC:src/%.cpp=build/%.o)
SH := $(filter-out shaders/common.glsl shaders/pcs.glsl shaders/gbuf.glsl shaders/body.glsl shaders/rt.glsl shaders/face.glsl shaders/gore.glsl,$(wildcard shaders/*.*))
SPV := $(SH:shaders/%=build/spv/%.inc) build/spv/light_rt.frag.inc build/spv/refl_rt.frag.inc build/spv/charsh.vert.inc
GL := glslc --target-env=vulkan1.3 -O -mfmt=num

carnificina: $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJ) $$(pkg-config --libs sdl3 vulkan) -lpthread
build/%.o: src/%.cpp $(wildcard src/*.h) | build/spv
	$(CXX) $(CXXFLAGS) -c $< -o $@
build/vk.o: $(SPV)
build/spv:
	mkdir -p build/spv
build/spv/light_rt.frag.inc: shaders/light.frag $(wildcard shaders/*.glsl) | build/spv
	$(GL) -DRT -DFRAG $< -o $@
build/spv/refl_rt.frag.inc: shaders/refl.frag $(wildcard shaders/*.glsl) | build/spv
	$(GL) -DRT -DFRAG $< -o $@
build/spv/gi.frag.inc: shaders/gi.frag $(wildcard shaders/*.glsl) | build/spv
	$(GL) -DRT -DFRAG $< -o $@
build/spv/charsh.vert.inc: shaders/char.vert $(wildcard shaders/*.glsl) | build/spv
	$(GL) -DSHADOW $< -o $@
build/spv/%.inc: shaders/% $(wildcard shaders/*.glsl) | build/spv
	$(GL) $(if $(findstring .frag,$<),-DFRAG) $< -o $@
clean:
	rm -rf build carnificina
run: carnificina
	./carnificina
.PHONY: clean run
