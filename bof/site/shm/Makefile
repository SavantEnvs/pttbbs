SRCROOT?=	../../..
include $(SRCROOT)/pttbbs.mk

# The layout of the SHM depends on pttbbs.conf, so it is made from the C
# headers at each build and not kept in git.
.PHONY: all install test clean layout_gen.go

all: layout_gen.go

layout_gen.go: $(SRCROOT)/include/bof_config.h
	$(CC) $(CFLAGS) -o gen/layout gen/layout.c
	./gen/layout | gofmt > $@.tmp
	cmp -s $@.tmp $@ && rm -f $@.tmp || mv -f $@.tmp $@

test: all
	CGO_ENABLED=0 go test .

install:

clean:
	rm -f gen/layout gen/layout.d layout_gen.go layout_gen.go.tmp
