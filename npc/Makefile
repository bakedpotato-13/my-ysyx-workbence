BUILD_DIR = ./build

PRJ = playground

test:
	mill -i $(PRJ).test

verilog:
	$(call git_commit, "generate verilog")
	mkdir -p $(BUILD_DIR)
	mill -i $(PRJ).runMain Elaborate --target-dir $(BUILD_DIR)

help:
	mill -i $(PRJ).runMain Elaborate --help

reformat:
	mill -i __.reformat

checkformat:
	mill -i __.checkFormat

bsp:
	mill -i mill.bsp.BSP/install

idea:
	mill -i mill.idea.GenIdea/idea

clean:
	-rm -rf $(BUILD_DIR)

.PHONY: test verilog help reformat checkformat clean

sim:
	$(call git_commit, "sim RTL") # DO NOT REMOVE THIS LINE!!!
	#@echo "Write this Makefile by yourself."
	cd verilator_try && \
	env -u VERILATOR_ROOT verilator --cc top.v --exe sim_main.cpp --trace-fst && \
	cd obj_dir && \
	make -f Vtop.mk && \
	./Vtop && \
	gtkwave wave.fst

###################
#下面这一都是跟NVboard有关的
TOPNAME = led_top              #顶层模块名，我觉得这个可以设置成 要接入的输入然后这个TOPNAME是我们自己输入的，比如nvsim XXXX，然后那个文件夹的位置也要有点修改，得有一个project名，就跟其他的EDA软件的方式一样
NXDC_FILES = constr/top.nxdc  #约束文件
INC_PATH ?=

VERILATOR = verilator
VERILATOR_CFLAGS += -MMD --build -cc \
				-O3 --x-assign fast --x-initial fast --noassert

OBJ_DIR = $(BUILD_DIR)/obj_dir
BIN = $(BUILD_DIR)/$(TOPNAME)       #最终生成可执行文件     

default: $(BIN)

$(shell mkdir -p $(BUILD_DIR))

#自动生成顶层约束文件
SRC_AUTO_BIND = $(abspath $(BUILD_DIR)/auto_bind.cpp)

$(SRC_AUTO_BIND): $(NXDC_FILES)
	python3 $(NVBOARD_HOME)/scripts/auto_pin_bind.py $^ $@
#$^表示依赖  $@表示目标

VSRCS = $(shell find $(abspath ./vsrc) -name "*.v")
$(info VSRCS=$(VSRCS)) #找所有的在vsrc里的.v文件
CSRCS = $(shell find $(abspath ./csrc) -name "*.c" -or -name "*.cc" -or -name "*.cpp")          #找所有的在csrc里的.c文件
CSRCS += $(SRC_AUTO_BIND)        #把自动生成的auto_bind.cpp纳入C/C++源文件目录下，这样就能生成仿真器能调用的nvboard的绑定函数

include $(NVBOARD_HOME)/scripts/nvboard.mk

INCFLAGS = $(addprefix -I, $(INC_PATH))
CXXFLAGS += $(INCFLAGS) -DTOP_NAME="\"V$(TOPNAME)\""

#下面这段代码的作用就是：把verilog源、仿真C/C++源（含auto_bind),以及NVBOARD的库交给verilator 生成并编译成一个带NVBoard功能的仿真可执行文件（$(BIN)),中间产物放在$(OBJ_DIR)
$(BIN): $(VSRCS) $(CSRCS) $(NVBOARD_ARCHIVE)      
	@rm -rf $(OBJ_DIR)
	$(VERILATOR) $(VERILATOR_CFLAGS) \
		--top-module $(TOPNAME) $^ \
		$(addprefix -CFLAGS , $(CXXFLAGS)) $(addprefix -LDFLAGS , $(LDFLAGS)) \
		--Mdir $(OBJ_DIR) --exe -o $(abspath $(BIN))

all: default

lint:
	$(VERILATOR) --lint-only -Wall --top-module led_top $(VSRCS)

nvsim: $(BIN)
	@$^

.PHONY: deault all clean run

-include ../Makefile
