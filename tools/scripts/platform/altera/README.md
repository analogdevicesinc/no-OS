# Altera (Nios V) host-side tools

Host helpers for the Agilex 5 / Nios V no-OS builds — the counterpart of
`tools/scripts/platform/xilinx/`. The capture scripts read a capture buffer out
of on-chip memory over the **JTAG-to-Avalon master** using System Console, without
the Nios V CPU's involvement: the buffer stays in on-chip memory after the
application has finished, until the FPGA is reprogrammed or power-cycled.
`iiod_jtag_tcp.cpp` lets IIO clients reach an IIOD running over the JTAG-UART.

> **Why System Console and not a gdb server?** On WSL2 the `ash-riscv-gdb-server`
> path cannot lock the USB-Blaster over usbip. System Console is jtagd-based and
> works over usbip, so on this setup it is the only capture path that works.

## Prerequisites

- The FPGA is configured and the cable is visible to `jtagconfig` (only the local
  cable should be present — drop any remote JTAG server first).
- `system-console` is **not on PATH** by default in Quartus Pro. It lives under
  `syscon/bin`, e.g.:
  ```bash
  SC=<quartus>/syscon/bin/system-console
  ```
- Close `juart-terminal` before capturing — System Console must claim the
  USB-Blaster, and a held cable shows up as "no master service".
- The application must be past its DMA capture: for `dma_example`, wait until it
  has printed its `DMA_EXAMPLE Rx` lines.
- Python 3 with `numpy` and `matplotlib` for `plot_loopback.py` (Agg backend, so
  it runs headless).

## `memcheck.tcl` — verify the master reaches the buffer first

Prove the JTAG master can read/write the buffer address the app prints, before
trusting a capture:

```bash
$SC --cli --script=memcheck.tcl [buffer_addr]
```

It lists every master service, reads the reset vector at the on-chip-memory base
(0x10000000 — its first word identifies which ELF is loaded), and round-trips a
pattern through the tail of the buffer. Run this whenever a capture comes back
all-zero.

## `capture.tcl` — pull the buffer to CSV

```bash
$SC --cli --script=capture.tcl <start_addr> <num_of_samples> <num_of_channels> [storage_bits]
```

- `start_addr` — the address the app prints, e.g. `DMA_EXAMPLE Rx: address=0x...`.
- `num_of_samples` — **per channel**.
- `num_of_channels` — number of interleaved channels in the buffer.
- `storage_bits` — optional, **16 only** (the sole supported width).

Writes `capture_ch<N>.csv` (unsigned raw; the plotter folds to signed) into the
current directory. Each 32-bit word holds two consecutive channels' 16-bit
samples (low word → channel, high word → next channel).

## `plot_loopback.py` — FFT / loopback analysis

Reads `capture_ch<N>.csv` from a **transmit** and a **receive** directory and
produces a 4-panel figure (TX trace, RX trace, RX envelope, RX spectrum with
SYSREF-harmonic spurs, plus RX-vs-TX phase/gain).

```bash
python3 plot_loopback.py --tx <tx_dir> --rx <rx_dir> [--out zoom.png] \
                         [--channels 8] [--bin N] [--sysref-div 128]
```

- `--tx` / `--rx` — **required**; each directory must hold `capture_ch{1..N}.csv`.
- `--out` — output image (default `zoom.png`).
- `--channels` — default 8.
- `--bin` — analysis FFT bin (auto-detected from RX if omitted).
- `--sysref-div` — SYSREF divider for spur annotation (default 128).

## End-to-end example (dma_example)

```bash
cd <no-OS>
mkdir -p dma_test/rx dma_test/tx
SC=<quartus>/syscon/bin/system-console
CAP=tools/scripts/platform/altera/capture.tcl

# Addresses & geometry come from the app's console lines
# ("DMA_EXAMPLE Rx/Tx: address=0x... samples=... channels=...").
( cd dma_test/rx && "$SC" --cli --script="$CAP" <rx_addr> 16384 8 16 )
( cd dma_test/tx && "$SC" --cli --script="$CAP" <tx_addr> 16384 8 16 )

python3 tools/scripts/platform/altera/plot_loopback.py \
        --tx dma_test/tx --rx dma_test/rx --out dma_test/zoom.png
```

## `iiod_jtag_tcp.cpp` — IIO clients over the JTAG-UART

On Agilex 5 the IIO example's IIOD runs over the Nios V JTAG-UART, which the host
reaches only through Intel JTAG Atlantic (`libjtag_atlantic.so` from Quartus):
there is no `/dev/ttyUSB*` node, `juart-terminal` corrupts the binary IIOD
framing, and libiio's serial backend rejects a pseudo-terminal. This bridge opens
the JTAG-UART and serves its raw bytes on `127.0.0.1:30431`, so osc and the libiio
tools connect with the network backend.

Build once (`QUARTUS` is the `quartus/` directory of the Quartus Pro install):

```bash
g++ -O2 -Wall -o iiod_jtag_tcp tools/scripts/platform/altera/iiod_jtag_tcp.cpp \
    -L$QUARTUS/linux64 -Wl,-rpath-link,$QUARTUS/../qcore/linux64 \
    -ljtag_atlantic
```

Program the FPGA and download the IIO example ELF, do **not** open
`juart-terminal`, then:

```bash
LD_LIBRARY_PATH=$QUARTUS/linux64:$QUARTUS/../qcore/linux64 \
    ./iiod_jtag_tcp [--cable c] [--device n] [--instance n] [--port p]

osc -u ip:127.0.0.1          # once the example prints "Running IIOD server..."
iio_info -u ip:127.0.0.1
```

`--cable`, `--device` and `--instance` select the JTAG-UART as `juart-terminal`
does (default: the first one found; with more than one cable, pass `--cable 1`).
One client is served at a time; it prints the byte counts when a client
disconnects.
