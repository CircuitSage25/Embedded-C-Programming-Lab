MCU := atmega328p
CFLAGS := -std=gnu11 -O2 -Wall -Wextra -Werror
.PHONY: verify wave clean
verify: build/firmware.elf build/board
	avr-size $<
	build/board $< > build/board.log
	build/board $< --boundary >> build/board.log
	grep -E '^(IRQ|PASS)' build/board.log > build/summary.txt
	cat build/summary.txt

build/firmware.elf: src/main.c
	mkdir -p build
	avr-gcc -mmcu=$(MCU) -DF_CPU=16000000UL -Os -std=gnu11 -Wall -Wextra -Werror $< -o $@
	avr-objcopy -O ihex -R .eeprom $@ build/firmware.hex

build/board: tests/board.c
	mkdir -p build
	$(CC) $(CFLAGS) $< -o $@ -lsimavr

wave: verify
	gtkwave -r results/gtkwave.rc build/trace.vcd results/view.gtkw

clean:
	rm -rf build

.PHONY: check required
check: verify
	python3 scripts/check.py
required:
	@mkdir -p build
	python3 scripts/required.py
