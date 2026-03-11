import serial
import random
import string
import time

def random_message(length=16):
    return ''.join(random.choices(string.ascii_letters + string.digits, k=length))

def test_uart_broadcast(port='/dev/serial0', baudrate=9600, num_messages=10):
    ser = serial.Serial(port, baudrate, timeout=1)
    try:
        for i in range(num_messages):
            msg = random_message()
            ser.write((msg + '\n').encode('utf-8'))
            print(f"Sent: {msg}")
            time.sleep(0.5)
    finally:
        ser.close()

# Additional tests

def test_uart_empty_message(port='/dev/serial0', baudrate=9600):
    ser = serial.Serial(port, baudrate, timeout=1)
    try:
        ser.write(b'\n')
        print("Sent: <empty message>")
    finally:
        ser.close()

def test_uart_long_message(port='/dev/serial0', baudrate=9600):
    ser = serial.Serial(port, baudrate, timeout=1)
    try:
        msg = random_message(256)
        ser.write((msg + '\n').encode('utf-8'))
        print(f"Sent long message: {msg}")
    finally:
        ser.close()

def test_uart_special_chars(port='/dev/serial0', baudrate=9600):
    ser = serial.Serial(port, baudrate, timeout=1)
    try:
        msg = ''.join(random.choices(string.punctuation, k=32))
        ser.write((msg + '\n').encode('utf-8'))
        print(f"Sent special chars: {msg}")
    finally:
        ser.close()


if __name__ == "__main__":
    test_uart_broadcast(num_messages=100)
    # test_uart_empty_message()
    # test_uart_long_message()
    # test_uart_special_chars()