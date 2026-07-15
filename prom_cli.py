#!/usr/bin/env python3

import os
import sys
import threading
import termios
import tty
import serial
import queue

SERIAL_PORT = "/dev/ttyACM0"
BAUDRATE = 115200
COMMAND_KEY = b"\x14"       # Ctrl-T
BUFFER_RX_SIZE = 12800
BUFFER_TX_SIZE = 12800

XMDM_SOH = b'\x01'
XMDM_EOT = b'\x04'
XMDM_ACK = b'\x06'
XMDM_NAK = b'\x15'
XMDM_CAN = b'\x18'
XMDM_ESC = b'\x1b'
XMDM_CRC = b"C"
PACKET_LEN = 128

# XMDM_TRANSFER_START = XMDM_CRC
XMDM_TRANSFER_START = XMDM_NAK


class TerminalState:
    def __init__(self):
        self.rx_queue = queue.Queue()

        # Whether binary transfer code is consuming serial data
        self.transfer_active = False

        self.print_lock = threading.Lock()


state = TerminalState()


def print_safe(*args, **kwargs):
    with state.print_lock:
        print(*args, **kwargs)


def serial_reader(ser):
    """
    The only function allowed to read from the serial port.
    """

    while True:
        try:
            data = ser.read_all()

            if not data:
                continue

            data = [bytes([b]) for b in data]
            # print_safe(data)

            # Always make received bytes available
            for b in data:
                state.rx_queue.put(b)

            # Only mirror bytes when not in binary transfer mode
            if not state.transfer_active:
                with state.print_lock:
                    for b in data:
                        # if(b == b'\n'): b = b"\r\n"
                        sys.stdout.buffer.write(b)
                        sys.stdout.buffer.flush()

        except serial.SerialException:
            break


def serial_receive(count=1, timeout=None):
    """
    Receive bytes from the serial queue.
    """
    data = bytearray()

    while len(data) < count:
        data.extend(
            state.rx_queue.get(timeout=timeout)
        )

    return bytes(data)

def serial_receive_all(timeout=None):
    """
    Receive all bytes currently in buffer
    """
    data = bytearray()

    try:
        while True:
            data.extend(
                state.rx_queue.get(False)
            )
    except queue.Empty:
        pass

    return bytes(data)

def clear_serial():
    with state.rx_queue.mutex:
        state.rx_queue.queue.clear()


class TransferMode:
    def __enter__(self):
        state.transfer_active = True

    def __exit__(self, exc_type, exc, tb):
        state.transfer_active = False


def to_byte(num):
    return num.to_bytes(1)
def from_byte(b):
    return int.from_bytes(b)

def calculateCrc(data):
    crc = 0
    for curr_byte in data:
        crc = (crc + curr_byte) & 0xff
    return crc

def send_packet(data, seq, ser):
    # print("seq: ", seq, ", data: ", data)
    # send header
    ser.write(XMDM_SOH)

    # send current sequence
    ser.write(to_byte(seq))
    ser.write(to_byte(0xff ^ seq))
    print(to_byte(seq))
    print(to_byte(0xff ^ seq))

    ser.write(data)
    ser.write(to_byte(calculateCrc(data)))

def upload_file(filename, ser):
    print_safe(f"Uploading {filename}")

    with open(filename, "rb") as f:
        packet_num = 1

        # before sending any data clear any previous packets in case nak was sent to start the transaction
        before_data = serial_receive_all()
        print_safe("before data", before_data)

        error = False

        while True:
            data = f.read(PACKET_LEN)

            if not data:
                break

            packet_sent = False

            # try twice only (for now)
            for i in range(2):
                send_packet(data, packet_num % 256, ser)

                # keep polling for any incoming data
                response = serial_receive()
                while not (XMDM_ACK in response or XMDM_CAN in response or XMDM_NAK in response):
                    response = serial_receive()

                print_safe(response)

                if XMDM_ACK in response:
                    print_safe(f"packet {packet_num} sent!")
                    packet_num += 1
                    packet_sent = True
                    break

                elif XMDM_CAN in response:
                    print_safe("Upload canceled by receiver!")
                    return

                elif XMDM_NAK in response:
                    print_safe("NAK received, resending!")

            # if got nak after attempts then just cancel
            if not packet_sent:
                print_safe("Too many NAK's, cancelling.")
                ser.write(XMDM_CAN)
                error = True
                return

    if not error:
        ser.write(XMDM_EOT)

    print_safe("Upload complete.")


def receive_packet(expected_packet):
    seq = serial_receive(1)[0]
    seq_inv = serial_receive(1)[0]

    data = serial_receive(PACKET_LEN)
    crc = serial_receive(1)[0]

    if expected_packet == seq and  0xff ^ expected_packet == seq_inv and crc == calculateCrc(list(data)):
        return data
    else:
        return None

def download_file(filename, ser):
    print_safe(f"Downloading -> {filename}")


    with TransferMode():
        # clear anything before initiating transaction
        print_safe("clearing serial")
        clear_serial()

        # initiate exchange
        ser.write(XMDM_NAK)

        with open(filename, "wb") as f:
            packet_num = 1
            packet_received = False
            end_of_file = False

            while True:
                packet_received = False
                # attempt to receive current packet 3 times
                for i in range(3):
                    header = serial_receive(1, timeout=5)
                    if(len(header) == 0):
                        print_safe("header timed out, trying again")
                        continue

                    # end of file
                    if header == XMDM_EOT:
                        ser.write(XMDM_ACK)
                        end_of_file = True
                        break

                    if header == XMDM_SOH:
                        data = receive_packet(packet_num % 256)
                        if data:
                            # got data
                            f.write(data)
                            ser.write(XMDM_ACK)
                            packet_num += 1
                            packet_received = True
                            break
                        else:
                            # data failed, resend
                            ser.write(XMDM_NAK)
                            print_safe("packet not collected, trying again")

                if end_of_file: break

                # after 3 attempts couldn't receive file
                if not packet_received:
                    ser.write(XMDM_CAN)
                    print_safe("Too many attempts, cancelling transaction")
                    break

    if end_of_file:
        print_safe("Download complete.")
    else:
        print_safe("Download failed")


def command_menu(ser):
    fd = sys.stdin.fileno()
    termios.tcsetattr(fd, termios.TCSADRAIN, original_terminal)

    try:

        while True:
            print()
            print("Commands")
            print("--------")
            print("u  Upload file")
            print("d  Download file")
            print("r  Return")
            print("q  Quit")
            print()

            cmd = input(">> ").strip().lower()

            if cmd == "u":
                filename = input("Filename: ").strip()
                if filename:
                    upload_file(filename, ser)

            elif cmd == "d":
                filename = input("Save as: ").strip()
                if filename:
                    download_file(filename, ser)

            elif cmd == "r":
                break

            elif cmd == "q":
                exit()

    finally:
        tty.setraw(fd)

def main():
    global original_terminal

    ser = serial.Serial(
        SERIAL_PORT,
        BAUDRATE,
        timeout=3,
    )

    threading.Thread(
        target=serial_reader,
        args=(ser,),
        daemon=True,
    ).start()

    fd = sys.stdin.fileno()

    original_terminal = termios.tcgetattr(fd)
    tty.setraw(fd)

    try:
        while True:
            ch = os.read(fd, 1)
            if ch == COMMAND_KEY:
                command_menu(ser)
                continue
            ser.write(ch)
    finally:
        termios.tcsetattr(fd, termios.TCSADRAIN, original_terminal)
        ser.close()


if __name__ == "__main__":
    main()
