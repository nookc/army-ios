# Build ban Linux de thu: make JAR=... (mac dinh client hien tai)
JAR ?= /home/claude/clientpatch/client_250.jar
OPT ?= -O1 -g
CC ?= gcc
GEN := build/gen
OBJ := build/obj
INC := -Iruntime -I$(GEN) -Ithird_party/bdwgc/include -Ithird_party/stb
CFLAGS := $(OPT) -fwrapv -fno-strict-aliasing -pthread $(INC) -DGC_THREADS -DTHREAD_LOCAL_ALLOC -DGC_BUILTIN_ATOMIC -DNO_EXECUTE_PERMISSION -DJ2N_GL -DJ2N_G3THU
GCFLAGS := -O2 -pthread -Ithird_party/bdwgc/include -DGC_THREADS -DTHREAD_LOCAL_ALLOC -DGC_BUILTIN_ATOMIC -DNO_EXECUTE_PERMISSION -DALL_INTERIOR_POINTERS -DGC_DISABLE_INCREMENTAL

LIBSRC := $(shell find lib/src -name '*.java')
RTSRC := runtime/rt.c runtime/natives_lang.c runtime/gfx.c runtime/disp.c runtime/io.c runtime/midi.c
GENC = $(wildcard $(GEN)/j_*.c) $(GEN)/meta.c

all: build/army2n

lib/out/.stamp: $(LIBSRC)
	rm -rf lib/out && mkdir -p lib/out
	javac -source 8 -target 8 -nowarn -Xlint:-options -bootclasspath lib/out -sourcepath lib/src -d lib/out $(LIBSRC) 2>&1 | grep -v JAVA_TOOL_OPTIONS || true
	touch $@

$(GEN)/.stamp: lib/out/.stamp tools/j2c.py $(JAR)
	rm -rf $(GEN)
	python3 tools/j2c.py -o $(GEN) lib/out $(JAR)
	touch $@

gen: $(GEN)/.stamp

$(OBJ)/gc.o: third_party/bdwgc/extra/gc.c
	@mkdir -p $(OBJ)
	$(CC) $(GCFLAGS) -c $< -o $@

# runtime bien dich -O2 nhu ban Android / iOS (do toc do ve cho dung); cac tep gop vao gfx.c cung la phu thuoc
$(OBJ)/rt_%.o: runtime/%.c $(GEN)/.stamp runtime/rt.h runtime/platform.h runtime/hdscale.c runtime/hdkho.c runtime/hd3d.c runtime/hdtheme.c runtime/hdbong.c runtime/ct3d.c runtime/g3.c runtime/g3_shader.h runtime/g3nv.c runtime/g3ct.c runtime/g3app.c runtime/g3thu.c runtime/tieng.c runtime/vm.c runtime/vm_lenh.h
	@mkdir -p $(OBJ)
	$(CC) $(CFLAGS) -O2 -c $< -o $@

$(OBJ)/harness.o: platform/linux/main.c runtime/platform.h
	@mkdir -p $(OBJ)
	$(CC) $(CFLAGS) -c $< -o $@

build/army2n: $(GEN)/.stamp $(OBJ)/gc.o $(patsubst runtime/%.c,$(OBJ)/rt_%.o,$(RTSRC)) $(OBJ)/harness.o
	$(MAKE) genobj
	$(CC) -pthread -o $@ $(OBJ)/gc.o $(patsubst runtime/%.c,$(OBJ)/rt_%.o,$(RTSRC)) $(OBJ)/harness.o $(OBJ)/gen_*.o -lz -lm -lEGL -lGLESv2

genobj: $(patsubst $(GEN)/%.c,$(OBJ)/gen_%.o,$(GENC))

$(OBJ)/gen_%.o: $(GEN)/%.c $(GEN)/.stamp
	@mkdir -p $(OBJ)
	$(CC) $(CFLAGS) -w -c $< -o $@

clean:
	rm -rf build lib/out
.PHONY: all gen genobj clean
