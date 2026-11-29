# Build ff 64 bits
# Pierre BAZONNARD
.PHONY: clean compile manual test

all: clean compile manual test

clean:
	rm -f ffpp ff64.boot ff32.boot
	find ./ -name "*~" -delete

compile: ff64.asm ff64.boot
	fasm $< ff
	chmod +x ff

ff32: ff32.asm ff32.boot
	fasm $< ff
	chmod +x ff

ff64.boot: ff2.boot ffpp
	./ffpp --64 $< > $@

ff32.boot: ff2.boot ffpp
	./ffpp $< > $@

ffpp: tools/ffpp.asm
	fasm $< $@
	chmod +x $@


