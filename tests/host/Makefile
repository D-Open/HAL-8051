# Host unit tests of the device-independent HAL layer (gcc, mock port).
# One binary per device capability set and ECLK configuration.

HOSTCC ?= gcc
ROOT   := ../..
CFLAGS := -std=c11 -Wall -Wextra -Werror -DHAL_HOST_TEST \
          -I. -I$(ROOT)/config -I$(ROOT)/include -I$(ROOT)/port

SRC := test_hal_core.c mock_port_core.c $(ROOT)/src/hal_core.c
OUT := out

# name : device dir : extra flags
VARIANTS := \
  n76e003:n76e003: \
  n76e003_eclk12m:n76e003:-DHAL_CFG_ECLK_HZ=12000000UL \
  n76e003_eclk20m:n76e003:-DHAL_CFG_ECLK_HZ=20000000UL \
  ms51:ms51: \
  ms51_eclk2m:ms51:-DHAL_CFG_ECLK_HZ=2000000UL \
  ms51_eclk24m:ms51:-DHAL_CFG_ECLK_HZ=24000000UL

.PHONY: all clean
all:
	@mkdir -p $(OUT)
	@set -e; for v in $(VARIANTS); do \
	  name=$${v%%:*}; rest=$${v#*:}; dev=$${rest%%:*}; flags=$${rest#*:}; \
	  $(HOSTCC) $(CFLAGS) -I$(ROOT)/port/$$dev $$flags $(SRC) -o $(OUT)/$$name.exe; \
	  ./$(OUT)/$$name.exe; \
	done

clean:
	rm -rf $(OUT)
