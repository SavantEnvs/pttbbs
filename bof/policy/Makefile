SRCROOT?=	../..
include $(SRCROOT)/pttbbs.mk

CFLAGS+=	-I$(SRCROOT)/bof/include
WRAP=	-Wl,--wrap=is_hidden_board_friend -Wl,--wrap=bof_bbs_group_roles

.PHONY: all install test clean

all install:

# Compares the rules with those of bof/policy.c.
test:
	$(MAKE) -C ../shm
	$(MAKE) -C $(SRCROOT)/bof utf8
	$(CC) $(CFLAGS) $(WRAP) -o gen/cases gen/cases.c -L$(SRCROOT)/bof \
		-L$(SRCROOT)/common/bbs -L$(SRCROOT)/common/sys -L$(SRCROOT)/common/osdep \
		-lbof_gateway-utf8 -lcmbbs-utf8 -lcmsys-utf8 -losdep-utf8 $(LDLIBS)
	CGO_ENABLED=0 go test -count=1 -v .

clean:
	rm -f gen/cases gen/cases.d
