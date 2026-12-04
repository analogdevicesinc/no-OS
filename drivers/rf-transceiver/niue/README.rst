ADRV910x (Niue) no-OS Driver
============================

.. no-os-doxygen::

Supported Devices
-----------------

* :adi:`ADRV9104`

Overview
--------

The ADRV9104 is a highly integrated RF transceiver with an integrated
application processor. It has a single-channel transmitter, dual-channel
receivers, integrated synthesizers and digital signal processing functions,
and is optimized for low power narrowband applications such as portable and
battery powered equipment.

The ADRV9104 operates from 70 MHz to 6000 MHz, covering the VHF, UHF,
industrial, scientific and medical (ISM) and cellular frequency bands in
narrowband and wideband operation, and supports both TDD and FDD operation.

The transceiver consists of three direct conversion signal paths. The
dedicated narrowband receiver path supports up to 2 MHz of RF signal
bandwidth and the wideband receiver path up to 40 MHz. Each receiver and
transmitter subsystem includes DC offset correction (RX), LO leakage
correction (TX), quadrature error correction (QEC) and programmable digital
filters. The transmitter has internal modulator functions supporting FSK and
QPSK/CQPSK modulation for typical land mobile radio standards.

The fully integrated fractional-N PLLs provide the frequency synthesis for
the transmitter, receiver and clock sections, and can interface with an
external VCO. The device also includes a low power digital predistortion
(DPD) engine, and low power sleep and monitor modes.

The ADRV9104 hosts a second processor, Processor Subsystem 2 (PS2), designed
for user application specific programming: an ARM Cortex-M4 with up to 928 kB
of usable memory, running at up to 200 MHz, with hardware accelerators and
multiple peripheral interfaces.

The device is controlled over a standard 4-wire serial port. Data is
exchanged over a configurable CMOS or LVDS serial synchronous interface (SSI).

Applications
------------

* Land mobile radio: analog FM, DMR, P25, TETRA
* Low power, portable and battery powered narrowband equipment
* VHF, UHF, ISM and cellular band applications
* TDD and FDD narrowband and wideband applications

Driver Structure
----------------

| no-OS/drivers/rf-transceiver/niue/
| ├── adrv910x.c                ← no-OS driver
| ├── adrv910x.h
| ├── adrv910x_conv.c           ← SSI configuration of the AXI cores
| ├── adrv910x_firmware.cmake   ← Links the firmware images into a project
| ├── common/                   ← ADI common error, HAL, logging
| ├── devices/
| │   └── adrv910x/             ← Niue device API
| │       ├── internal/
| │       ├── private/          ← Bitfield access, internal functions
| │       └── public/           ← Public API headers and sources
| ├── firmware/                 ← PS1 ARM firmware and stream images
| ├── license/                  ← ADRV910x software license agreement
| ├── platforms/                ← Platform abstraction layer
| └── README.rst

The folders follow the structure of the ADRV910x SDK. The *common* folder
contains the error handling, logging and HAL access facilities shared by the
devices, and the *devices* folder the ADRV910x device API. Files in these two
folders must not be modified.

The *platforms* folder holds the hardware abstraction layer (HAL): the set of
function pointers the API uses to access the platform (SPI, reset pin, waits,
logging). In no-OS these function pointers are defined by the project, in
``src/common/hal/no_os_platform.c``, so ``platforms/adi_platform.c`` is not
built. The PS2 side of the API (``*_ps2.c``) and its platform layer
(``platforms/PS2/``, ``platforms/adi_platform_PS2.c``) are part of the tree
but not built either: they are compiled into firmware running on PS2.

License
-------

The vendor API is licensed under the ADI Software License Agreement
20240801-ADRV910X-CTSLA (``LicenseRef-ADI-ADRV910X-SLA``), and each of its
files carries that SPDX tag on its first line. The agreement is kept in
``license/`` and in ``LICENSES/proprietary/LicenseRef-ADI-ADRV910X-SLA``.

ADRV910x Device Configuration
-----------------------------

Driver Initialization
~~~~~~~~~~~~~~~~~~~~~

``adrv910x_init()`` runs the API initialization sequence described in the
ADRV910x System Development User Guide:

* Analog initialization: ``adi_adrv910x_InitAnalog()`` sets up the device
  and validates the profile.
* Resource loading: the stream image, the PS1 ARM image, the profile, the
  PFIR coefficients and the RX gain and TX attenuation tables are written to
  the device, then the ARM is started.
* Radio initialization: carrier frequencies and LO PLL loop filters.
* Initial calibrations: ``adi_adrv910x_cals_InitCals_Run()``. The channels
  then move from STANDBY to CALIBRATED.
* The enabled channels are moved to RF_ENABLED, or to PRIMED with TDD
  profiles. The application can then move them to RF_ENABLED with
  ``adrv910x_ensm_mode_set()``.

The AXI ADC/DAC cores of the enabled ports are then configured according to
the SSI settings of the profile, and the SSI clock and data delays of every
enabled port are tuned (see `Data Interface (SSI)`_).

The profile, the firmware images and the tables are passed in
``struct adrv910x_init_param``. The AXI ADC and DAC cores must be allocated
with ``axi_adc_init_begin()`` and ``axi_dac_init_begin()`` before
``adrv910x_init()``, and finalized with ``axi_adc_init_finish()`` and
``axi_dac_init_finish()`` after it.

``adrv910x_remove()`` closes the device with ``adi_adrv910x_HwClose()``, which
releases the resources the platform layer opened in ``adrv910x_init()``.

The PS1 ARM firmware and the stream image are the vendor binaries in
``firmware/`` (``adrv9104_arm_fw.bin``, ``adrv9104_stream.bin``). A project
links them in with ``adrv910x_add_firmware()`` from ``adrv910x_firmware.cmake``
(``ARM_FW`` and ``STREAM`` select other images) and passes them to the driver
with the ``ADRV910X_FW_START()`` and ``ADRV910X_FW_SIZE()`` macros.

SPI Settings
~~~~~~~~~~~~

The SPI interface of the device is configured from the
``adi_adrv910x_SpiSettings_t`` structure, which the project provides through
``adrv910x_spi_settings_get()``:

* ``msbFirst``: most (1) or least (0) significant bit first.
* ``enSpiStreaming``: SPI streaming, a software feature that improves the SPI
  throughput of multibyte transfers.
* ``autoIncAddrUp``: address auto-increment (1) or auto-decrement (0), used
  with SPI streaming.
* ``fourWireMode``: 4-wire (1) or 3-wire (0) SPI.
* ``cmosPadDrvStrength``: CMOS pad drive strength.

Channel State and Enable Mode
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

After power-up the device is in the STANDBY state, and moves to CALIBRATED
once the initial calibrations succeed. From CALIBRATED, a channel is moved to
PRIMED, ready for operation, and then to RF_ENABLED to start transmitting or
receiving. Moving back to STANDBY is not supported without a device reset.

``adrv910x_ensm_mode_set()`` moves a port (``ADRV910X_RX1``, ``ADRV910X_RX2``
or ``ADRV910X_TX``) between CALIBRATED, PRIMED and RF_ENABLED, using
``adi_adrv910x_Radio_Channel_Prime()`` and
``adi_adrv910x_Radio_Channel_EnableRf()``. ``adrv910x_ensm_mode_get()`` reads
the state back.

``adrv910x_port_en_mode_set()`` selects how a port reaches RF_ENABLED: in SPI
mode, over the SPI bus; in PIN mode, by toggling its enable pin (RX1_EN,
RX2_EN, TX_EN). State changes through ``adrv910x_ensm_mode_set()`` require SPI
mode.

Data Interface (SSI)
~~~~~~~~~~~~~~~~~~~~

The SSI has up to two receive channels and one transmit channel. Each can be
configured as CMOS (CSSI), for narrow RF bandwidths and low data rates, or as
LVDS (LSSI), for higher data rates:

* CSSI: 1 lane or 4 lanes, SDR or DDR, clock up to 80 MHz, up to 20 MHz I/Q
  sample rate (4 lanes, DDR).
* LSSI: 1 lane (I/Q on one lane) or 2 lanes (I and Q on separate lanes),
  always DDR, clock up to 491.52 MHz, up to 61.44 MHz I/Q sample rate
  (2 lanes).

The SSI type and lanes come from the profile and must match the HDL design:
``adrv910x_axi_ssi_configure()`` checks the CMOS/LVDS type of every enabled
port against its own AXI core, as the HDL sets it per core (in the CMOS
design, RX1 stays LVDS), and programs their lanes, data rate and TX clock
ratio. When the HDL drives the TX SSI clock from an RX port, the TX and RX
interface sample rates of the profile must be equal.

``adrv910x_intf_tuning()`` then tunes the SSI of every enabled port: a test
pattern is sent (by the device for RX, by the AXI DAC core for TX) while the
clock and data delays are swept, and the clock delay with the widest passing
data delay window is kept, with the data delay in its middle. The pass/fail
grid is printed. A port that cannot be tuned keeps its default delays.

Carrier and Gain Control
~~~~~~~~~~~~~~~~~~~~~~~~

* ``adrv910x_carrier_freq_set()`` / ``adrv910x_carrier_freq_get()``: LO
  frequency of a port. Ports sharing an LO are retuned together.
* ``adrv910x_hardware_gain_set()`` / ``adrv910x_hardware_gain_get()``: RX gain
  or TX attenuation, in mdB.
* ``adrv910x_gain_control_mode_set()`` / ``_get()``: RX gain control mode:
  SPI, pin or automatic (AGC).
* ``adrv910x_digital_gain_control_mode_set()`` / ``_get()``: RX interface
  gain control mode.
* ``adrv910x_atten_control_mode_set()`` / ``_get()``: TX attenuation control
  mode.

Status and Calibrations
~~~~~~~~~~~~~~~~~~~~~~~

* ``adrv910x_sampling_frequency_get()``: sample rate of a port.
* ``adrv910x_rf_bandwidth_get()``: RF bandwidth of a port.
* ``adrv910x_rssi_get()``: RX RSSI, in mdB.
* ``adrv910x_track_cal_get()`` / ``adrv910x_track_cal_set()``: tracking
  calibrations.

Debug
~~~~~

* ``adrv910x_reg_read()`` / ``adrv910x_reg_write()``: device register access.
* ``adrv910x_api_version_get()``: version of the device API.
* ``adrv910x_rx_agc_get()``: RX AGC configuration.
* ``adrv910x_ssi_delays_set()`` / ``adrv910x_ssi_delays_get()``: SSI clock
  and data delays.

ADRV910x Driver Initialization Example
--------------------------------------

.. code-block:: C

	struct adrv910x_init_param init_param = {
		.dev_clk = dev_clk,
		.dev_clk_frequency_hz = 38400000,
		.clk_out_divisor = ADI_ADRV910X_DEVICECLOCKDIVISOR_BYPASS,
		.device_profile = &profile_PS1,
		.pfbuf = pfirBuffer,
		.rx_gain_table = gainTableRows_RX_1_CORRECTION_TABLE,
		.tx_atten_table = attenTableRows,
		.arm_binary_ptr = ADRV910X_FW_START(arm_fw_bin),
		.arm_binary_size = ADRV910X_FW_SIZE(arm_fw_bin),
		.stream_binary_ptr = ADRV910X_FW_START(stream_bin),
		.stream_binary_size = ADRV910X_FW_SIZE(stream_bin),
		.rx_carrier_hz[ADRV910X_RX1] = 450000000,
		.tx_carrier_hz = 450000000,
	};
	struct adrv910x_rf_phy phy = { 0 };
	int ret;

	phy.adrv910x = &adrv910x_device;
	phy.adrv910x->common.devHalInfo = &phy.hal;

	ret = axi_adc_init_begin(&phy.rx1_adc, &rx1_adc_init);
	if (ret)
		return ret;

	ret = axi_dac_init_begin(&phy.tx1_dac, &tx1_dac_init);
	if (ret)
		return ret;

	ret = adrv910x_init(&phy, &init_param);
	if (ret)
		return ret;

	/* Control RX1 over SPI and move it to RF_ENABLED */
	ret = adrv910x_port_en_mode_set(&phy, ADRV910X_RX1,
					ADI_ADRV910X_SPI_MODE);
	if (ret)
		return ret;

	ret = adrv910x_ensm_mode_set(&phy, ADRV910X_RX1,
				     ADI_ADRV910X_CHANNEL_RF_ENABLED);
	if (ret)
		return ret;

	ret = axi_adc_init_finish(phy.rx1_adc);
	if (ret)
		return ret;

More information can be found in the ADRV910x System Development User Guide
(UG-2376), available from the :adi:`ADRV9104` product page.

ADRV910x no-OS IIO Support
--------------------------

The ADRV910x IIO support is based on the AXI ADC and AXI DAC IIO drivers:
every enabled RX port is exposed as an IIO device with a capture buffer, and
the TX port as an IIO device with a transmit buffer. See the
``iio_example`` of the ``adrv910x`` project.
