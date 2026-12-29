.PHONY: all test check compare clean

BLOOD ?= blood
SOURCES = main.blood calendar.blood easter.blood names.blood options.blood \
	reform.blood render.blood system.blood

all: ncal cal

ncal: $(SOURCES) ncal_sys.c package.blood
	$(BLOOD) build -o ncal

# The program behaves like cal if its name starts with that. This is a hard
# link, as Blood refuses packages with symbolic links.
cal: ncal
	ln -f ncal cal

check:
	$(BLOOD) check
	$(BLOOD) lint

test: all
	$(BLOOD) test
	sh tests/run_tests.sh .

# make compare REF=directory with other ncal and cal
compare: all
	sh tests/compare.sh $(REF)

clean:
	rm -f ncal cal
