import serial
import struct
import matplotlib.pyplot as plt

PORT = "/dev/ttyUSB1"
BAUD = 115200

SAMPLES = 264

ser = serial.Serial(PORT, BAUD, timeout=5)

plt.ion()

while True:

    raw = ser.read(SAMPLES * 2)

    if len(raw) != SAMPLES * 2:
        continue

    samples = struct.unpack(
        f"<{SAMPLES}H",
        raw
    )

    plt.clf()
    plt.plot(samples)
    plt.grid(True)
    plt.pause(0.01)