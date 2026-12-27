/*
 * test_convert.c - the records of the BBS from and to those of bof
 * (include/bof_convert.h): nothing is lost on the way.
 *
 * Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
 * SPDX-License-Identifier: MIT
 */

#include "bbs.h"
#include "bof_test.h"
#include "bof_storage.h"
#include "records.h"

// n double-byte characters of Big5 into buf.
static void
wide(char *buf, int n)
{
    for (int i = 0; i < n; i++) {
        *buf++ = '\xa6';
        *buf++ = '\x72';
    }
    *buf = '\0';
}

static fileheader_t
full_header(void)
{
    fileheader_t fh;

    memset(&fh, 0, sizeof(fh));
    strlcpy(fh.filename, "M.1700000001.A.0123456", sizeof(fh.filename));
    fh.downvote = -7;
    fh.modified = (time4_t)0xF0000001u;   // past 2038
    fh.upvote = INT16_MAX;
    wide(fh.owner, 6);
    strlcpy(fh.date, "12/31", sizeof(fh.date));
    wide(fh.title, 32);
    fh.money = INT32_MIN;
    fh.filemode = 0xFFFF;
    fh.comments = UINT16_MAX;
    return fh;
}

static void
test_post_round_trip(void)
{
    fileheader_t fh = full_header(), back;
    bof_post_t p;

    memset(&p, 'x', sizeof(p));
    EXPECT(bof_post_import_stored(&p, &fh) == &p);
    EXPECT_STR(p.bbs_post_file, "M.1700000001.A.012345");
    EXPECT_INT(p.updated_at, INT64_C(0xF0000001));
    EXPECT_INT(p.upvotes, INT16_MAX);
    EXPECT_INT(p.downvotes, -7);
    EXPECT_INT(p.comments, UINT16_MAX);
    EXPECT_INT(p.bbs_money, INT32_MIN);
    EXPECT_INT(p.bbs_modes, 0xFFFF);
    EXPECT_STR(p.bbs_date, "12/31");
    // The whole title, in the encoding of the program.
    EXPECT_INT(strlen(p.name), MB_IS_UTF8 ? 32 * 3 : 32 * 2);

    // Into a new record: the same bytes.
    memset(&back, 0, sizeof(back));
    EXPECT_INT(bof_post_export_stored(&back, &p), 0);
    EXPECT(memcmp(&back, &fh, sizeof(fh)) == 0);

    // The same in memory, and no record.
    fileheader_storage_to_mem(&fh, 1);
    memset(&back, 0, sizeof(back));
    EXPECT_INT(bof_post_export(&back, bof_post_import(&p, &fh)), 0);
    EXPECT_STR(back.title, fh.title);
    EXPECT_STR(back.owner, fh.owner);
    EXPECT(BOF_POST((const fileheader_t *)NULL) == NULL);
}

// What bof does not know, and text that did not change, stays as it was.
static void
test_post_keeps_unknown(void)
{
    fileheader_t fh = full_header(), was;
    bof_post_t p;

    fh.reserved[0] = '\0';
    fh.reserved[1] = 'r';
    fh.reserved[3] = 's';
    fh.pad2 = 'p';
    strlcpy(fh.title, "short", sizeof(fh.title));
    strlcpy(fh.title + 6, "after the end", sizeof(fh.title) - 6);
    was = fh;
    bof_post_import_stored(&p, &fh);
    p.bbs_modes = FILE_MARKED;
    p.updated_at = 1700000002;
    EXPECT_INT(bof_post_export_stored(&fh, &p), 0);
    EXPECT_INT(fh.filemode, FILE_MARKED);
    EXPECT_INT(fh.modified, 1700000002);
    fh.filemode = was.filemode;
    fh.modified = was.modified;
    EXPECT(memcmp(&fh, &was, sizeof(fh)) == 0);

    // A new title clears all of the old one.
    strlcpy(p.name, "new", sizeof(p.name));
    EXPECT_INT(bof_post_export_stored(&fh, &p), 0);
    EXPECT_STR(fh.title, "new");
    for (size_t i = 3; i < sizeof(fh.title); i++)
        EXPECT_INT(fh.title[i], 0);

    // A record of old, with a file name that goes on into reserved.
    memset(&fh, 0, sizeof(fh));
    memcpy(&fh, "M.1120582370.A.1EA.12345", 24);
    was = fh;
    bof_post_import_stored(&p, &fh);
    EXPECT_STR(p.bbs_post_file, "M.1120582370.A.1EA.12345");
    EXPECT_INT(bof_post_export_stored(&fh, &p), 0);
    EXPECT(memcmp(&fh, &was, sizeof(fh)) == 0);
}

// What does not fit is told.
static void
test_post_cut(void)
{
    fileheader_t fh = full_header();
    bof_post_t p;
    char big5[256], one[8];

    bof_post_import_stored(&p, &fh);
    memset(p.name, 'a', 63);
    wide(big5, 1);
    storage_to_mb(big5, one, sizeof(one));
    strlcpy(p.name + 63, one, sizeof(p.name) - 63);
    EXPECT_INT(bof_post_export_stored(&fh, &p), BOF_CUT_NAME);
    // Not in the middle of a character.
    EXPECT_INT(strlen(fh.title), 63);
    strlcpy(p.name, "a", sizeof(p.name));

    strlcpy(p.creator_name, "abcdefghijklmn", sizeof(p.creator_name));
    EXPECT_INT(bof_post_export(&fh, &p), BOF_CUT_CREATOR_NAME);
    EXPECT_STR(fh.owner, "abcdefghijklm");
    strlcpy(p.creator_name, "a", sizeof(p.creator_name));

    // Never another file.
    strlcpy(fh.filename, "M.1.A.001", sizeof(fh.filename));
    strlcpy(p.bbs_post_file, "M.1700000001.A.0123456", sizeof(p.bbs_post_file));
    EXPECT_INT(bof_post_export(&fh, &p), BOF_CUT_POST_FILE);
    EXPECT_STR(fh.filename, "M.1.A.001");
    strlcpy(p.bbs_post_file, "M.2.A.002", sizeof(p.bbs_post_file));

    p.upvotes = 40000;
    p.comments = -1;
    EXPECT_INT(bof_post_export(&fh, &p), BOF_CUT_COUNTS);
    EXPECT_INT(fh.upvote, INT16_MAX);
    EXPECT_INT(fh.comments, 0);
    EXPECT_STR(fh.filename, "M.2.A.002");
}

static void
set_marked(bof_post_t *post, const void *ctx GCC_UNUSED)
{
    post->bbs_modes |= FILE_MARKED;
}

// The records of a list, through the files backend.
static void
test_list(void)
{
    fileheader_t fh = full_header(), got;
    bof_post_t p[3];

    fh.filemode = 0;
    strlcpy(fh.filename, "M.1700000001.A.001", sizeof(fh.filename));
    fh.pad2 = 'p';
    for (int i = 0; i < 100; i++) {
        fh.modified = 1000 + i;
        EXPECT(append_record("list", &fh, sizeof(fh)) > 0);
    }
    EXPECT_INT(bof_host_count_posts("list"), 100);
    EXPECT_INT(bof_host_count_posts("none"), 0);
    EXPECT_INT(bof_host_read_posts("list", p, 99, 3, NULL), 2);
    EXPECT_INT(p[1].updated_at, 1099);
    EXPECT_INT(bof_host_read_posts("list", p, 101, 1, NULL), 0);
    EXPECT_INT(bof_host_read_posts("none", p, 1, 1, NULL), -1);

    bof_post_t *all = calloc(100, sizeof(*all));
    EXPECT_INT(bof_host_read_posts("list", all, 1, 100, NULL), 100);
    EXPECT_INT(all[70].updated_at, 1070);
    free(all);

    EXPECT_INT(bof_site.files->update_record("list", 5, "M.1700000001.A.001",
                                             set_marked, NULL, &p[0]), 0);
    EXPECT_INT(p[0].bbs_modes, FILE_MARKED);
    EXPECT_INT(get_record("list", &got, sizeof(got), 5), 1);
    fh.modified = 1004;
    fh.filemode = FILE_MARKED;
    EXPECT(memcmp(&got, &fh, sizeof(fh)) == 0);
}

int bof_test_failures;

int
main(void)
{
    char dir[] = "/tmp/bof_test_XXXXXX", cmd[PATHLEN];

    if (!mkdtemp(dir) || chdir(dir) != 0) {
        perror("setup");
        return 1;
    }
    RUN(test_post_round_trip);
    RUN(test_post_keeps_unknown);
    RUN(test_post_cut);
    RUN(test_list);
    snprintf(cmd, sizeof(cmd), "rm -rf '%s'", dir);
    if (system(cmd) != 0)
        fprintf(stderr, "could not remove %s\n", dir);
    return bof_test_report();
}
