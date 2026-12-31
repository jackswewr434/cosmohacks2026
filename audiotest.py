import serial
import serial.tools.list_ports
import sounddevice as sd
import numpy as np

BAUD_RATE = 921600
SAMPLE_RATE = 8000
CHUNK_SIZE = 512

def find_esp32_port():
    ports = serial.tools.list_ports.comports()
    for port in ports:
        if "usbserial" in port.device or "SLAB" in port.device or "wchusbserial" in port.device:
            return port.device
    return None

# Auto-detect port, or replace with your exact port string (e.g., '/dev/cu.usbserial-0001')
SERIAL_PORT = find_esp32_port() or '/dev/cu.usbserial-0001'

print(f"Connecting to {SERIAL_PORT} at {BAUD_RATE} baud...")
ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)
ser.reset_input_buffer()

print("Playing audio... Press Ctrl+C to stop.")

try:
    with sd.OutputStream(samplerate=SAMPLE_RATE, channels=1, dtype='uint8', blocksize=CHUNK_SIZE) as stream:
        while True:
            # Read exact chunk of bytes from serial
            raw_bytes = ser.read(CHUNK_SIZE)
            if len(raw_bytes) == CHUNK_SIZE:
                # Convert bytes to uint8 numpy array and send to speakers
                audio_data = np.frombuffer(raw_bytes, dtype=np.uint8)
                stream.write(audio_data)

except KeyboardInterrupt:
    print("\nStopped.")
except serial.SerialException as e:
    print(f"\nSerial error: {e}\nMake sure the Arduino Serial Monitor is closed.")
finally:
    ser.close()
