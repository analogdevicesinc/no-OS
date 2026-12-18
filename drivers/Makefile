CC = arm-none-eabi-gcc

SKIPDIR = -path ./platform -prune -o \
	-path ./axi_core -prune -o \
	-path ./rf-transceiver/navassa -prune -o \
	-path ./adc/ad9081 -prune -o \
	-path ./rf-transceiver/madura -prune -o	\
	-path ./rf-transceiver/koror -prune -o	\
	-path ./rf-transceiver/palma -prune -o	\
	-path ./rf-transceiver/niue -prune -o	\
	-path ./rf-transceiver/talise -prune -o \
	-path ./rf-transceiver/ad9088 -prune -o	\
	-path ./net/oa_tc6 -prune -o \
	-path ./motor/tmc5240 -prune -o \
	-path ./capi_axi_core -prune -o

INCLUDES = -I../include/ \
	 -I../projects/drivers/util/ \
	 -I./dac/ad917x/ad917x_api/ \
	 -I../projects/ad9361/src/ \
	 -I./adc/ad9208/ad9208_api \
	 -I./adc/ad9083/ad9083_api \
	 -I../projects/ad9083/src/uc \
	 -I./axi_core/axi_adc_core \
	 -I./axi_core/axi_dac_core \
	 -I./axi_core/spi_engine \
	 -I./axi_core/axi_dmac \
	 -I./axi_core/clk_axi_clkgen \
	 -I./axi_core/jesd204 \
	 -I./platform/xilinx \
	 -I../projects/adrv9009/src/devices/adi_hal \
	 -I../projects/adrv9009/profiles/tx_bw100_ir122p88_rx_bw100_or122p88_orx_bw100_or122p88_dc122p88 \
	 -I../iio \
	 -I./display \
	 -I./rf-transceiver/talise/api \
	 -I./rf-transceiver/talise/firmware \
	 -I./net/oa_tc6 \
	 -I./gmsl/common \
	 -I./gmsl/serializer \
	 -I./gmsl/deserializer \
	 -I./gmsl/gmsl_dbg

IIOD_FLAGS += -DIIO_SUPPORT

CFLAGS = -c -Wall -Wformat=0 -D__int64_t_defined=1 $(IIOD_FLAGS) $(INCLUDES) -Werror=implicit-function-declaration

SRCS = $(shell find . $(SKIPDIR) -name '*.c')
OBJS = $(SRCS:.c=.o)

%.o:%.c
	@echo CC $(notdir $<)
	@$(CC) -c $< $(CFLAGS)

all: $(OBJS)

clean:
	rm -f *.o
