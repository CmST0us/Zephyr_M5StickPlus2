SHELL     := /bin/bash
WEST_BASE := $(HOME)/Project/zephyr_base
BOARD     := m5stickc_plus2/esp32/procpu
APP_DIR   := $(CURDIR)
BUILD_DIR := $(WEST_BASE)/build

WEST := source $(WEST_BASE)/.venv/bin/activate && cd $(WEST_BASE) && west

.PHONY: build flash monitor clean

build:
	$(WEST) build -p always -b $(BOARD) $(APP_DIR)

flash:
	$(WEST) flash

monitor:
	python3 -c "\
	import serial, time, sys; \
	ser = serial.Serial('/dev/cu.wchusbserial5A370097881', 115200, timeout=1); \
	ser.dtr = False; ser.rts = True; time.sleep(0.1); ser.rts = False; time.sleep(0.1); \
	print('--- Monitor started (Ctrl+C to exit) ---'); \
	[sys.stdout.buffer.write(ser.read(ser.in_waiting or 1)) or sys.stdout.flush() or time.sleep(0.01) for _ in iter(int, 1)]"

clean:
	rm -rf $(BUILD_DIR)
