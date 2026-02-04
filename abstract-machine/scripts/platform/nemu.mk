# AM_SRCS := platform/nemu/trm.c \
#            platform/nemu/ioe/ioe.c \
#            platform/nemu/ioe/timer.c \
#            platform/nemu/ioe/input.c \
#            platform/nemu/ioe/gpu.c \
#            platform/nemu/ioe/audio.c \
#            platform/nemu/ioe/disk.c \
#            platform/nemu/mpe.c

# CFLAGS    += -fdata-sections -ffunction-sections
# CFLAGS    += -I$(AM_HOME)/am/src/platform/nemu/include
# LDSCRIPTS += $(AM_HOME)/scripts/linker.ld
# LDFLAGS   += --defsym=_pmem_start=0x80000000 --defsym=_entry_offset=0x0
# LDFLAGS   += --gc-sections -e _start
# NEMUFLAGS += -l $(shell dirname $(IMAGE).elf)/nemu-log.txt

# MAINARGS_MAX_LEN = 64
# MAINARGS_PLACEHOLDER = the_insert-arg_rule_in_Makefile_will_insert_mainargs_here
# CFLAGS += -DMAINARGS_MAX_LEN=$(MAINARGS_MAX_LEN) -DMAINARGS_PLACEHOLDER=$(MAINARGS_PLACEHOLDER)

# insert-arg: image
# 	@python3 $(AM_HOME)/tools/insert-arg.py $(IMAGE).bin $(MAINARGS_MAX_LEN) $(MAINARGS_PLACEHOLDER) "$(mainargs)"

# image: image-dep
# 	@$(OBJDUMP) -d $(IMAGE).elf > $(IMAGE).txt
# 	@echo + OBJCOPY "->" $(IMAGE_REL).bin
# 	@$(OBJCOPY) -S --set-section-flags .bss=alloc,contents -O binary $(IMAGE).elf $(IMAGE).bin

# run: insert-arg
# 	$(MAKE) -C $(NEMU_HOME) ISA=$(ISA) run ARGS="$(NEMUFLAGS)" IMG=$(IMAGE).bin

# gdb: insert-arg
# 	$(MAKE) -C $(NEMU_HOME) ISA=$(ISA) gdb ARGS="$(NEMUFLAGS)" IMG=$(IMAGE).bin

# .PHONY: insert-arg

AM_SRCS := platform/nemu/trm.c \
           platform/nemu/ioe/ioe.c \
           platform/nemu/ioe/timer.c \
           platform/nemu/ioe/input.c \
           platform/nemu/ioe/gpu.c \
           platform/nemu/ioe/audio.c \
           platform/nemu/ioe/disk.c \
           platform/nemu/mpe.c

CFLAGS    += -fdata-sections -ffunction-sections
CFLAGS    += -I$(AM_HOME)/am/src/platform/nemu/include
LDSCRIPTS += $(AM_HOME)/scripts/linker.ld
LDFLAGS   += --defsym=_pmem_start=0x80000000 --defsym=_entry_offset=0x0
LDFLAGS   += --gc-sections -e _start

# NEMUFLAGS += -l $(shell dirname $(IMAGE).elf)/nemu-log.txt
NEMU_LOG_PATH ?= $(shell dirname $(IMAGE).elf)/nemu-log.txt
NEMU_L_FLAG   := -l $(NEMU_LOG_PATH) #检查有没有-l参数
define append_log_flag
$(if $(findstring -l,$(NEMUFLAGS)),$(NEMUFLAGS),$(NEMUFLAGS) $(NEMU_L_FLAG))
endef

MAINARGS_MAX_LEN = 64
MAINARGS_PLACEHOLDER = the_insert-arg_rule_in_Makefile_will_insert_mainargs_here
CFLAGS += -DMAINARGS_MAX_LEN=$(MAINARGS_MAX_LEN) -DMAINARGS_PLACEHOLDER=$(MAINARGS_PLACEHOLDER)

insert-arg: image
	@python3 $(AM_HOME)/tools/insert-arg.py $(IMAGE).bin $(MAINARGS_MAX_LEN) $(MAINARGS_PLACEHOLDER) "$(mainargs)"
#这里我将原本的python改为python3
image: image-dep
	@$(OBJDUMP) -d $(IMAGE).elf > $(IMAGE).txt
	@echo + OBJCOPY "->" $(IMAGE_REL).bin
	@$(OBJCOPY) -S --set-section-flags .bss=alloc,contents -O binary $(IMAGE).elf $(IMAGE).bin

run: insert-arg
# 	@echo "[DEBUG am->nemu] ISA=$(ISA) IMG=$(IMAGE).bin NEMUFLAGS='$(NEMUFLAGS)' NEMU_LOG_PATH='$(NEMU_LOG_PATH)'" >&2
# 	$(MAKE) -C $(NEMU_HOME) ISA=$(ISA) run ARGS="$(NEMUFLAGS)" IMG=$(IMAGE).bin
	$(MAKE) -C $(NEMU_HOME) ISA=$(ISA) run ARGS="$(call append_log_flag)" IMG=$(IMAGE).bin



gdb: insert-arg
	$(MAKE) -C $(NEMU_HOME) ISA=$(ISA) gdb ARGS="$(NEMUFLAGS)" IMG=$(IMAGE).bin

.PHONY: insert-arg
