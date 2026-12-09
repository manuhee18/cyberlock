CYBERLOCK

An IoT password vault with machine-to-machine access and on-device anomaly detection.

CYBERLOCK is a small 3D-printed box that keeps written passwords and secrets locked. It opens only with a valid PIN, locks itself again, and records every attempt in a log that shows if someone has tampered with it. It was built as the IoT + Edge AI artefact for the module COM6017M (The Internet of Things) at York St John University.

Author: Manuel Pérez de la Peña, BSc (Hons) Cyber Security, Year 3.

What it does
Opens in three ways: the keypad on the box, a web page on your phone, and Bluetooth Low Energy (machine-to-machine).
Locks itself after 15 seconds. Three wrong PINs give a 30-second lockout, and six give a 120-second lockout.
Six users. Slot 0 is the administrator. The administrator can add and delete users from the web page.
Tamper-evident log. The last 60 events (who, when, how, and the result) are stored in EEPROM. Each entry is linked to the one before it, so a change to a single byte is found by the "seal" check.
Edge AI. The box learns at what time of day each user normally opens it. It scores every opening on the device itself. Nothing is sent to the cloud. An unusual opening is flagged in the log.
Data export. The log can be downloaded as a CSV file for analysis in a spreadsheet or Python.
Hardware
Part	Use
Arduino UNO R4 WiFi	Controller, Wi-Fi and Bluetooth
LCD 1602 (parallel)	Status messages
4x4 matrix keypad	PIN entry
SG90 micro servo with a double arm	Latch
Breadboard and jumper wires	No soldering
3D-printed enclosure (4 parts)	Base, lid, tray, closing part under the lid
Pins
Pin	Connected to
D2 to D7	LCD: RS, E, D4, D5, D6, D7
D9	Servo signal
D10 to D13	Keypad columns 1 to 4
A1 to A4	Keypad rows 1 to 4
A0	Reserved for a light sensor (not fitted)
D0, D1	USB serial
How to build it
Print the parts in 3d-parts/. They need no supports. The small closing part is glued under the lid, over the servo.
Wire the parts as in the pin table above.
Install Arduino IDE 2 and the Arduino UNO R4 Boards package.
Install the library ArduinoBLE (Library Manager). The other libraries (WiFiS3, Servo, EEPROM, LiquidCrystal) come with the board package.
Open cyberlock.ino and upload it to the board.
How to use it
The display shows CYBERLOCK LOCKED.
Keypad: type your four-digit PIN. The servo opens the latch, and you lift the lid by hand.
Phone: join the Wi-Fi network CYBERLOCK and open the web page. The address is usually 192.168.4.1.
Bluetooth: the device is called CYBERLOCK. Set the mode to Bluetooth in the web page, then restart the board.
Default settings (for the demo only)
Setting	Value
Wi-Fi network	CYBERLOCK
Wi-Fi password	CyberLock2026
Administrator	MANU, PIN 2005

These are factory values for demonstration. Change the administrator PIN before any real use.

Factory reset

Change MEMORIA_VERSION in cyberlock.ino to a new number and upload the program again. The box erases its memory and returns to the factory users, an empty log and a valid seal.

Testing

20 functional tests were run on the finished device (PIN entry, lockouts, web page, Bluetooth, users, log, seal, anomaly score, CSV export and reset). All 20 passed. The results are in the project report.

Known limitation

The small closing part is printed on its side, so thin cracks can appear where the plate meets the legs. The lock still works. A drop of glue repairs it, and a reprint with thicker walls would solve it.

Files
cyberlock.ino: the complete firmware, including the web application.
3d-parts/: STL files for the printed parts.
Context

Written for COM6017M, The Internet of Things, York St John University, 2026–27.
