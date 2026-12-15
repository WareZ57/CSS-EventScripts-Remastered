# EventScripts 2.1.1.379 for Counter-Strike: Source, Linux x86_64 (built in manylinux2014_x86_64)
SRC     ?= /work/eventscripts-src/src
SDK     ?= /work/hl2sdk-css
PY      ?= /work/py27/out/py27
OUT     ?= /work/build/out
LINUX   ?= $(SRC)/../linux
CC      = gcc
CXX     = g++

DEFS = -DBUILDNUM=379 -DREVISION=remastered_x64 -DPYTHON_SUPPORT -DORANGEBOX -D_LINUX -DLINUX -DPOSIX -DGNUC -DCOMPILER_GCC -DPLATFORM_64BITS -DX64BITS \
       -DHAVE_STDINT_H -Dstricmp=strcasecmp -D_stricmp=strcasecmp -D_strnicmp=strncasecmp -Dstrnicmp=strncasecmp \
       -D_snprintf=snprintf -D_vsnprintf=vsnprintf -D_alloca=alloca -DNO_MALLOC_OVERRIDE -DGAME_DLL
INCS = -I$(LINUX) -I$(SRC) -I$(SRC)/sqlite -I$(SRC)/VirtualMachine -I$(SRC)/muParser -I$(SRC)/vsplib -I$(SRC)/third_party/tre/config -I$(SRC)/third_party/tre/lib \
       -I$(SDK)/public -I$(SDK)/public/engine -I$(SDK)/public/mathlib -I$(SDK)/public/vstdlib -I$(SDK)/public/tier0 \
       -I$(SDK)/public/tier1 -I$(SDK)/public/game/server -I$(SDK)/game/shared -I$(SDK)/game/server -I$(SDK)/common \
       -I$(PY)/include/python2.7
COMMON  = -m64 -fPIC -O2 -g -pipe -fvisibility=hidden -fno-strict-aliasing -msse2 -Wno-unused -Wno-write-strings -Wformat -Wint-to-pointer-cast
CFLAGS  = $(COMMON)
CXXFLAGS = $(COMMON) -std=gnu++14 -fno-threadsafe-statics -Wno-non-virtual-dtor -Wno-overloaded-virtual -fpermissive -include $(LINUX)/es_x64_compat.h
LIBS = $(SDK)/lib/public/linux64/tier2.a $(SDK)/lib/public/linux64/tier1.a $(SDK)/lib/public/linux64/mathlib.a \
       -L$(SDK)/lib/public/linux64 -l:libtier0_srv.so -l:libvstdlib_srv.so -L$(PY)/lib -lpython2.7 -lpthread -ldl -lm -lrt

# $(sort): make 3.81 returns wildcard matches in directory order, which would change the link order (and the output
# bytes) from one checkout to another.
ES_CPP  = $(sort $(wildcard $(SRC)/*.cpp) $(wildcard $(SRC)/VirtualMachine/*.cpp) $(wildcard $(SRC)/vsplib/*.cpp) $(wildcard $(SRC)/muParser/*.cpp))
ES_CPP := $(filter-out $(SRC)/muParser/muParserDLL.cpp,$(ES_CPP))
SQLITE_C = $(filter-out $(SRC)/sqlite/shell.c $(SRC)/sqlite/tclsqlite.c $(SRC)/sqlite/os_os2.c $(SRC)/sqlite/os_win.c,$(sort $(wildcard $(SRC)/sqlite/*.c)))
TRE_C   = $(addprefix $(SRC)/third_party/tre/lib/,tre-ast.c tre-compile.c tre-match-backtrack.c tre-match-parallel.c tre-match-approx.c tre-mem.c tre-parse.c tre-stack.c regcomp.c regexec.c regerror.c)

OBJ = $(patsubst $(SRC)/%.cpp,$(OUT)/obj/%.o,$(ES_CPP)) $(patsubst $(SRC)/%.c,$(OUT)/obj/%.o,$(SQLITE_C) $(TRE_C))

all: $(OUT)/mattie_eventscripts.so

$(OUT)/obj/%.o: $(SRC)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(DEFS) $(INCS) -c $< -o $@

$(OUT)/obj/sqlite/%.o: $(SRC)/sqlite/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -DNDEBUG -DSQLITE_THREADSAFE=1 -DSQLITE_OMIT_LOAD_EXTENSION -I$(SRC)/sqlite -c $< -o $@

$(OUT)/obj/third_party/%.o: $(SRC)/third_party/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -DHAVE_CONFIG_H -I$(SRC)/third_party/tre/config -I$(SRC)/third_party/tre/lib -c $< -o $@

$(OUT)/mattie_eventscripts.so: $(OBJ)
	$(CXX) -m64 -shared -o $@ $^ $(LIBS) -Wl,-rpath,'$$ORIGIN/eventscripts/_engines/python/lib' -Wl,--no-undefined -Wl,--version-script=$(LINUX)/exports.map -static-libgcc -static-libstdc++

clean:
	rm -rf $(OUT)
