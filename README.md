# STM32F756ZG Custom Bare-Metal UART Bootloader

A custom bare-metal bootloader developed for the **STM32F756ZG** microcontroller, implementing UART-based firmware updates through internal Flash programming.

The bootloader is developed using self-written peripheral drivers, a custom UART communication protocol and a Python-based PC application for firmware transfer.

The project explores and implements MCU boot flow, Flash memory organization, application relocation, boot-mode selection, firmware programming and application handover without relying on STM32 HAL or LL drivers.

## Project Overview

The bootloader provides a mechanism to update application firmware over UART without requiring an external programmer for every firmware update.

A Python-based PC application loads an Intel HEX (`.hex`) firmware file, extracts the application data and transfers it to the STM32 in chunks.

The bootloader receives and processes these commands, erases the application Flash region, programs the received firmware and supports transferring execution to the newly programmed application.

The complete firmware update workflow has been implemented and tested on the NUCLEO-F756ZG development board.

## System Architecture

The system consists of three main components:

```text
          HOST PC
       Python GUI
           |
           | Intel HEX
           | Firmware Data
           |
       UART Interface
           |
           v
    STM32F756ZG MCU
           |
      BOOTLOADER
           |
    Command Processing
           |
     Flash Operations
           |
    Application Flash
           |
    Application Handover
           |
           v
       APPLICATION
```

The firmware follows a layered architecture:

```text
          Application
               |
            Services
               |
             ECAL
               |
             MCAL
               |
       Bare-Metal Drivers
```

## 1. Flash Memory Organization

The bootloader and application occupy separate regions of the STM32 internal Flash memory.

```text
       STM32F756ZG FLASH MEMORY

0x08000000  +---------------------------+
            |                           |
            |        BOOTLOADER         |
            |                           |
0x08018000  +---------------------------+
            |                           |
            |                           |
            |        APPLICATION        |
            |                           |
            |                           |
            +---------------------------+
```

| Region | Start Address |
|---|---|
| Bootloader | `0x08000000` |
| Application | `0x08018000` |

The application is linked to start at `0x08018000`, using a dedicated linker script.

The application offset is 96 KB from the beginning of Flash.

Separate linker configurations ensure that the bootloader and application are built for their respective memory regions.

## 2. Boot Mode Selection

The bootloader performs its boot decision logic after reset.

Two conditions determine whether the MCU remains in bootloader mode or transfers execution to the application:

1. Physical boot button status.
2. Application presence marker stored at a predefined Flash location.

### Boot Decision Flow

```text
                    RESET
                      |
                      v
              Check Boot Button
                      |
               +------+------+
               |             |
             PRESSED      RELEASED
               |             |
               v             v
          BOOTLOADER    Check Application
                         Presence Marker
                              |
                       +------+------+
                       |             |
                      VALID        INVALID
                       |             |
                       v             v
                  JUMP TO       BOOTLOADER
                 APPLICATION
```

**Boot decision:**

- Button pressed: Remain in bootloader mode.
- Button released and application marker valid: Jump to application.
- Button released and application marker invalid: Remain in bootloader mode.

This provides a physical mechanism to enter bootloader mode for firmware updates while supporting automatic application startup during normal operation.

## 3. Application Handover

The application vector table is located at `0x08018000`.

The bootloader implements application handover by configuring the Cortex-M7 execution environment for the relocated application.

During handover, the bootloader:

1. Reads the application's initial Main Stack Pointer (MSP) from its vector table.
2. Reads the application's Reset Handler address.
3. Stores the Reset Handler in a function pointer.
4. Updates the Vector Table Offset Register (VTOR) to the application vector table.
5. Loads the application's initial MSP.
6. Transfers execution to the application's Reset Handler.

### Handover Sequence

```text
          BOOTLOADER
               |
               v
      Application Base Address
          0x08018000
               |
               v
       Read Initial MSP
               |
               v
      Read Reset Handler
               |
               v
          Update VTOR
               |
               v
           Load MSP
               |
               v
        Call Reset Handler
               |
               v
          APPLICATION
```

This allows the relocated application to execute using its own startup code, stack pointer and interrupt vector table.

The handover mechanism has been successfully tested on hardware.

## 4. UART Bootloader Communication Protocol

The bootloader communicates with the PC application through USART using a custom command-based communication protocol.

### Communication Frame

The protocol uses the following frame structure:

```text
+---------+---------+---------+----------+----------+
|   SOF   |   CMD   |   LEN   | PAYLOAD  | CHECKSUM |
+---------+---------+---------+----------+----------+
```

| Field | Description |
|---|---|
| SOF | Start-of-frame identifier (`0xA5`) |
| CMD | Command identifier |
| LEN | Payload length |
| PAYLOAD | Command-specific data |
| CHECKSUM | XOR-based checksum |

The checksum is calculated using the command, length and payload fields.

### Supported Commands

| Command | Command ID | Description |
|---|---:|---|
| `BL_GET_VER` | `0x51` | Retrieve bootloader version |
| `BL_FLASH_ERASE` | `0x56` | Erase application Flash |
| `BL_MEM_WRITE` | `0x57` | Program firmware into internal Flash |
| `BL_GO_TO_ADDR` | `0x55` | Transfer execution to an application address |

The bootloader processes incoming commands and sends corresponding responses to the PC application.

An XOR-based checksum is used for communication frame validation.

## 5. Firmware Update Workflow

The firmware update process starts from the PC-side Python GUI.

The GUI loads an Intel HEX file, extracts the firmware data and divides it into chunks for UART transmission.

### Firmware Update Sequence

```text
             PYTHON GUI
                  |
                  v
           Select HEX File
                  |
                  v
         Parse Intel HEX Data
                  |
                  v
          Establish UART Link
                  |
                  v
        Get Bootloader Version
                  |
                  v
        Erase Application Flash
                  |
                  v
        Split Firmware into Chunks
                  |
                  v
           Transmit Firmware
                  |
                  v
        Validate Frame Checksum
                  |
                  v
          Program Internal Flash
                  |
                  v
         Programming Complete
                  |
                  v
           Launch Application
```

### Flash Programming

The self-developed Flash driver supports:

- Flash unlock and lock operations.
- Flash sector erase.
- Flash status and error checking.
- Byte programming.
- Word programming.

Both byte and word programming modes are implemented in the driver. The current firmware transfer implementation uses byte programming.

The firmware is programmed into the application Flash region beginning at `0x08018000`.

## 6. PC-Side Firmware Update GUI

A Python-based GUI was developed with AI assistance to provide a convenient interface for interacting with the bootloader.

The GUI implements the PC-side interaction with the documented UART communication protocol.

### GUI Features

- COM port selection.
- UART connection to the target.
- Intel HEX firmware selection.
- Bootloader version retrieval.
- Application Flash erase.
- Firmware transfer.
- Transfer progress indication.
- Device responses and debug logs.

The GUI provides a convenient way to perform firmware updates without manually entering bootloader commands through a serial terminal.

## 7. Bare-Metal Driver Development

The bootloader is built using self-developed peripheral drivers instead of STM32 HAL or LL libraries.

The drivers are maintained in a separate repository and integrated into this project through a Git submodule.

### Drivers Used

| Driver | Functionality |
|---|---|
| USART | UART communication |
| Timer | Timing and delay operations |
| Flash | Internal Flash erase and programming |
| GPIO | Push-button and LED control |
| Watchdog | Watchdog functionality |

Driver development is maintained separately:

**[STM32F756ZG Bare-Metal Driver Development](https://github.com/Likith025/STM32F756ZG-Bare-Metal-Driver-Development)**

## 8. Hardware Demonstration

The project uses two onboard LEDs to indicate the currently executing firmware.

| LED | Indication |
|---|---|
| Red LED | Steady ON – Bootloader execution |
| Blue LED | Blinking – Application execution |

These indications provide a simple visual confirmation of the transition between bootloader and application execution.

The complete update workflow has been validated on the NUCLEO-F756ZG hardware, including:

- Bootloader entry through the physical button.
- UART communication with the PC.
- Bootloader version retrieval.
- Application Flash erase.
- Firmware transfer and programming.
- Successful application execution after handover.

## Hardware and Development Tools

| Category | Details |
|---|---|
| Microcontroller | STM32F756ZG |
| Development Board | NUCLEO-F756ZG |
| Architecture | ARM Cortex-M7 |
| Firmware Approach | Bare-metal |
| Communication | USART |
| Firmware Format | Intel HEX |
| Flash | Internal MCU Flash |
| IDE | STM32CubeIDE |
| Debugger | ST-LINK |
| PC Application | Python GUI |
| Version Control | Git |

## Repository Structure

```text
STM32F756ZG-Custom-Bootloader/
│
├── Application/
├── Services/
├── ECAL/
├── MCAL/
├── Drivers/
│   └── STM32F756ZG-Bare-Metal-Driver-Development/
├── Inc/
├── Src/
└── README.md
```

## Getting Started

### 1. Clone the Repository

```bash
git clone --recurse-submodules <repository-url>
```

If the repository was cloned without its submodules:

```bash
git submodule update --init --recursive
```

### 2. Import the Firmware Projects

1. Open STM32CubeIDE.
2. Import the bootloader project.
3. Verify the bootloader linker configuration.
4. Import the application project.
5. Verify that the application is linked to `0x08018000`.
6. Build the bootloader and application separately.

### 3. Hardware Setup

1. Connect the NUCLEO-F756ZG board to the PC.
2. Configure the UART connection.
3. Program the bootloader using ST-LINK.
4. Connect the PC-side GUI to the appropriate COM port.

### 4. Perform a Firmware Update

1. Press the physical boot button while resetting the board.
2. Launch the Python GUI.
3. Connect to the target through UART.
4. Select the Intel HEX application firmware.
5. Retrieve the bootloader version.
6. Execute application Flash erase.
7. Transfer the firmware.
8. Check the programming responses.
9. Reset the board and allow the bootloader to launch the application.

## Engineering Focus

This project involved practical implementation and debugging of:

- ARM Cortex-M7 boot and reset flow.
- Flash memory organization and sector erase.
- Linker scripts and application relocation.
- Vector tables, VTOR and MSP
