# Convenience Makefile delegating to just.
# Build/test/green/check recipes live in the Justfile (just build/test/green).

PROFILE ?= standard

.PHONY: all build test green check clean

all: build

build:
ifeq ($(PROFILE),core)
	just build-core
else ifeq ($(PROFILE),standard)
	just build
else
	$(error Unknown PROFILE=$(PROFILE))
endif

test:
ifeq ($(PROFILE),core)
	just test-core
else ifeq ($(PROFILE),standard)
	just test
else
	$(error Unknown PROFILE=$(PROFILE))
endif

green:
	just green

check:
	just check

clean:
	just clean
