# AD405X
no_os_sources_ifdef(CONFIG_ADC_AD405X ${CMAKE_CURRENT_SOURCE_DIR}/ad405x/ad405x.c)
no_os_sources_ifdef(CONFIG_ADC_IIO_AD405X ${CMAKE_CURRENT_SOURCE_DIR}/ad405x/iio_ad405x.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad405x)

# AD4080
no_os_sources_ifdef(CONFIG_ADC_AD4080 ${CMAKE_CURRENT_SOURCE_DIR}/ad4080/ad4080.c)
no_os_sources_ifdef(CONFIG_ADC_IIO_AD4080 ${CMAKE_CURRENT_SOURCE_DIR}/ad4080/iio_ad4080.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad4080)

# AD4170
no_os_sources_ifdef(CONFIG_ADC_AD4170 ${CMAKE_CURRENT_SOURCE_DIR}/ad4170/ad4170.c)
no_os_sources_ifdef(CONFIG_ADC_IIO_AD4170 ${CMAKE_CURRENT_SOURCE_DIR}/ad4170/iio_ad4170.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad4170)

# AD4692
no_os_sources_ifdef(CONFIG_ADC_AD4692 ${CMAKE_CURRENT_SOURCE_DIR}/ad4692/ad4692.c)
no_os_sources_ifdef(CONFIG_ADC_IIO_AD4692 ${CMAKE_CURRENT_SOURCE_DIR}/ad4692/iio_ad4692.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad4692)

# AD463X
no_os_sources_ifdef(CONFIG_ADC_AD463X ${CMAKE_CURRENT_SOURCE_DIR}/ad463x/ad463x.c)
no_os_sources_ifdef(CONFIG_ADC_IIO_AD463X ${CMAKE_CURRENT_SOURCE_DIR}/ad463x/iio_ad463x.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad463x)

# AD469X
no_os_sources_ifdef(CONFIG_ADC_AD469X ${CMAKE_CURRENT_SOURCE_DIR}/ad469x/ad469x.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad469x)

# AD4858
no_os_sources_ifdef(CONFIG_ADC_AD4858 ${CMAKE_CURRENT_SOURCE_DIR}/ad4858/ad4858.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad4858)

# AD6673
no_os_sources_ifdef(CONFIG_ADC_AD6673 ${CMAKE_CURRENT_SOURCE_DIR}/ad6673/ad6673.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad6673)

# AD6676
no_os_sources_ifdef(CONFIG_ADC_AD6676 ${CMAKE_CURRENT_SOURCE_DIR}/ad6676/ad6676.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad6676)

# AD7091R
no_os_sources_ifdef(CONFIG_ADC_AD7091R ${CMAKE_CURRENT_SOURCE_DIR}/ad7091r/ad7091r.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad7091r)

# AD7091R5
no_os_sources_ifdef(CONFIG_ADC_AD7091R5 ${CMAKE_CURRENT_SOURCE_DIR}/ad7091r5/ad7091r5.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad7091r5)

# AD7091R8
no_os_sources_ifdef(CONFIG_ADC_AD7091R8 ${CMAKE_CURRENT_SOURCE_DIR}/ad7091r8/ad7091r8.c)
no_os_sources_ifdef(CONFIG_ADC_IIO_AD7091R8 ${CMAKE_CURRENT_SOURCE_DIR}/ad7091r8/iio_ad7091r8.c)
no_os_sources_ifdef(CONFIG_ADC_IIO_AD7091R8_TRIG ${CMAKE_CURRENT_SOURCE_DIR}/ad7091r8/iio_ad7091r8_trig.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad7091r8)

# AD7124
no_os_sources_ifdef(CONFIG_ADC_AD7124 ${CMAKE_CURRENT_SOURCE_DIR}/ad7124/ad7124.c)
no_os_sources_ifdef(CONFIG_ADC_AD7124 ${CMAKE_CURRENT_SOURCE_DIR}/ad7124/ad7124_regs.c)
no_os_sources_ifdef(CONFIG_ADC_IIO_AD7124 ${CMAKE_CURRENT_SOURCE_DIR}/ad7124/iio_ad7124.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad7124)

# AD713X
no_os_sources_ifdef(CONFIG_ADC_AD713X ${CMAKE_CURRENT_SOURCE_DIR}/ad713x/ad713x.c)
no_os_sources_ifdef(CONFIG_ADC_IIO_AD713X ${CMAKE_CURRENT_SOURCE_DIR}/ad713x/iio_ad713x.c)
no_os_sources_ifdef(CONFIG_ADC_IIO_DUAL_AD713X ${CMAKE_CURRENT_SOURCE_DIR}/ad713x/iio_dual_ad713x.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad713x)

# AD717X
no_os_sources_ifdef(CONFIG_ADC_AD717X ${CMAKE_CURRENT_SOURCE_DIR}/ad717x/ad717x.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad717x)

# AD719X
no_os_sources_ifdef(CONFIG_ADC_AD719X ${CMAKE_CURRENT_SOURCE_DIR}/ad719x/ad719x.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad719x)

# AD7280A
no_os_sources_ifdef(CONFIG_ADC_AD7280A ${CMAKE_CURRENT_SOURCE_DIR}/ad7280a/ad7280a.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad7280a)

# AD738X
no_os_sources_ifdef(CONFIG_ADC_AD738X ${CMAKE_CURRENT_SOURCE_DIR}/ad738x/ad738x.c)
no_os_sources_ifdef(CONFIG_ADC_IIO_AD738X ${CMAKE_CURRENT_SOURCE_DIR}/ad738x/iio_ad738x.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad738x)
# AD738X uses standard SPI on STM32 (not SPI engine like Xilinx)
if(PLATFORM STREQUAL "stm32" AND (CONFIG_ADC_AD738X OR CONFIG_ADC_IIO_AD738X))
  target_compile_definitions(no-os PRIVATE USE_STANDARD_SPI)
endif()

# AD7490
no_os_sources_ifdef(CONFIG_ADC_AD7490 ${CMAKE_CURRENT_SOURCE_DIR}/ad7490/ad7490.c)
no_os_sources_ifdef(CONFIG_ADC_IIO_AD7490 ${CMAKE_CURRENT_SOURCE_DIR}/ad7490/iio_ad7490.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad7490)

# AD74XX
no_os_sources_ifdef(CONFIG_ADC_AD74XX ${CMAKE_CURRENT_SOURCE_DIR}/ad74xx/ad74xx.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad74xx)

# AD7606
no_os_sources_ifdef(CONFIG_ADC_AD7606 ${CMAKE_CURRENT_SOURCE_DIR}/ad7606/ad7606.c)
no_os_sources_ifdef(CONFIG_ADC_IIO_AD7606 ${CMAKE_CURRENT_SOURCE_DIR}/ad7606/iio_ad7606.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad7606)

# AD7616
no_os_sources_ifdef(CONFIG_ADC_AD7616 ${CMAKE_CURRENT_SOURCE_DIR}/ad7616/ad7616.c)
no_os_sources_ifdef(CONFIG_ADC_IIO_AD7616 ${CMAKE_CURRENT_SOURCE_DIR}/ad7616/iio_ad7616.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad7616)

# AD7689
no_os_sources_ifdef(CONFIG_ADC_AD7689 ${CMAKE_CURRENT_SOURCE_DIR}/ad7689/ad7689.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad7689)

# AD7768
no_os_sources_ifdef(CONFIG_ADC_AD7768 ${CMAKE_CURRENT_SOURCE_DIR}/ad7768/ad7768.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad7768)

# AD7768-1
no_os_sources_ifdef(CONFIG_ADC_AD7768_1 ${CMAKE_CURRENT_SOURCE_DIR}/ad7768-1/ad77681.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad7768-1)

# AD7779
no_os_sources_ifdef(CONFIG_ADC_AD7779 ${CMAKE_CURRENT_SOURCE_DIR}/ad7779/ad7779.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad7779)

# AD7780
no_os_sources_ifdef(CONFIG_ADC_AD7780 ${CMAKE_CURRENT_SOURCE_DIR}/ad7780/ad7780.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad7780)

# AD7799
no_os_sources_ifdef(CONFIG_ADC_AD7799 ${CMAKE_CURRENT_SOURCE_DIR}/ad7799/ad7799.c)
no_os_sources_ifdef(CONFIG_ADC_IIO_AD7799 ${CMAKE_CURRENT_SOURCE_DIR}/ad7799/iio_ad7799.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad7799)

# AD7866
no_os_sources_ifdef(CONFIG_ADC_AD7866 ${CMAKE_CURRENT_SOURCE_DIR}/ad7866/ad7866.c)
no_os_sources_ifdef(CONFIG_ADC_IIO_AD7866 ${CMAKE_CURRENT_SOURCE_DIR}/ad7866/iio_ad7866.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad7866)

# AD796X
no_os_sources_ifdef(CONFIG_ADC_AD796X ${CMAKE_CURRENT_SOURCE_DIR}/ad796x/ad796x.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad796x)

# AD7980
no_os_sources_ifdef(CONFIG_ADC_AD7980 ${CMAKE_CURRENT_SOURCE_DIR}/ad7980/ad7980.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad7980)

# AD799X
no_os_sources_ifdef(CONFIG_ADC_AD799X ${CMAKE_CURRENT_SOURCE_DIR}/ad799x/ad799x.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad799x)

# AD9081
no_os_sources_ifdef(CONFIG_ADC_AD9081 ${CMAKE_CURRENT_SOURCE_DIR}/ad9081/ad9081.c)
# AD9081 vendor API sources (compiled alongside the wrapper; legacy Make picked these
# up automatically via SRC_DIRS recursive wildcard — CMake needs them explicit)
no_os_sources_dir_ifdef(CONFIG_ADC_AD9081 ${CMAKE_CURRENT_SOURCE_DIR}/ad9081/api)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad9081)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad9081/api)

# AD9083
no_os_sources_ifdef(CONFIG_ADC_AD9083 ${CMAKE_CURRENT_SOURCE_DIR}/ad9083/ad9083.c)
no_os_sources_ifdef(CONFIG_ADC_IIO_AD9083 ${CMAKE_CURRENT_SOURCE_DIR}/ad9083/iio_ad9083.c)
# AD9083 vendor API sources (compiled alongside the wrapper; legacy Make picked these
# up automatically via SRC_DIRS recursive wildcard — CMake needs them explicit)
no_os_sources_dir_ifdef(CONFIG_ADC_AD9083 ${CMAKE_CURRENT_SOURCE_DIR}/ad9083/ad9083_api)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad9083)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad9083/ad9083_api)

# AD9208
no_os_sources_ifdef(CONFIG_ADC_AD9208 ${CMAKE_CURRENT_SOURCE_DIR}/ad9208/ad9208.c)
# AD9208 vendor API sources (compiled alongside the wrapper; legacy Make picked these
# up automatically via SRC_DIRS recursive wildcard — CMake needs them explicit)
no_os_sources_dir_ifdef(CONFIG_ADC_AD9208 ${CMAKE_CURRENT_SOURCE_DIR}/ad9208/ad9208_api)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad9208)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad9208/ad9208_api)

# AD9250
no_os_sources_ifdef(CONFIG_ADC_AD9250 ${CMAKE_CURRENT_SOURCE_DIR}/ad9250/ad9250.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad9250)

# AD9265
no_os_sources_ifdef(CONFIG_ADC_AD9265 ${CMAKE_CURRENT_SOURCE_DIR}/ad9265/ad9265.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad9265)

# AD9434
no_os_sources_ifdef(CONFIG_ADC_AD9434 ${CMAKE_CURRENT_SOURCE_DIR}/ad9434/ad9434.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad9434)

# AD9467
no_os_sources_ifdef(CONFIG_ADC_AD9467 ${CMAKE_CURRENT_SOURCE_DIR}/ad9467/ad9467.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad9467)

# AD9625
no_os_sources_ifdef(CONFIG_ADC_AD9625 ${CMAKE_CURRENT_SOURCE_DIR}/ad9625/ad9625.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad9625)

# AD9656
no_os_sources_ifdef(CONFIG_ADC_AD9656 ${CMAKE_CURRENT_SOURCE_DIR}/ad9656/ad9656.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad9656)

# AD9680
no_os_sources_ifdef(CONFIG_ADC_AD9680 ${CMAKE_CURRENT_SOURCE_DIR}/ad9680/ad9680.c)
no_os_sources_ifdef(CONFIG_ADC_IIO_AD9680 ${CMAKE_CURRENT_SOURCE_DIR}/ad9680/iio_ad9680.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ad9680)

# ADAQ7980
no_os_sources_ifdef(CONFIG_ADC_ADAQ7980 ${CMAKE_CURRENT_SOURCE_DIR}/adaq7980/adaq7980.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/adaq7980)

# ADAQ8092
no_os_sources_ifdef(CONFIG_ADC_ADAQ8092 ${CMAKE_CURRENT_SOURCE_DIR}/adaq8092/adaq8092.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/adaq8092)

# ADC Demo
no_os_sources_ifdef(CONFIG_ADC_DEMO ${CMAKE_CURRENT_SOURCE_DIR}/adc_demo/adc_demo.c)
no_os_sources_ifdef(CONFIG_ADC_IIO_DEMO ${CMAKE_CURRENT_SOURCE_DIR}/adc_demo/iio_adc_demo.c)
no_os_sources_ifdef(CONFIG_ADC_IIO_DEMO ${CMAKE_CURRENT_SOURCE_DIR}/adc_demo/iio_adc_demo_trig.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/adc_demo)

# ADM1177
no_os_sources_ifdef(CONFIG_ADC_ADM1177 ${CMAKE_CURRENT_SOURCE_DIR}/adm1177/adm1177.c)
no_os_sources_ifdef(CONFIG_ADC_IIO_ADM1177 ${CMAKE_CURRENT_SOURCE_DIR}/adm1177/iio_adm1177.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/adm1177)

# LTC2312
no_os_sources_ifdef(CONFIG_ADC_LTC2312 ${CMAKE_CURRENT_SOURCE_DIR}/ltc2312/ltc2312.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ltc2312)

# LTC2358
no_os_sources_ifdef(CONFIG_ADC_LTC2358 ${CMAKE_CURRENT_SOURCE_DIR}/ltc2358/ltc2358.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ltc2358)

# LTC2378
no_os_sources_ifdef(CONFIG_ADC_LTC2378 ${CMAKE_CURRENT_SOURCE_DIR}/ltc2378/ltc2378.c)
no_os_sources_ifdef(CONFIG_ADC_IIO_LTC2378 ${CMAKE_CURRENT_SOURCE_DIR}/ltc2378/iio_ltc2378.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/ltc2378)

# MAX11205
no_os_sources_ifdef(CONFIG_ADC_MAX11205 ${CMAKE_CURRENT_SOURCE_DIR}/max11205/max11205.c)
no_os_sources_ifdef(CONFIG_ADC_IIO_MAX11205 ${CMAKE_CURRENT_SOURCE_DIR}/max11205/iio_max11205.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/max11205)

# MAX14001
no_os_sources_ifdef(CONFIG_ADC_MAX14001 ${CMAKE_CURRENT_SOURCE_DIR}/max14001/max14001.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/max14001)

# MAX9611PMB
no_os_sources_ifdef(CONFIG_ADC_MAX9611PMB ${CMAKE_CURRENT_SOURCE_DIR}/max9611pmb/max9611pmb.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/max9611pmb)

# Pulsar ADC
no_os_sources_ifdef(CONFIG_ADC_PULSAR_ADC ${CMAKE_CURRENT_SOURCE_DIR}/pulsar_adc/pulsar_adc.c)
no_os_sources_ifdef(CONFIG_ADC_IIO_PULSAR_ADC ${CMAKE_CURRENT_SOURCE_DIR}/pulsar_adc/iio_pulsar_adc.c)
target_include_directories(no-os PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/pulsar_adc)
# Define USE_STANDARD_SPI for STM32 platform (pulsar_adc driver supports both xilinx with spi_engine and stm32 with no_os_spi)
if(PLATFORM STREQUAL "stm32")
    target_compile_definitions(no-os PRIVATE USE_STANDARD_SPI)
endif()
