import serial, time
ser = serial.Serial('/dev/ttyUSB0', 115200, timeout=2)
ser.write(b'\n')
time.sleep(0.5)
ser.write(b'nmcli -g IP4.ADDRESS dev show p2p0\n')
time.sleep(1)
res = ser.read_all().decode('utf-8', errors='ignore')
print("IP output:", res)
ser.close()
