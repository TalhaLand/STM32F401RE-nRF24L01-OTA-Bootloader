# STM32F401RE nRF24L01 OTA Bootloader

Wireless (over-the-air) firmware update between two STM32F401RE boards using nRF24L01 radio modules. The two boards share no wires: the receiver board is updated without being touched, and a broken or interrupted transfer never leaves it without a working application.

Built with STM32CubeIDE and the STM32 HAL. The nRF24L01 driver is written from scratch (no third-party library).

## How it works

- **Board A (transmitter)** keeps the new firmware image in its own flash (staging area). When the user button is pressed, it sends the image to Board B over nRF24L01.
- **Board B (receiver)** keeps listening for an update while its normal application runs. It writes the incoming image to its staging area, checks the CRC and, if the image is valid, writes an "update ready" flag and resets.
- **Board B's bootloader** sees the flag at startup, checks the staging area CRC again, copies the image into the application area, verifies the copy and jumps to the new application.

```
 Board A                                   Board B
┌──────────────┐     nRF24L01 2.4 GHz     ┌──────────────┐
│ Bootloader   │                          │ Bootloader   │
│ Staging (new │  ──── START/DATA/END ──▶ │ Update flag  │
│  firmware)   │  ◀──── ACK / result ──── │ Staging      │
│ TX app       │                          │ RX app       │
└──────────────┘                          └──────────────┘
```

## Flash layout (STM32F401RE, 512 KB)

| Region | Address | Sector | Size |
|---|---|---|---|
| Bootloader | `0x08000000` | 0 (A: 0–1) | 16 KB (A: 32 KB) |
| Update flag (Board B only) | `0x08004000` | 1 | 16 KB |
| Staging area | `0x08008000` | 2–3 | 32 KB |
| Application | `0x08010000` | 4+ | rest |

The update flag holds a magic word (`0xA5A5A5A5`) followed by the expected CRC of the image.

## Transfer protocol

Stop-and-wait protocol. After every packet, Board A switches to RX mode and waits for Board B's answer; Board B switches to TX mode to reply and then goes back to listening.

| Packet | Type byte | Content | Reply from B |
|---|---|---|---|
| START | `1` | total bytes (32768), packet count (2048), image CRC | 2-byte sequence number |
| DATA | `2` | 2-byte sequence number + 16 bytes of data | next expected sequence number |
| END | `3` | — | 1 byte: `1` = CRC OK, `0` = CRC error |

- The whole 32 KB staging area is sent as 2048 packets of 16 bytes.
- Board B writes a packet to flash only if its sequence number is the expected one. Duplicate packets (lost ACK) are counted and ignored.
- Board A resends a packet if no valid reply arrives within the timeout. After 10 failures in a row the transfer is aborted.
- If no packet arrives for 5 seconds in the middle of a transfer, Board B drops the transfer.
- The integrity check uses the STM32 hardware CRC unit (`HAL_CRC_Calculate`) on both sides.

## Fail-safe behaviour

- **Transfer interrupted:** the old application in Board B is never touched until the full image has arrived and passed the CRC check.
- **Corrupted staging area:** the bootloader recomputes the CRC before copying. On a mismatch it clears the flag and starts the old application.
- **Power lost during the copy:** the flag is cleared only after the copied application passes its own CRC check. On the next power-up the bootloader sees the flag still set and repeats the copy.

## Project folders

| Folder | Board | Description |
|---|---|---|
| `ortak/` | both | Shared sources: nRF24L01 driver (`nrf24l01.c/.h`) and OTA / bootloader functions (`bootloader_for_nrf24l01.c/.h`) |
| `tx_bootloader_nrf24l01/` | A | Bootloader, jumps to the application at `0x08010000` |
| `tx_nrf24l01/` | A | Transmitter application. Computes the staging CRC and starts the update with the user button |
| `tx_depo_nrf24l01/` | → B | Example new firmware for Board B (blinking LED + OTA receiver). Built for `0x08010000`, then flashed into Board A's staging area |
| `RX_nrf24l01_bootloader/` | B | Bootloader: checks the update flag, copies staging → application, verifies and jumps |
| `rx_nrf24l01_user_application/` | B | Receiver application (v1): runs normally and listens for updates |
| `rx_nrf24l01_depo/` | B | Placeholder project for Board B's staging region |

All projects link to `ortak/` with a relative path (`../ortak`), so keep the folder structure as it is.

## Hardware

- 2 × NUCLEO-F401RE
- 2 × nRF24L01 module (SPI1, RF channel 110)
- USART2 (ST-Link virtual COM port) for debug messages

## Building and flashing

1. In STM32CubeIDE: **File → Import → Existing Projects into Workspace**, select this folder and import all projects.
2. Build every project.
3. **Board A:** flash `tx_bootloader_nrf24l01` and `tx_nrf24l01`. Then flash the `.bin` of `tx_depo_nrf24l01` to `0x08008000` with STM32CubeProgrammer. This is the firmware that will be sent.
4. **Board B:** flash `RX_nrf24l01_bootloader` and `rx_nrf24l01_user_application`.
5. Press the user button on Board A and follow the progress on the serial terminal (USART2).

## Tested

- Updating Board B between two LED firmwares (v1 → v2) without touching it
- Cutting power during the radio transfer and during the copy in the bootloader. Board B always came back with a working application.
