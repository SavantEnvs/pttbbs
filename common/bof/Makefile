SRCROOT:=	../..
include $(SRCROOT)/pttbbs.mk

# The files backend of bof: the files of a BBS as primitives (files/), and the
# calls of the API done with them (fs/). It is the backend of a site without
# nest.svc, and the cache of nest.svc on others. libbof needs it (bof_site)
# and it needs libbof: link both by $(BOF_LIBS).
SRCS:=	convert.c host.c files/content.c files/record.c files/timecap.c fs/backend.c \
	fs/comment.c fs/community.c fs/content.c fs/crosspost.c fs/listing.c \
	fs/mail.c fs/modlog.c fs/post.c fs/report.c
LIB:=	libbof_files$(LIBSUFFIX).a
OBJS:=	$(addprefix $(OBJDIR)/,$(SRCS:.c=.o))

.PHONY: all clean install

all:	$(SRCROOT)/include/var.h $(LIB)

$(LIB): $(OBJS)
	rm -f $@
	$(AR) rcs $@ $^

install:

clean:
	rm -rf $(CLEANOBJS) libbof_files.a libbof_files-utf8.a

-include $(DEPFILES)
