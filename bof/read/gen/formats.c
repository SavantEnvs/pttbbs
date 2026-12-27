/*
 * formats.c - reads what package read reads too, by the functions of C, for
 * its test to compare.
 *
 * Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include "bbs.h"
#include "bof.h"

/* formats banip FILE: for each address of stdin, 1 if FILE bans it.
 * formats muted: until when "abc" is muted in each board of stdin, by the
 * home in the current directory.
 * formats users: for each line of stdin, "<userid>\t<note>", or "-". */
int
main(int argc, char **argv)
{
    char line[1024], id[IDLEN + 1];
    const char *note;
    uint32_t firstlogin;
    BanIpList *list = argc > 2 ? load_banip_list(argv[2], NULL) : NULL;

    while (fgets(line, sizeof(line), stdin)) {
        line[strcspn(line, "\n")] = 0;
        if (argc > 1 && strcmp(argv[1], "muted") == 0) {
            bof_person_t p = { .name = "abc" };
            bof_community_t c = { 0 };
            strlcpy(c.name, line, sizeof(c.name));
            printf("%lld\n", (long long)bof_bbs_muted_until(&p, &c));
        } else if (argc > 2)
            printf("%d\n", list && in_banip_list(list, line) != NULL);
        else if (userlist_parse(line, id, sizeof(id), &firstlogin, &note))
            printf("%s\t%s\n", id, note);
        else
            puts("-");
    }
    return 0;
}
