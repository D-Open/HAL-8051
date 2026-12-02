# =============================================================================
#  Nuvoton 8051 HAL - SDCC build
#
#  make DEVICE=n76e003 MODEL=small EXAMPLE=core_basic
#  make all-targets            # every example x device x memory model (CI check)
#  make check                  # all-targets + TA/RMW checks + host tests + s51 sim
#  make clean
#
#  Layer isolation is enforced by include paths:
#    app / board / HAL src : include/ config/ board/ port/ port/<dev>(cfg only)
#    port                  : + port/common device/<dev>
#  => HAL, board and application code cannot see any SFR definition.
# =============================================================================

DEVICE  ?= n76e003
MODEL   ?= small
EXAMPLE ?= core_basic

CC      := sdcc
PACKIHX := packihx
PYTHON  ?= python

# ---- device memory map -------------------------------------------------------
ifeq ($(DEVICE),n76e003)
  CODE_SIZE := 18432
  XRAM_SIZE := 768
else ifeq ($(DEVICE),ms51)
  CODE_SIZE := 16384
  XRAM_SIZE := 1024
else
  $(error Unknown DEVICE '$(DEVICE)' (use n76e003 or ms51))
endif
IRAM_SIZE := 256

ifeq ($(filter $(MODEL),small medium large),)
  $(error Unknown MODEL '$(MODEL)' (use small, medium or large))
endif

BUILD := build/$(DEVICE)-$(MODEL)/$(EXAMPLE)

# ---- sources per layer -------------------------------------------------------
APP_SRC   := $(wildcard examples/$(EXAMPLE)/*.c)
BOARD_SRC := $(wildcard board/*.c)
HAL_SRC   := $(wildcard src/*.c)
PORT_SRC  := $(wildcard port/common/*.c) $(wildcard port/$(DEVICE)/*.c)

# ---- include paths per layer -------------------------------------------------
INC_UPPER := -Iexamples/$(EXAMPLE) -Iconfig -Iinclude -Iboard -Iport -Iport/$(DEVICE)
INC_PORT  := -Iconfig -Iinclude -Iport -Iport/$(DEVICE) -Iport/common -Idevice/$(DEVICE)

CFLAGS  := -mmcs51 --model-$(MODEL) --std-c11 --opt-code-size \
           --iram-size $(IRAM_SIZE) --xram-size $(XRAM_SIZE) --code-size $(CODE_SIZE) \
           $(EXTRA_CFLAGS)
LDFLAGS := -mmcs51 --model-$(MODEL) \
           --iram-size $(IRAM_SIZE) --xram-size $(XRAM_SIZE) --code-size $(CODE_SIZE) \
           --out-fmt-ihx

obj = $(addprefix $(BUILD)/,$(notdir $(1:.c=.rel)))

APP_OBJ   := $(call obj,$(APP_SRC))
BOARD_OBJ := $(call obj,$(BOARD_SRC))
HAL_OBJ   := $(call obj,$(HAL_SRC))
PORT_OBJ  := $(call obj,$(PORT_SRC))
OBJS      := $(APP_OBJ) $(BOARD_OBJ) $(HAL_OBJ) $(PORT_OBJ)

TARGET := $(BUILD)/$(EXAMPLE)

vpath %.c examples/$(EXAMPLE) board src port/common port/$(DEVICE)

.PHONY: all clean all-targets check host-test ta-check sim-test

all: $(TARGET).hex

$(TARGET).hex: $(OBJS)
	$(CC) $(LDFLAGS) -o $(TARGET).ihx $(OBJS)
	$(PACKIHX) $(TARGET).ihx > $@
	@grep -E "^(ROM|EXTERNAL|INTERNAL)|Stack starts" $(TARGET).mem 2>/dev/null || true

$(APP_OBJ) $(BOARD_OBJ) $(HAL_OBJ): $(BUILD)/%.rel: %.c | $(BUILD)
	$(CC) $(CFLAGS) $(INC_UPPER) -c $< -o $@

$(PORT_OBJ): $(BUILD)/%.rel: %.c | $(BUILD)
	$(CC) $(CFLAGS) $(INC_PORT) -c $< -o $@

$(BUILD):
	mkdir -p $@

# ---- matrix build + verifications -------------------------------------------
EXAMPLES := $(notdir $(wildcard examples/*))

all-targets:
	@for e in $(EXAMPLES); do for d in n76e003 ms51; do for m in small medium large; do \
	  $(MAKE) --no-print-directory DEVICE=$$d MODEL=$$m EXAMPLE=$$e || exit 1; \
	done; done; done

ta-check: all-targets
	$(PYTHON) tools/check_ta.py build
	$(PYTHON) tools/check_rmw.py build

host-test:
	$(MAKE) --no-print-directory -C tests/host

sim-test:
	$(PYTHON) tests/sim/run_sim.py

check: ta-check host-test sim-test

clean:
	rm -rf build tests/sim/out
	$(MAKE) --no-print-directory -C tests/host clean
