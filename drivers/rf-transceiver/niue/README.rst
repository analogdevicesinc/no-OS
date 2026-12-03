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

Vendor API Structure
--------------------

| no-OS/drivers/rf-transceiver/niue/
| ├── common/                   ← ADI common error, HAL, logging
| ├── devices/
| │   └── adrv910x/             ← Niue device API
| │       ├── internal/
| │       ├── private/          ← Bitfield access, internal functions
| │       └── public/           ← Public API headers and sources
| ├── license/                  ← ADRV910x software license agreement
| ├── platforms/                ← Platform abstraction layer
| └── README.rst

The folders follow the structure of the ADRV910x SDK. The *common* folder
contains the error handling, logging and HAL access facilities shared by the
devices, and the *devices* folder the ADRV910x device API. Files in these two
folders must not be modified.

The *platforms* folder holds the hardware abstraction layer (HAL): the set of
function pointers the API uses to access the platform (SPI, reset pin, waits,
logging). The PS2 side of the API (``*_ps2.c``) and its platform layer
(``platforms/PS2/``, ``platforms/adi_platform_PS2.c``) are compiled into
firmware running on PS2.

License
-------

The vendor API is licensed under the ADI Software License Agreement
20240801-ADRV910X-CTSLA (``LicenseRef-ADI-ADRV910X-SLA``), and each of its
files carries that SPDX tag on its first line. The agreement is kept in
``license/`` and in ``LICENSES/proprietary/LicenseRef-ADI-ADRV910X-SLA``.

More information can be found in the ADRV910x System Development User Guide
(UG-2376), available from the :adi:`ADRV9104` product page.
