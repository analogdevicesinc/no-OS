MAX34451 no-OS driver
=====================

.. no-os-doxygen::

Supported Devices
-----------------

`MAX34451 <https://www.analog.com/MAX34451>`_

`MAX34455 <https://www.analog.com/MAX34455>`_

`ADPM12160 <https://www.analog.com/ADPM12160>`_

`ADPM12200 <https://www.analog.com/ADPM12200>`_

`ADPM12250 <https://www.analog.com/ADPM12250>`_

Overview
--------

The MAX34451 is a 16-channel PMBus power-supply manager and monitor with integrated
sequencing and margining capabilities. It provides comprehensive monitoring and control
for multi-rail power systems, featuring voltage, current, and temperature monitoring
across 16 channels with programmable sequencing, margining, and fault management.

The MAX34455 is a 12-channel variant with similar functionality but reduced channel count.

The ADPM12160 is a high-performance quarter-brick DC-DC power conversion module that
delivers a fully regulated 12V/12.5V output with a continuous power level of 1600W and
a peak power capability of up to 2400W. It features a 40V to 60V input range, peak
efficiency up to 98% at half load, and comprehensive protections including
overtemperature, input undervoltage/overvoltage, input/output overcurrent, and
short-circuit detection. It uses PMBus for digital configuration and management.

The ADPM12200 is a 2000W variant with a peak power capability of up to 3000W, and
the ADPM12250 is a 2500W variant. Both share the same quarter-brick form factor and
PMBus interface as the ADPM12160.

Applications
------------

MAX34451
--------

* Multi-Rail Power System Management
* Data Center and Server Power Monitoring
* Telecommunications Equipment
* Storage Systems
* Industrial Control Systems
* System Optimization in Prototype and Production

ADPM12160
---------

* Distributed Power Architectures
* Wireless Networks and Base Stations
* Optical Network Equipment
* Enterprise Networks
* Latest-Generation ICs and Microprocessor-Powered Systems

MAX34451 Device Configuration
-----------------------------

Driver Initialization
---------------------

In order to be able to use the device, you will have to provide the support
for the communication protocol (I2C) alongside other GPIO pins if needed in the
specific application (depends on the way the device is used).

The first API to be called is **max34451_init**. Make sure that it returns 0,
which means that the driver was initialized correctly.

The initialization API uses the device descriptor and an initialization
parameter. The initialization parameter contains the **chip_id** of the device
(ID_MAX34451, ID_MAX34451NA6, ID_MAX34455, ID_ADPM12160, ID_ADPM12200, or
ID_ADPM12250) and optional GPIO parameters for the ALERT, RST, CONTROL0/CONTROL1
and FAULT0/FAULT1/FAULT2 pins. These are defined in the header file of the
driver. ALERT and the FAULTn lines are open-drain outputs of the device and are
configured as host inputs. RST and the CONTROLn pins are driven high. The
CONTROLn pins are only honored when bit 2 of ON_OFF_CONFIG is set, and their
polarity follows bit 1. The device has no dedicated power-good pin; power-good
state is reported through STATUS_MFR_SPECIFIC and STATUS_WORD.

Page Selection
--------------

The MAX34451 uses PMBus paging to access different channels. Each channel can be
selected using the **max34451_set_page** API. Use MAX34451_CHAN_ALL (0xFF) to
address all channels simultaneously for global commands.

For the ADPM12160/ADPM12200/ADPM12250, page selection determines which subsystem
is being controlled or read. Each page maps to a specific function rather than an
independent power rail:

* **Page 0, 1, 15** - Internal use (do NOT modify)
* **Page 2** - Output voltage monitoring and control
* **Page 3** - PGOOD output delay control
* **Page 4** - Output current control
* **Page 5** - Phase 1 current monitoring and control
* **Page 6** - Phase 2 current monitoring and control
* **Page 7** - Phase 3 current monitoring and control (not used by ADPM12250)
* **Page 8** - Phase 4 current monitoring and control (not used by ADPM12250)
* **Page 9** - Input voltage monitoring and control
* **Page 10** - Input current monitoring and control
* **Page 14** - READ_IOUT (0x8C) only
* **Page 18** - PCB board temperature monitoring and control

Use ADPM12XXX_CHAN_ALL (0xFF) to address all channels simultaneously. PMBus
commands issued on a given page will read or configure the subsystem associated
with that page.

VOUT Configuration
------------------

The MAX34451 monitors voltage across 16 channels. Channels 0-11 support both
monitoring and margining capabilities, while channels 12-15 are monitor-only.

Output voltage margin high and low limits can be configured using the
**max34451_vout_margin** API. This allows for testing power supply response to
voltage variations.

The OPERATION command via the **max34451_set_operation** API can be used to command
the output voltage to operate at high margin, low margin, or nominal level. The
operation modes include:

* MAX34451_OPERATION_ON_MARGIN_HIGH_ACT_FAULT - Margin to high voltage with active fault response
* MAX34451_OPERATION_ON_MARGIN_LOW_ACT_FAULT - Margin to low voltage with active fault response
* MAX34451_OPERATION_OFF - Turn channel off
* MAX34451_OPERATION_SEQ_OFF - Sequenced turn-off

Status Monitoring
-----------------

Status bytes/words of the device can be read using **max34451_read_status**
API. The available status types include:

* MAX34451_STATUS_WORD_TYPE - 16-bit status word with comprehensive fault indicators
* MAX34451_STATUS_VOUT_TYPE - Voltage-related status (OV/UV faults and warnings)
* MAX34451_STATUS_IOUT_TYPE - Current-related status (overcurrent conditions)
* MAX34451_STATUS_TEMP_TYPE - Temperature status (overtemperature warnings/faults)
* MAX34451_STATUS_CML_TYPE - Communication and memory fault status
* MAX34451_STATUS_MFR_SPECIFIC_TYPE - Manufacturer-specific status bits
* MAX34451NA6_STATUS_INPUT_TYPE - Input voltage/current status (for MAX34451NA6 and later)

Faults can be cleared using the **max34451_clear_faults** API.

Telemetry
---------

Measurements for each channel can be read using the **max34451_read_value** API.
Supported telemetry values include:

* MAX34451_VAL_VOUT - Output voltage reading
* MAX34451_VAL_IOUT - Output current reading
* MAX34451_VAL_TEMP - Temperature reading
* MAX34451_VAL_VOUT_PEAK - Peak voltage measurement
* MAX34451_VAL_VOUT_MIN - Minimum voltage measurement
* MAX34451_VAL_IOUT_PEAK - Peak current measurement
* MAX34451_VAL_TEMP_PEAK - Peak temperature measurement
* MAX34451_VAL_IOUT_AVG - Average current measurement

For MAX34451NA6 and later revisions, input monitoring is also available:

* MAX34451NA6_VAL_VIN - Input voltage reading
* MAX34451NA6_VAL_IIN - Input current reading

Timing Configuration
--------------------

The TON_DELAY command sets the time from when a start condition is received
until the output voltage starts to rise. The TOFF_DELAY command sets the time
from when a stop condition is received until the output voltage starts to fall.

These timing parameters can be configured using the **max34451_set_timing** API
with the following timing types:

* MAX34451_TON_DELAY_TYPE - Turn-on delay in milliseconds
* MAX34451_TOFF_DELAY_TYPE - Turn-off delay in milliseconds
* MAX34451_RETRY_DELAY - Fault retry delay in milliseconds

The TON_MAX_FAULT_LIMIT can also be set to trigger a fault if turn-on exceeds
a specified time.

Fault Management
----------------

The MAX34451 provides comprehensive fault detection and management:

* Overvoltage and undervoltage fault/warning limits
* Overcurrent fault/warning limits
* Overtemperature fault/warning limits
* Programmable fault responses and retry mechanisms
* System-level ALERT pin for fault indication

Fault thresholds can be configured using the ``max34451_write_word_data`` API
with appropriate PMBus commands (e.g., MAX34451_VOUT_OV_FAULT_LIMIT,
MAX34451_IOUT_OC_FAULT_LIMIT).

Values passed to ``max34451_write_word_data`` and returned by
``max34451_read_word_data`` are in milli-units, except MAX34451_IOUT_CAL_GAIN,
which is in micro-ohms (a 5 mΩ gain is ``5000``).

.. note::

   The IOUT OC WARN and FAULT limit addresses are swapped on MAX34451ETNA4 and
   earlier. The driver automatically remaps these when using Read/Write Word
   operations.

Sequencing and Margining
------------------------

Channels 0-11 support power supply sequencing with programmable turn-on and
turn-off delays. The sequencing enables controlled power-up and power-down of
multiple rails with dependency management.

Channels 0-7 use integrated PWM outputs for voltage margining, while channels
8-11 interface with DS4424 DACs for analog voltage margining control.

Bit-Level Access
----------------

For advanced configuration, the driver provides bit-level register access:

* **max34451_update_bit** - Modify a specific bit in a register
* **max34451_update_byte_bit** - Modify bits in a byte register using a mask
* **max34451_update_word_bit** - Modify bits in a word register using a mask
* **max34451_update_block_bit** - Modify bits in a 4-byte block register using a mask
* **max34451_read_bit** - Read specific bit fields from a register

These APIs allow fine-grained control over device configuration without
affecting other bits in the same register.

Software Reset
--------------

Software reset operation is available through **max34451_software_reset** API.
This resets the device to its power-on state without requiring a hardware reset.

PMBus Commands
--------------

The driver supports standard PMBus commands and manufacturer-specific commands:

* Page selection and management
* Read/write byte operations
* Read/write word operations
* Read/write block data operations
* Status monitoring
* Telemetry reading
* Configuration and control

All PMBus operations automatically handle page selection for paged commands.
Word operations also remap the IOUT OC limit addresses on MAX34451ETNA4 and
earlier (see `Fault Management`_).

MAX34451 Driver Initialization Example
--------------------------------------

To select which device variant is being used, set the **.id** field in the
initialization parameter to the appropriate chip ID:

* **ID_MAX34451** - MAX34451ETNA4 and earlier revisions
* **ID_MAX34451NA6** - MAX34451NA6+ and NA6+T revisions
* **ID_MAX34455** - MAX34455
* **ID_ADPM12160** - ADPM12160
* **ID_ADPM12200** - ADPM12200
* **ID_ADPM12250** - ADPM12250

.. code-block:: c

	struct max34451_dev *max34451_dev;
	struct no_os_i2c_init_param max34451_i2c_ip = {
		.device_id = I2C_DEVICE_ID,
		.max_speed_hz = 100000,
		.platform_ops = I2C_OPS,
		.slave_address = 0x4E,
		.extra = I2C_EXTRA,
	};

	struct max34451_init_param max34451_ip = {
		.i2c_init = &max34451_i2c_ip,
		.id = ID_MAX34451,  /* Change to the part on the bus */
		.alert_param = &alert_gpio_param,
		.rst_param = NULL,
		.control_param = { NULL, NULL },
		.fault_param = { NULL, NULL, NULL },
	};

	ret = max34451_init(&max34451_dev, &max34451_ip);
	if (ret)
		goto error;

MAX34451 no-OS IIO support
--------------------------

The MAX34451 IIO driver comes on top of the MAX34451 driver and offers support
for interfacing IIO clients through libiio.

.. note::

   The MAX34451 IIO driver supports MAX34451 (``ID_MAX34451``), MAX34451NA6
   (``ID_MAX34451NA6``) and MAX34455 (``ID_MAX34455``) only.
   ``max34451_iio_init`` returns ``-EINVAL`` for the ADPM12160, ADPM12200 and
   ADPM12250; use the core driver API for those modules.

IIO driver source files:

* :git-no-OS:`drivers/power/max34451/iio_max34451.c`
* :git-no-OS:`drivers/power/max34451/iio_max34451.h`

MAX34451 IIO Device Configuration
---------------------------------

Channel values follow the IIO convention: ``raw * scale`` gives millivolts
(VOUT, VIN), milliamperes (IOUT, IIN) or millidegrees Celsius (TEMP).

Limit, threshold and timing attributes are read and written directly in
milli-units: millivolts, milliamperes, millidegrees Celsius, and milliseconds
for delays. Writes take a base-10 integer, for example ``3300`` for 3.3 V.
Values outside the range of the underlying register are rejected with
``-ERANGE``.

Two configuration registers do not follow the milli-unit rule.
``IOUT_CAL_GAIN`` is read and written in micro-ohms: the datasheet value is
in milliohms, and the driver's ``MILLI`` scale turns it into µΩ, so a 5 mΩ
current-sense gain reads back as ``5000``. ``VOUT_SCALE_MONITOR`` is a
unitless ratio, scaled by 1000.

Input Channel Attributes
------------------------

VOUT12-15 (VOUT8-11 on MAX34455), IOUT, TEMP, VIN and IIN channels are the
input channels of the MAX34451 IIO device. Each of them has the following
channel attributes:

* ``raw - the raw value of the channel``
* ``scale - the scale value of the channel according to each specific channel``

VOUT input channels also have the following limit attributes:

* ``vout_ov_fault_limit - Overvoltage fault limit of the channel (mV)``
* ``vout_uv_fault_limit - Undervoltage fault limit of the channel (mV)``
* ``power_good_on - Power good on threshold of the channel (mV)``
* ``power_good_off - Power good off threshold of the channel (mV)``

IOUT channels also have the following limit attribute:

* ``iout_oc_fault_limit - Overcurrent fault limit of the channel (mA)``

TEMP channels also have the following limit attributes:

* ``ot_fault_limit - Overtemperature fault limit of the sensor (m°C)``
* ``ot_warn_limit - Overtemperature warning limit of the sensor (m°C)``

Output Channel Attributes
-------------------------

VOUT0-11 (VOUT0-7 on MAX34455) channels are the output channels of the
MAX34451 IIO device and each of them has the following channel attributes:

* ``raw - the raw value of the channel``
* ``scale - the scale value of the channel``
* ``enable - the enable status of the channel``
* ``enable_available - available enable options (Disabled, Enabled)``
* ``vout_margin_high - the high margin voltage of the channel (mV)``
* ``vout_margin_low - the low margin voltage of the channel (mV)``
* ``vout_ov_fault_limit - Overvoltage fault limit of the channel (mV)``
* ``vout_uv_fault_limit - Undervoltage fault limit of the channel (mV)``
* ``power_good_on - Power good on threshold of the channel (mV)``
* ``power_good_off - Power good off threshold of the channel (mV)``
* ``ton_delay - Turn-on delay of the channel (ms)``
* ``toff_delay - Turn-off delay of the channel (ms)``

Global Attributes
-----------------

The MAX34451 IIO device has the following global attributes:

* ``fault_retry - Global fault retry configuration (ms)``
* ``mfr_location - Manufacturer location string``
* ``mfr_date - Manufacturer date string``
* ``mfr_serial - Manufacturer serial number string``

Status Attributes
-----------------

Direct register access (e.g. ``iio_reg``) uses the standard PMBus addresses;
on MAX34451ETNA4 and earlier, 0x46/0x4A are remapped by the driver.

Per-rail status registers are exposed as channel attributes:

* ``status_vout - VOUT status byte (VOUT channels)``
* ``status_mfr_specific - Manufacturer-specific status byte (VOUT channels)``
* ``status_word - Status word (VOUT channels)``
* ``status_iout - IOUT status byte (IOUT channels)``
* ``status_temperature - TEMPERATURE status byte (TEMP channels)``

The MAX34451 IIO device has the following debug attribute for the device-wide
status:

* ``status_cml - CML status byte of the device``

MAX34451 IIO Driver Initialization Example
------------------------------------------

.. code-block:: c

		int ret;

		struct max34451_iio_desc *max34451_iio_desc;
		struct max34451_iio_desc_init_param max34451_iio_ip = {
			.max34451_init_param = &max34451_ip,
		};

		struct iio_app_desc *app;
		struct iio_app_init_param app_init_param = {0};

		struct iio_app_device iio_devices[] = {
			{
				.name = "max34451",
			}
		};

		ret = max34451_iio_init(&max34451_iio_desc, &max34451_iio_ip);
		if (ret)
			goto exit;

		iio_devices[0].dev = max34451_iio_desc;
		iio_devices[0].dev_descriptor = max34451_iio_desc->iio_dev;
		app_init_param.devices = iio_devices;
		app_init_param.nb_devices = NO_OS_ARRAY_SIZE(iio_devices);
		app_init_param.uart_init_params = max34451_uart_ip;

		ret = iio_app_init(&app, app_init_param);
		if (ret)
			goto remove_iio_max34451;

		ret = iio_app_run(app);

		iio_app_remove(app);

	remove_iio_max34451:
		max34451_iio_remove(max34451_iio_desc);
	exit:
		if (ret)
			pr_err("Error!\n");
		return ret;
