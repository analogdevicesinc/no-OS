# frame_trx example

This example demonstrates Ethernet frame transmission and loopback between
two ADIN1110 or ADIN2111 evaluation boards. One board generates and
transmits indexed frames to the other board, which loops them back. The
originating board receives the looped-back frames, checks their index
sequence, and reports the sent and received frame counts and MAC statistics
counters through a serial interface.

The example uses two boards:

1. Board 1 runs `frame_trx` (this example).
2. Board 2 runs `hw_loopback`.

## What it does

1. Initializes the ADIN1110 in OA TC6 async mode by default. Set
   `FRAME_TRX_USE_OA_TC6` to `0` for Generic SPI async with protected SPI
   (`append_crc`). Set board A's MAC-PHY SPI mode switch to match.
2. Adds the MAC filters, sets `CONFIG0.SYNC`, and registers callbacks.
   The driver already brings the PHY out of power-down during initialization.
3. Waits for the T1L link, then arms the nINT interrupt for async transfers.
4. Sends `FRAME_COUNT` frames of `FRAME_SIZE` bytes. The first 4 payload bytes
   (frame byte 14) hold a running frame index.
5. Polls the async datapath and checks the echoed RX indexes in both modes.
   The TX done callback also checks TX indexes in Generic SPI mode; OA TC6
   completions have no payload, so the callback only counts them.
6. Prints MAC statistics every 2 s and reports the final result. Async
   datapath errors fail the test with `-EIO`. If no
   submission, TX completion, or RX echo makes progress for 10 s, the test
   fails with `-ETIMEDOUT`, including while waiting for the final echoes.

The link partner must send the frames back. Flash the `hw_loopback` variant
(`src/examples/hw_loopback`) on a second
EVAL-ADIN1110EBZ and connect the two T1L ports. Its PHY runs in MAC interface
remote loopback (`ADIN1110_PHY_LOOPBACK_MACIF_REMOTE`).
The SPI mode is local to each board; board B can use OA TC6 regardless of
which mode board A uses.

## Build

```bash
cd no-OS
# board A: frame sender / checker
python tools/scripts/no_os_build.py build \
   --project adin1110 --variant frame_trx --board adin1110ebz
# board B: hardware loopback link partner
python tools/scripts/no_os_build.py build \
   --project adin1110 --variant hw_loopback --board adin1110ebz
```

Start board B first. Board B prints `Port 1 link up` once the boards connect,
then loops frames back without any host processing.

Board A can be an ADIN2111: build the `frame_trx_2111` variant with
`--board adin2111ebz`. `CONFIG_ADIN1110_FRAME_TRX_PORT` selects Port 1 or 2.

Board B can also be an ADIN2111: build the `hw_loopback_2111` variant (or set
`CONFIG_ADIN1110_HW_LOOPBACK_ADIN2111`). Both ports are put in remote loopback
and report their link separately, so board A can connect to either port.

| Macro | Meaning |
|---|---|
| `FRAME_TRX_USE_OA_TC6` | `1` for OA TC6 async (default), `0` for Generic SPI async |
| `FRAME_COUNT` | Frames to send, 0 = run forever |
| `FRAME_SIZE` | Frame length without FCS, 64 to 1518 |
| `MAX_OUTSTANDING_FRAMES` | Frames that can be sent but not yet received (defaults to the RX queue length) |

## Using the API

### 1. Initialize

```c
struct adin1110_desc *adin1110;
struct adin1110_init_param ip = {
	.chip_type = ADIN1110,		/* or ADIN2111 */
   .reset_gpio = &adin1110_reset_gpio,
	.mac_address = {0x00, 0xE0, 0x22, 0xFE, 0xDA, 0xC9},
   .append_crc = !FRAME_TRX_USE_OA_TC6,
   .oa_tc6_spi = FRAME_TRX_USE_OA_TC6,
   .oa_tc6_async = FRAME_TRX_USE_OA_TC6,
   .std_spi_async = !FRAME_TRX_USE_OA_TC6,
	.sw_fcs = false,		/* true: host computes and checks the FCS */
};

ret = adin1110_spi_init(&ip);		/* platform: fills ip.comm_desc */
ret = adin1110_init(&adin1110, &ip);
```

If `reset_gpio` is NULL, `adin1110_init()` resets the device over SPI. Retry
`adin1110_init()` if the MACPHY can be slow to power up.

### 2. Configure, then sync

Do these calls **before** `adin1110_sync_config()`:

```c
adin1110_set_mac_addr(adin1110, other_mac);	/* more DA filters */
adin1110_broadcast_filter(adin1110, true);	/* pass broadcast to host */
adin1110_set_promisc(adin1110, 0, true);	/* or accept everything */
adin1110_ts_enable(adin1110, ADIN1110_MAC_TS_FORMAT_64B_1588);
adin1110_set_fifo_size(adin1110, sizes);
adin1110_set_cut_through_mode(adin1110, tx, rx, p2p);

adin1110_sync_config(adin1110);		/* the MAC starts passing frames */
```

Call `adin1110_sync_config()` again after `adin1110_mac_reset()` or
`adin1110_sw_reset()`.

### 3. Callbacks

```c
static void cb(void *arg, enum adin1110_event event, void *data);

adin1110_register_callback(adin1110, ADIN1110_EVT_TX_DONE, cb, arg);
```

| Event | `data` |
|---|---|
| `ADIN1110_EVT_TX_DONE` | `struct adin1110_eth_buff *`; OA TC6 supplies length and port only, without payload |
| `ADIN1110_EVT_TX_ERROR` | `struct adin1110_eth_buff *`; do not assume payload is available |
| `ADIN1110_EVT_RX_DONE` / `_RX_ERROR` | `struct adin1110_eth_buff *`, the frame that was received or dropped |
| `ADIN1110_EVT_LINK_CHANGE`, `_TIMESTAMP_RDY`, `_STATUS` | `struct adin1110_status *` |

With `std_spi_async` and DMA, the callbacks run in the SPI DMA interrupt.
Otherwise they run from `adin1110_poll()`. Keep them short. The `data` pointer
is valid only during the call.

Status events (link change, time stamp, errors) are read from the interrupt
status. To get them, connect nINT to an interrupt and call `adin1110_irq(desc)`
from its handler. Without nINT, the driver polls the RX FIFOs and does not
report these events. In that case, poll `adin1110_get_link_status()`.

### 4. Transmit

```c
uint8_t payload[1500];
struct adin1110_eth_buff tx = {
	.len = ADIN1110_ETH_HDR_LEN + sizeof(payload),	/* without FCS */
	.ethertype = {0x08, 0x00},
	.payload = payload,
};
memcpy(tx.mac_dest, dst, ADIN1110_ETH_ALEN);
memcpy(tx.mac_source, src, ADIN1110_ETH_ALEN);

ret = adin1110_write_fifo(adin1110, 0, &tx);
if (ret == -EAGAIN)
	;	/* no free TX frame / FIFO room: retry later */
```

- In `std_spi_async` mode, the frame is copied into a driver TX frame, so the
  caller's buffer can be reused when the call returns. The SPI write happens
  later and is reported with `ADIN1110_EVT_TX_DONE`.
- `adin1110_tx_ready()` tells whether a frame would be accepted.
- `adin1110_write_fifo_egress()` also captures the egress time stamp.
- ADIN2111: `adin2111_submit_tx_frame()` sends to port 1, port 2, the learned
  port (`ADIN2111_TX_PORT_AUTO`), or both (`ADIN2111_TX_PORT_FLOOD`).

### 5. Receive

```c
uint8_t rx_payload[ADIN1110_ETH_MAX_LEN];
struct adin1110_eth_buff rx = { .payload = rx_payload };

do {
	ret = adin1110_read_fifo(adin1110, 0, &rx);
	if (!ret && rx.len)
		handle(&rx);	/* rx.len includes the 14 byte header */
} while (!ret && rx.len);
```

- `rx.len == 0` means that no frame is waiting.
- In `std_spi_async` mode, the driver reads frames into its own RX queue
  (`ADIN1110_RX_QUEUE_LEN` frames). `adin1110_read_fifo()` copies the oldest
  frame out and gives its buffer back. Call it often. A full RX queue makes
  the MAC drop frames (`RX_DROP_FULL_CNT`).
- `rx.port`, `rx.prio`, `rx.timestamp_valid` / `rx.timestamp`, and
  `rx.fcs_error` are set by the driver.
- With `rx_hi_prio`, use `adin1110_read_fifo_prio()` to read high-priority
  frames first.

### 6. Run the datapath

The datapath runs from `adin1110_read_fifo()` and `adin1110_write_fifo()`, and
from the DMA completion interrupt. If the application does neither for some
time, call `adin1110_poll(desc)` from the main loop. `adin1110_xfer_in_flight()`
tells whether a DMA burst is still running, for example before sleeping.
`adin1110_get_datapath_error()` returns SPI errors hit in interrupt context.

### 7. Status and statistics

```c
enum adin1110_phy_link_status link;
struct adin1110_mac_stat_counter stats;

adin1110_get_link_status(adin1110, 0, &link);	/* ADIN1110_PHY_LINK_STATUS_UP */
adin1110_get_stat_counters(adin1110, 0, &stats);	/* RX/TX, errors, drops */
```

The PHY API also includes `adin1110_set_loopback_mode()`, `adin1110_get_mse_link_quality()`,
`adin1110_frame_gen_*()`, `adin1110_frame_chk_*()`, `adin1110_an_*()`, and `adin1110_led_*()`.
They take the port as an argument. ADIN1110 always uses port 0.

### 8. Clean up

```c
adin1110_remove(adin1110);
```
