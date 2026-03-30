# Makefile (放在 projects/ 目录下)
# 说明：
# - 支持 per-project（projects/<project>/）管理
# - sim: waveform-only（不依赖 NVBoard / top.nxdc）
# - nvsim: NVBoard 仿真（依赖 constr/top.nxdc -> auto_bind.cpp，并链接 NVBoard 库）
# - 支持项目级配置文件 projects/<project>/project.mk（可选），用于设置 TOPNAME、EXTRA_CXXFLAGS、EXTRA_INC 等
# - 尽量稳健地定位仓库根、项目路径，避免出现 projects/projects/... 问题
#
# 用法示例（在仓库根）：
#  make -f projects/Makefile PROJECT=simple_xor info
#  make -f projects/Makefile PROJECT=simple_xor sim
#  export NVBOARD_HOME=/path/to/nvboard
#  cd $(NVBOARD_HOME) && make nvboard-archive
#  make -f projects/Makefile PROJECT=simple_xor nvsim

PROJECT ?= npc

ifeq ($(strip $(OPEN_WAVE)),0)
  # 只有显式OPEN_WAVE=0时才为0，什么都不做
else
  OPEN_WAVE = 1
endif
# -----------------------
# 解析并定位 Makefile 的路径
MAKEFILE_PATH := $(realpath $(firstword $(MAKEFILE_LIST)))
MAKEFILE_DIR  := $(dir $(MAKEFILE_PATH))
MAKEFILE_BASE := $(notdir $(patsubst %/,%,$(MAKEFILE_DIR)))

#如果Makefile放在projects/目录下，则仓库根是上一级；否则认为在仓库根
ifeq ($(MAKEFILE_BASE),projects)
  REPO_ROOT := $(abspath $(MAKEFILE_DIR)/..)
else
  REPO_ROOT := $(abspath $(MAKEFILE_DIR))
endif

#定位当前项目的目录和源代码目录
PROJ_DIR := $(abspath $(REPO_ROOT)/projects/$(PROJECT))
VDIR     := $(PROJ_DIR)/vsrc
CDIR     := $(PROJ_DIR)/csrc
NXDC     := $(PROJ_DIR)/constr/top.nxdc     #NVBoard约束文件

# 如果项目提供 project.mk（可选），优先包含
-include $(PROJ_DIR)/project.mk

# 构建产物放在每个项目目录下
BUILD_DIR := $(abspath $(PROJ_DIR)/build)
OBJ_DIR   := $(BUILD_DIR)/obj_dir
BIN       := $(BUILD_DIR)/$(PROJECT)

# 添加IMG
IMG ?=


# Verilator flags (使用 --cc 模式)
VERILATOR := verilator
VERILATOR_CC_FLAGS := -MMD -cc -O3 --x-assign fast --x-initial fast --noassert

# 尝试从 top.nxdc 读取 top 名
TOPNAME_FROM_NXDC := $(shell sed -n 's/^[[:space:]]*top[[:space:]]*=[[:space:]]*//p' $(NXDC) 2>/dev/null)

# TOPNAME 决策（优先级：命令行 / project.mk > top.nxdc > 第一个 .v 的文件名（basename） > top）
TOPNAME ?= $(TOPNAME_FROM_NXDC)
VSRCS := $(strip $(shell find $(VDIR) -type f \( -name '*.v' -o -name '*.sv' \) 2>/dev/null))
FIRST_V_BASENAME := $(notdir $(basename $(firstword $(VSRCS))))
ifeq ($(strip $(TOPNAME)),)
  ifneq ($(strip $(FIRST_V_BASENAME)),)
    TOPNAME := $(FIRST_V_BASENAME)
  else
    TOPNAME := top
  endif
endif

# auto_bind 输出（仅用于 nvsim）
SRC_AUTO_BIND := $(abspath $(BUILD_DIR)/auto_bind.cpp)

# C/C++ 源收集（项目 csrc 下）
ALL_CSRC := $(wildcard $(CDIR)/*.cpp) $(wildcard $(CDIR)/*.c)

# 区分 sim 与 nvsim 的 C 源，避免 multiple main，并确保 sim 不依赖 auto_bind
# CSRCS_SIM := $(filter-out $(CDIR)/main.cpp,$(ALL_CSRC))
CSRCS_SIM := $(ALL_CSRC)
CSRCS_NVSIM := $(filter-out $(CDIR)/sim_main.cpp,$(ALL_CSRC)) $(SRC_AUTO_BIND)

# project.mk 可以设置 EXTRA_INC 和 EXTRA_CXXFLAGS（可选）
INCFLAGS := -I$(CAPSTONE_INC) $(if $(EXTRA_INC),$(addprefix -I,$(EXTRA_INC)),) -I$(CDIR) -I$(PROJ_DIR)/include
CXXFLAGS := $(INCFLAGS) -DTOP_NAME="\"V$(TOPNAME)\"" $(EXTRA_CXXFLAGS)

# 尝试包含 nvboard.mk（如果 NVBOARD_HOME 设置了）
-include $(NVBOARD_HOME)/scripts/nvboard.mk

# 处理 NVBOARD_ARCHIVE 的链接形式（若以 lib 开头用 -L.. -lnvboard，否则直接传归档路径）
NVBOARD_BASENAME := $(notdir $(NVBOARD_ARCHIVE))
NVBOARD_LINK := $(if $(strip $(NVBOARD_ARCHIVE)), \
                   $(if $(filter lib%,$(NVBOARD_BASENAME)),-L$(dir $(NVBOARD_ARCHIVE)) -lnvboard,$(NVBOARD_ARCHIVE)),)

.PHONY: sim nvsim clean info list-projects check_nvboard

list-projects:
	@echo "projects under $(REPO_ROOT)/projects/:"
	@ls -1 $(REPO_ROOT)/projects || true

#打印调试信息，便于确定路径和变量
info:
	@echo "MAKEFILE_PATH    = $(MAKEFILE_PATH)"
	@echo "REPO_ROOT        = $(REPO_ROOT)"
	@echo "PROJECT          = $(PROJECT)"
	@echo "PROJ_DIR         = $(PROJ_DIR)"
	@echo "VDIR             = $(VDIR)"
	@echo "CDIR             = $(CDIR)"
	@echo "NXDC             = $(NXDC)"
	@echo "TOPNAME          = $(TOPNAME)"
	@echo "BUILD_DIR        = $(BUILD_DIR)"
	@echo "OBJ_DIR          = $(OBJ_DIR)"
	@echo "BIN              = $(BIN)"
	@echo "VSRCS            = $(VSRCS)"
	@echo "CSRCS_SIM        = $(CSRCS_SIM)"
	@echo "CSRCS_NVSIM      = $(CSRCS_NVSIM)"
	@echo "NVBOARD_HOME     = $(NVBOARD_HOME)"
	@echo "NVBOARD_ARCHIVE  = $(NVBOARD_ARCHIVE)"
	@echo "NVBOARD_LINK     = $(NVBOARD_LINK)"
	@echo "CXXFLAGS         = $(CXXFLAGS)"

# ------------------------------------------------------------
# 生成 auto_bind.cpp（nvsim 使用）
$(SRC_AUTO_BIND): $(NXDC)
	@mkdir -p $(BUILD_DIR)
	@echo "Generating auto_bind.cpp from $(NXDC) -> $(SRC_AUTO_BIND)"
	@python3 $(NVBOARD_HOME)/scripts/auto_pin_bind.py $^ $@
	@echo "Generated $@"

# ------------------------------------------------------------
# sim: waveform-only 仿真（不依赖 top.nxdc / auto_bind）
sim: _check_vsrc _build_sim _run_and_view

#检查是否找到Verilog源，若没有则报错并提示
_check_vsrc:
ifeq ($(strip $(VSRCS)),)
	$(error No Verilog files found in $(VDIR). Put .v/.sv files there or set PROJECT correctly.)
endif
	@echo "Found Verilog files: $(VSRCS)"
	@echo "Using TOPNAME = $(TOPNAME)"
	@if [ -z "$(CSRCS_SIM)" ]; then echo "WARNING: no C/C++ sim sources found in $(CDIR) (expect sim_main.cpp)"; fi

LAST_BUILD_ARGS_FILE := $(BUILD_DIR)/.last_build_args
CUR_BUILD_ARGS := $(PROJECT)-$(CONFIG_ITRACE)-$(CXXFLAGS)-$(LDFLAGS)

_build_sim:
	@mkdir -p $(BUILD_DIR) $(OBJ_DIR)

	@mkdir -p $(BUILD_DIR)
	@if [ ! -f "$(LAST_BUILD_ARGS_FILE)" ] \
		|| [ "$$(cat $(LAST_BUILD_ARGS_FILE))" != "$(CUR_BUILD_ARGS)" ]; then \
		echo "==== Build argument changed, auto cleaning..."; \
		$(MAKE) -f $(MAKEFILE_PATH) clean PROJECT=$(PROJECT); \
	fi
	@mkdir -p $(BUILD_DIR)
	@echo "$(CUR_BUILD_ARGS)" > $(LAST_BUILD_ARGS_FILE)

	$(call git_commit, "sim RTL") # DO NOT REMOVE THIS LINE!!!
	@echo "Calling verilator to generate C++ model and Makefile (--cc mode)..."
	@echo "$(VERILATOR) $(VERILATOR_CC_FLAGS) --top-module $(TOPNAME) --cc $(VSRCS) --exe $(CSRCS_SIM) --Mdir $(OBJ_DIR) --trace-fst"
# 	@env -u VERILATOR_ROOT $(VERILATOR) $(VERILATOR_CC_FLAGS) --top-module $(TOPNAME) --cc $(VSRCS) --exe $(CSRCS_SIM) --Mdir $(OBJ_DIR) --trace-fst
	@env -u VERILATOR_ROOT $(VERILATOR) $(VERILATOR_CC_FLAGS) --top-module $(TOPNAME) --cc $(VSRCS) --exe $(CSRCS_SIM) --Mdir $(OBJ_DIR) --trace-fst --CFLAGS "$(CXXFLAGS)" --LDFLAGS "$(LDFLAGS)"
	@echo "Building generated files in $(OBJ_DIR) ..."
	@cd $(OBJ_DIR) && if [ -f V$(TOPNAME).mk ]; then make -f V$(TOPNAME).mk; else echo "ERROR: V$(TOPNAME).mk not found in $(OBJ_DIR)"; exit 1; fi
	@# 如果生成了可执行则复制到 $(BIN)
	@if [ -f "$(OBJ_DIR)/V$(TOPNAME)" ]; then cp "$(OBJ_DIR)/V$(TOPNAME)" "$(abspath $(BIN))"; chmod +x "$(abspath $(BIN))"; echo "Executable copied to $(abspath $(BIN))"; fi

#运行可执行并尝试用gtkwave打开波形
_run_and_view:
	@echo "Running simulation binary (if exists) ..."
	@if [ -x "$(abspath $(BIN))" ]; then \
	"$(abspath $(BIN))" $(if $(IMG),"$(abspath $(IMG))",); \
	else echo "No executable found at $(abspath $(BIN)) to run."; fi
# 	自动打开波形（优先 wave.fst，再 wave.vcd），检查当前工作目录与项目 build 目录
# 	@if [ $(OPEN_WAVE) -eq 1 ]; then 
	@if [ "$(OPEN_WAVE)" = "1" ]; then \
		if command -v gtkwave >/dev/null 2>&1; then \
			if [ -f "wave.fst" ]; then echo "Opening wave.fst"; gtkwave "wave.fst"; \
			elif [ -f "$(BUILD_DIR)/wave.fst" ]; then echo "Opening $(BUILD_DIR)/wave.fst"; gtkwave "$(BUILD_DIR)/wave.fst"; \
			elif [ -f "wave.vcd" ]; then echo "Opening wave.vcd"; gtkwave "wave.vcd"; \
			elif [ -f "$(BUILD_DIR)/wave.vcd" ]; then echo "Opening $(BUILD_DIR)/wave.vcd"; gtkwave "$(BUILD_DIR)/wave.vcd"; \
			else echo "No waveform file found (wave.fst / wave.vcd)."; fi; \
		else \
			echo "gtkwave not found in PATH; skip opening waveform."; \
		fi; \
	else \
		echo "Waveform viewing is disabled (OPEN_WAVE=0)."; \
	fi

# ------------------------------------------------------------
# nvsim: NVBoard 仿真
nvsim: check_nvboard _check_vsrc $(SRC_AUTO_BIND)
	@mkdir -p $(BUILD_DIR) $(OBJ_DIR)
	@echo "=== NVBoard simulation (nvsim) ==="
	@echo "Calling verilator for nvsim (will include NVBoard include paths and link NVBoard archive)..."
	@env -u VERILATOR_ROOT $(VERILATOR) $(VERILATOR_CC_FLAGS) --top-module $(TOPNAME) --cc $(VSRCS) --exe $(CSRCS_NVSIM) \
		--CFLAGS "$(CXXFLAGS) -I$(NVBOARD_HOME)/usr/include -I$(NVBOARD_HOME)/include" \
		--LDFLAGS "$(NVBOARD_LINK) -lSDL2 -lSDL2_image -lSDL2_ttf $(LDFLAGS)" \
		--Mdir $(OBJ_DIR) --trace-fst
	@echo "Building generated files in $(OBJ_DIR) ..."
	@cd $(OBJ_DIR) && if [ -f V$(TOPNAME).mk ]; then make -f V$(TOPNAME).mk; else echo "ERROR: V$(TOPNAME).mk not found in $(OBJ_DIR)"; exit 1; fi
	@# 复制可执行（如果有）
	@if [ -f "$(OBJ_DIR)/V$(TOPNAME)" ]; then cp "$(OBJ_DIR)/V$(TOPNAME)" "$(abspath $(BIN))"; chmod +x "$(abspath $(BIN))"; echo "Executable copied to $(abspath $(BIN))"; fi
	@echo "Running nvsim binary (if exists) ..."
	@$(abspath $(BIN)) || true

# ------------------------------------------------------------
# 检查NVBoard环境是否正确 nvsim执行前会调用
.PHONY: check_nvboard
check_nvboard:
ifeq ($(strip $(NVBOARD_HOME)),)
	$(error NVBOARD_HOME is not set. export NVBOARD_HOME=/path/to/nvboard)
endif
ifeq ($(wildcard $(NVBOARD_HOME)/scripts/nvboard.mk),)
	$(error $(NVBOARD_HOME)/scripts/nvboard.mk not found. Make sure NVBOARD_HOME points to nvboard repo.)
endif
ifndef NVBOARD_ARCHIVE
	$(error NVBOARD_ARCHIVE not defined. Run 'make nvboard-archive' inside NVBOARD_HOME)
endif
	@# optional sanity: check nvboard.h location for helpful diagnostics
	@echo "Checking NVBoard include (common locations):"
	@ls -l $(NVBOARD_HOME)/usr/include/nvboard.h >/dev/null 2>&1 || true
	@ls -l $(NVBOARD_HOME)/include/nvboard.h >/dev/null 2>&1 || true

# ------------------------------------------------------------
clean:
	-rm -rf $(BUILD_DIR)
	@echo "cleaned $(BUILD_DIR)"




# ==== Synthesis, Fix-Fanout, STA for per-project ====


# 解析仓库根路径（强建议放Makefile开头靠前处）
MAKEFILE_PATH := $(realpath $(firstword $(MAKEFILE_LIST)))
MAKEFILE_DIR  := $(dir $(MAKEFILE_PATH))
REPO_ROOT := $(abspath $(MAKEFILE_DIR)/..)   # projects/Makefile 此时REPO_ROOT是ysyx-workbench

# 工具/脚本路径“基于REPO_ROOT拼出绝对路径”，无论你在哪目录下都能用
YOSYS ?= yosys
FIX_FANOUT_TCL?= $(REPO_ROOT)/yosys-sta/scripts/fix-fanout.tcl
STA_TCL       ?= $(REPO_ROOT)/yosys-sta/scripts/sta.tcl
IEDA          ?= $(REPO_ROOT)/yosys-sta/bin/iEDA                   # 修改为你的综合/时序工具实际位置

# 工程内的 sdc，若每项目不同可自定义
SDC_FILE      ?= $(PROJ_DIR)/constr/default.sdc

# ----- Synthesis (综合) -----
SYN_BUILD_DIR := $(BUILD_DIR)/synth
SYN_TOP       ?= $(TOPNAME)
SYN_SRCS      ?= $(VSRCS)
SYN_NETLIST   := $(SYN_BUILD_DIR)/$(SYN_TOP).netlist.syn.v

.PHONY: syn
syn: $(SYN_NETLIST)
	@echo "Synthesis done! Netlist: $(SYN_NETLIST)"

$(SYN_NETLIST): $(SYN_SRCS)
	@mkdir -p $(SYN_BUILD_DIR)
	@echo "Running yosys synthesis for top: $(SYN_TOP)"
	@$(YOSYS) -Q -l $(SYN_BUILD_DIR)/yosys.log \
		-p 'read_verilog $(SYN_SRCS); synth -top $(SYN_TOP); write_verilog $(SYN_NETLIST)'

# ----- Fix-Fanout (扇出优化) -----
FIX_BUILD_DIR  := $(BUILD_DIR)/fix_fanout
FIXED_NETLIST  := $(FIX_BUILD_DIR)/$(SYN_TOP).netlist.fixed.v

.PHONY: fix-fanout
fix-fanout: $(FIXED_NETLIST)
	@echo "Fix-fanout done! Netlist: $(FIXED_NETLIST)"

$(FIXED_NETLIST): $(FIX_FANOUT_TCL) $(SDC_FILE) $(SYN_NETLIST)
	@mkdir -p $(FIX_BUILD_DIR)
	@echo "Running iEDA fix-fanout for top: $(SYN_TOP)"
	@set -o pipefail; $(IEDA) -script $^ $(SYN_TOP) nangate45 $@ 2>&1 | tee $(FIX_BUILD_DIR)/fix-fanout.log

# ----- STA (静态时序分析) -----
TIMING_DIR   := $(BUILD_DIR)/timing
TIMING_RPT   := $(TIMING_DIR)/$(SYN_TOP).sta.rpt

.PHONY: sta
sta: $(TIMING_RPT)
	@echo "STA done! Report: $(TIMING_RPT)"

$(TIMING_RPT): $(STA_TCL) $(SDC_FILE) $(FIXED_NETLIST)
	@mkdir -p $(TIMING_DIR)
	@echo "Running iEDA STA for top: $(SYN_TOP)"
	@set -o pipefail; $(IEDA) -script $^ $(SYN_TOP) nangate45 2>&1 | tee $(TIMING_DIR)/sta.log


# ==== Capstone路径 ====
CAPSTONE_ROOT := $(NEMU_HOME)/tools/capstone/repo
CAPSTONE_INC  := $(CAPSTONE_ROOT)/include

ifeq ($(CONFIG_ITRACE),1)
CFLAGS   += -DCONFIG_ITRACE -I$(CAPSTONE_INC)
CXXFLAGS += -DCONFIG_ITRACE -I$(CAPSTONE_INC)
LDFLAGS  += -L$(CAPSTONE_ROOT) -lcapstone

# 自动编译capstone（缺少时自动生成）
$(CDIR)/disasm.c: $(CAPSTONE_ROOT)/libcapstone.so.5
$(CAPSTONE_ROOT)/libcapstone.so.5:
	$(MAKE) -C $(NEMU_HOME)/tools/capstone
endif

#添加mtrace
ifeq ($(CONFIG_MTRACE),1)
CFLAGS   += -DCONFIG_MTRACE
CXXFLAGS += -DCONFIG_MTRACE
endif

# 添加ftrace
ifeq ($(CONFIG_FTRACE),1)
CFLAGS   += -DCONFIG_FTRACE
CXXFLAGS += -DCONFIG_FTRACE
endif
