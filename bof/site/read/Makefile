SRCROOT?=	../../..
include $(SRCROOT)/pttbbs.mk

CFLAGS+=	-I$(SRCROOT)/bof/include
C_LIBS=	-L$(SRCROOT)/bof -L$(SRCROOT)/common/bbs -L$(SRCROOT)/common/sys \
	-L$(SRCROOT)/common/osdep -Wl,--start-group -lbof_gateway-utf8 \
	-lcmbbs-utf8 -lcmsys-utf8 -losdep-utf8 -Wl,--end-group $(LDLIBS)
WRAP=	-Wl,--wrap=is_hidden_board_friend -Wl,--wrap=bof_bbs_group_roles

.PHONY: all install programs test test-live clean

all install:

# Compares the rules (../policy) and formats that Go has too with those of
# C, on the same input.
test: programs
	cd ../.. && CGO_ENABLED=0 go test -count=1 ./site/policy ./site/read

# The boards too, on the running BBS (reads only).
test-live: programs
	cd ../.. && CGO_ENABLED=0 BOF_LIVE=$(BBSHOME) go test -count=1 -v -run Live ./site/read

programs:
	$(MAKE) -C ../shm
	$(MAKE) -C ../.. utf8
	$(CC) $(CFLAGS) $(WRAP) -o ../policy/gen/cases ../policy/gen/cases.c $(C_LIBS)
	$(CC) $(CFLAGS) -DMB_IS_UTF8=1 -o gen/formats gen/formats.c $(C_LIBS)

clean:
	rm -f gen/formats gen/formats.d ../policy/gen/cases ../policy/gen/cases.d
