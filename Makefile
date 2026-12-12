INCLUDE_FLAGS := $(filter -I%,$(file <compile_flags.txt))

build/%-debug: src/%.cpp Makefile compile_flags.txt
	@mkdir -p $(@D)
	$(CXX) -std=gnu++23 -Og -g -fdiagnostics-color=auto \
	    -D_GLIBCXX_DEBUG -D_GLIBCXX_DEBUG_BACKTRACE \
	    -fsanitize=address,undefined -fno-sanitize-recover=undefined \
	    $(INCLUDE_FLAGS) \
	    -MMD -MP $< -o $@ -lstdc++exp

-include $(wildcard build/*-debug.d)
