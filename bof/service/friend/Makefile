SRCROOT?=	../../..
include $(SRCROOT)/pttbbs.mk

ABS_SRCROOT:=	$(shell cd $(SRCROOT) && pwd)

GO_ENV=	CC="$(CC)" CGO_LDFLAGS_ALLOW="-Wl,--gc-sections" CGO_CFLAGS="-I$(ABS_SRCROOT)/include -I$(ABS_SRCROOT)/bof/include -DBBSHOME=\"$(BBSHOME)\" -DPTT_CGO_DEPS=$(CGO_DEPS_HASH)" CGO_LDFLAGS="-Wl,--gc-sections -L$(ABS_SRCROOT)/common/bbs -lcmbbs -L$(ABS_SRCROOT)/common/sys -lcmsys -L$(ABS_SRCROOT)/common/osdep -losdep"

.PHONY: all layout test install clean friend.svc friend.ctl

all: friend.svc friend.ctl

layout:
	$(MAKE) -C $(SRCROOT)/bof/site/shm

friend.svc: layout
	$(GO_ENV) go build -o friend.svc .

friend.ctl: layout
	$(GO_ENV) go build -o friend.ctl ./cmd/friend.ctl

test: layout
	$(GO_ENV) go test -v ./...

install: all
	install -d $(BBSHOME)/bin/
	install -c -m 755 friend.svc $(BBSHOME)/bin/
	install -c -m 755 friend.ctl $(BBSHOME)/bin/

clean:
	rm -f friend.svc friend.ctl
