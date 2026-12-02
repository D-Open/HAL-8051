# Host unit tests of the device-independent HAL layer (gcc).
#   core_* : src/hal_core.c with a recording mock port (mock_port_core.c)
#   gpio_* : src/hal_gpio.c linked with the REAL port/common/port_gpio.c
#            running on simulated SFRs (fake/), plus hal_core.c + mock
# One binary per device capability set and configuration.

HOSTCC ?= gcc
ROOT   := ../..
CFLAGS := -std=c11 -Wall -Wextra -Werror -DHAL_HOST_TEST \
          -I. -I$(ROOT)/config -I$(ROOT)/include -I$(ROOT)/port

CORE_SRC := test_hal_core.c mock_port_core.c $(ROOT)/src/hal_core.c
GPIO_SRC := test_hal_gpio.c mock_port_core.c fake/fake_sfr.c \
            $(ROOT)/src/hal_core.c $(ROOT)/src/hal_gpio.c $(ROOT)/port/common/port_gpio.c
# fake/ first: its port_device.h replaces the device one
GPIO_INC := -Ifake -I$(ROOT)/port/common
OUT := out

# name : device dir : extra flags
CORE_VARIANTS := \
  n76e003:n76e003: \
  n76e003_eclk12m:n76e003:-DHAL_CFG_ECLK_HZ=12000000UL \
  n76e003_eclk20m:n76e003:-DHAL_CFG_ECLK_HZ=20000000UL \
  ms51:ms51: \
  ms51_eclk2m:ms51:-DHAL_CFG_ECLK_HZ=2000000UL \
  ms51_eclk24m:ms51:-DHAL_CFG_ECLK_HZ=24000000UL

GPIO_VARIANTS := \
  n76e003:n76e003: \
  n76e003_eclk12m:n76e003:-DHAL_CFG_ECLK_HZ=12000000UL \
  n76e003_nocheck:n76e003:-DHAL_CFG_PARAM_CHECK=0 \
  ms51:ms51: \
  ms51_eclk24m:ms51:-DHAL_CFG_ECLK_HZ=24000000UL

.PHONY: all clean
all:
	@mkdir -p $(OUT)
	@set -e; for v in $(CORE_VARIANTS); do \
	  name=$${v%%:*}; rest=$${v#*:}; dev=$${rest%%:*}; flags=$${rest#*:}; \
	  $(HOSTCC) $(CFLAGS) -I$(ROOT)/port/$$dev $$flags $(CORE_SRC) -o $(OUT)/core_$$name.exe; \
	  ./$(OUT)/core_$$name.exe; \
	done
	@set -e; for v in $(GPIO_VARIANTS); do \
	  name=$${v%%:*}; rest=$${v#*:}; dev=$${rest%%:*}; flags=$${rest#*:}; \
	  $(HOSTCC) $(CFLAGS) $(GPIO_INC) -I$(ROOT)/port/$$dev $$flags $(GPIO_SRC) -o $(OUT)/gpio_$$name.exe; \
	  ./$(OUT)/gpio_$$name.exe; \
	done

clean:
	rm -rf $(OUT)
