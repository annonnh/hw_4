import serial
import struct
import time
import re

# =====================================================
# CONFIGURATION
# =====================================================

SERIAL_PORT = "/dev/ttyUSB1"
BAUD_RATE = 115200

# Path to the C file containing dac_buffer[]
C_FILE = "dac_buffer_values.c"

# Command expected by the F28379D
CMD_SEND_DAC_BUFFER = 3

# =====================================================
# LOAD VECTOR FROM C FILE
# =====================================================

def load_dac_buffer(filename):
    with open(filename, "r") as f:
        text = f.read()

    match = re.search(
        r'dac_buffer\s*\[\s*\d+\s*\]\s*=\s*\{(.*?)\}',
        text,
        re.S
    )

    if not match:
        raise RuntimeError("Could not find dac_buffer[] in file")

    array_text = match.group(1)

    values = [int(x) for x in re.findall(r'\d+', array_text)]

    return values


# =====================================================
# SEND BUFFER
# =====================================================

def send_dac_buffer(ser, buffer_values):

    sample_count = len(buffer_values)

    print(f"Samples found: {sample_count}")

    data_size = sample_count * 2

    # Packet header:
    # uint8_t command
    # int16_t payload_size
    header = struct.pack(
        "<Bh",
        CMD_SEND_DAC_BUFFER,
        data_size
    )

    # Packet payload:
    # uint16_t samples
    payload = struct.pack(
        f"<{sample_count}H",
        *buffer_values
    )

    packet = header + payload

    print(f"Payload size : {data_size} bytes")
    print(f"Packet size  : {len(packet)} bytes")

    print("Sending packet...")
    ser.write(packet)
    ser.flush()

    # Wait for USB-UART hardware to finish transmitting
    time.sleep(0.1)

    print("Transmission complete.")


# =====================================================
# MAIN
# =====================================================

def main():

    ser = None

    try:
        dac_buffer = load_dac_buffer(C_FILE)

        print(f"Loaded {len(dac_buffer)} DAC samples")

        ser = serial.Serial(
            SERIAL_PORT,
            BAUD_RATE,
            timeout=2
        )

        print(
            f"Connected to {SERIAL_PORT} "
            f"at {BAUD_RATE} baud"
        )

        time.sleep(1)

        ser.reset_input_buffer()
        ser.reset_output_buffer()

        send_dac_buffer(
            ser,
            dac_buffer
        )

    except FileNotFoundError:
        print(f"File not found: {C_FILE}")

    except serial.SerialException as e:
        print(f"Serial error: {e}")

    except Exception as e:
        print(f"Error: {e}")

    finally:
        if ser is not None and ser.is_open:
            print("Closing serial port...")
            ser.close()
            print("Serial port closed.")


if __name__ == "__main__":
    main()