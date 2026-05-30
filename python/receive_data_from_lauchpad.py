import serial
import struct
import numpy as np
import matplotlib.pyplot as plt

PORT = "/dev/ttyUSB2"
BAUD = 115200

SAMPLES = 264
FS = 500.0

ser = serial.Serial(PORT, BAUD, timeout=5)

plt.ion()

fig, (ax1, ax2) = plt.subplots(2, 1)

while True:

    raw = ser.read(SAMPLES * 2)

    if len(raw) != SAMPLES * 2:
        continue

    samples = np.array(
        struct.unpack(f"<{SAMPLES}H", raw),
        dtype=np.float64
    )

    signal_centered = samples - np.mean(samples)

    fft_values = np.fft.rfft(signal_centered)
    fft_mag = np.abs(fft_values)

    freq = np.fft.rfftfreq(
        SAMPLES,
        d=1.0 / FS
    )

    ax1.clear()
    ax1.plot(samples)
    ax1.set_title("ADC Signal")
    ax1.grid(True)

    ax2.clear()
    ax2.plot(freq, fft_mag)
    ax2.set_title("FFT")
    ax2.set_xlabel("Frequency (Hz)")
    ax2.grid(True)

    plt.pause(0.01)