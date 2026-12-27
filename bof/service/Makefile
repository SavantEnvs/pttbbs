SUBDIRS:=	bof friend ipc mailer mailbox gem nest notify person poll readmark register search stat stash utmp

.PHONY: all clean install test $(SUBDIRS)

all clean install test: $(SUBDIRS)

$(SUBDIRS):
	$(MAKE) -C $@ $(MAKECMDGOALS)

# Both make bof/site/shm/layout_gen.go: not at the same time.
friend: bof
