/*
 * convert.c - the records of the BBS from and to those of bof (Birds Of
 * Feather), and the lists of posts (.DIR) as bof reads them.
 *
 * Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
 * SPDX-License-Identifier: MIT
 */

#include "files_int.h"
#include "bof_convert.h"

// Room for any text field of a record in every encoding.
#define TEXT_SIZE 256

_Static_assert(BOF_POST_NAME_SIZE > (sizeof(((fileheader_t *)0)->title) - 1) *
               (MB_IS_UTF8 ? 3 : 2) / 2, "titles are cut");
_Static_assert(BOF_POST_CREATOR_SIZE >
               (sizeof(((fileheader_t *)0)->owner) - 1) *
               (MB_IS_UTF8 ? 3 : 2) / 2, "authors are cut");
_Static_assert(BOF_POST_FILE_MAX >= LEGACY_FNSIZE, "file names are cut");

// The field src (sz bytes, maybe without a NUL) into dst.
static void
import_text(char *dst, size_t dstsz, const char *src, size_t sz, int stored)
{
    char s[TEXT_SIZE];
    size_t n = strnlen(src, sz);

    memcpy(s, src, n);
    s[n] = '\0';
    if (stored && NEED_STORAGE_CONV)
        storage_to_mb(s, dst, dstsz);
    else
        strlcpy(dst, s, dstsz);
}

// text into the field dst (sz bytes), unless it says so already. Returns 1
// if text was cut.
static int
export_text(char *dst, size_t sz, const char *text, int stored)
{
    char was[TEXT_SIZE], s[TEXT_SIZE * 2];

    import_text(was, sizeof(was), dst, sz, stored);
    if (strcmp(was, text) == 0)
        return 0;
    if (stored && NEED_STORAGE_CONV)
        mb_to_storage(text, s, sizeof(s));
    else
        strlcpy(s, text, sizeof(s));
    memset(dst, 0, sz);
    if (strlen(s) < sz) {
        memcpy(dst, s, strlen(s));
        return 0;
    }
    // Between characters, in the encoding s is in.
    size_t n = sz - 1;
    if (stored ? STORAGE_IS_UTF8 : MB_IS_UTF8) {
        while (n > 0 && ((unsigned char)s[n] & 0xC0) == 0x80)
            n--;
    } else {
        size_t i = 0;
        while (i < n)
            i += (unsigned char)s[i] >= 0x80 ? 2 : 1;
        if (i > n)
            n--;
    }
    memcpy(dst, s, n);
    return 1;
}

static bof_post_t *
import_post(bof_post_t *p, const fileheader_t *fh, int stored)
{
    if (!fh)
        return NULL;
    memset(p, 0, sizeof(*p));
    // Names of old records go on into reserved.
    import_text(p->bbs_post_file, sizeof(p->bbs_post_file), (const char *)fh,
                offsetof(fileheader_t, downvote), 0);
    import_text(p->name, sizeof(p->name), fh->title, sizeof(fh->title), stored);
    import_text(p->creator_name, sizeof(p->creator_name), fh->owner,
                sizeof(fh->owner), stored);
    import_text(p->bbs_date, sizeof(p->bbs_date), fh->date, sizeof(fh->date),
                stored);
    p->updated_at = time4_to_time(fh->modified);
    p->upvotes = fh->upvote;
    p->downvotes = fh->downvote;
    p->comments = fh->comments;
    p->bbs_money = fh->money;
    p->bbs_modes = fh->filemode;
    return p;
}

static int
clamp(int v, int lo, int hi, unsigned *cut)
{
    if (v >= lo && v <= hi)
        return v;
    *cut |= BOF_CUT_COUNTS;
    return v < lo ? lo : hi;
}

static unsigned
export_post(fileheader_t *fh, const bof_post_t *p, int stored)
{
    char was[BOF_POST_FILE_MAX];
    unsigned cut = 0;

    import_text(was, sizeof(was), (const char *)fh,
                offsetof(fileheader_t, downvote), 0);
    if (strcmp(was, p->bbs_post_file) != 0) {
        if (strlen(p->bbs_post_file) >= sizeof(fh->filename)) {
            cut |= BOF_CUT_POST_FILE;
        } else {
            memset(fh->filename, 0, sizeof(fh->filename));
            strlcpy(fh->filename, p->bbs_post_file, sizeof(fh->filename));
        }
    }
    if (export_text(fh->title, sizeof(fh->title), p->name, stored))
        cut |= BOF_CUT_NAME;
    if (export_text(fh->owner, sizeof(fh->owner), p->creator_name, stored))
        cut |= BOF_CUT_CREATOR_NAME;
    if (export_text(fh->date, sizeof(fh->date), p->bbs_date, stored))
        cut |= BOF_CUT_DATE;
    fh->modified = time_to_time4((time_t)p->updated_at);
    fh->upvote = clamp(p->upvotes, INT16_MIN, INT16_MAX, &cut);
    fh->downvote = clamp(p->downvotes, INT16_MIN, INT16_MAX, &cut);
    fh->comments = clamp(p->comments, 0, UINT16_MAX, &cut);
    fh->money = p->bbs_money;
    fh->filemode = p->bbs_modes;
    return cut;
}

bof_post_t *
bof_post_import(bof_post_t *p, const fileheader_t *fh)
{
    return import_post(p, fh, 0);
}

bof_post_t *
bof_post_import_stored(bof_post_t *p, const fileheader_t *fh)
{
    return import_post(p, fh, 1);
}

unsigned
bof_post_export(fileheader_t *fh, const bof_post_t *p)
{
    return export_post(fh, p, 0);
}

unsigned
bof_post_export_stored(fileheader_t *fh, const bof_post_t *p)
{
    return export_post(fh, p, 1);
}

/* ------------------------------------------------------------------------
 * The lists of posts (.DIR), for bof (bof_host.h)
 * ------------------------------------------------------------------------ */

int
bof_host_count_posts(const char *list)
{
    int n = get_num_records(list, sizeof(fileheader_t));
    return n > 0 ? n : 0;
}

int
bof_host_read_posts(const char *list, bof_post_t *out, int index, int number,
                    int *fd)
{
    fileheader_t buf[64];
    int own = -1, n = 0;

    if (!fd)
        fd = &own;
    while (n < number) {
        int want = number - n < (int)ARRAY_SIZE(buf) ? number - n :
            (int)ARRAY_SIZE(buf);
        int got = get_records_keep(list, buf, sizeof(buf[0]), index + n, want,
                                   fd);
        if (got < 0 && n == 0)
            n = -1;
        if (got <= 0)
            break;
        for (int i = 0; i < got; i++)
            bof_post_import_stored(&out[n++], &buf[i]);
        if (got < want)
            break;
    }
    if (own >= 0)
        close(own);
    return n;
}

int
bof_host_find_post(const char *list, const char *file, bof_post_t *out)
{
    fileheader_t fh;
    int i = search_dir_by_filename(list, file, &fh);

    // As stored, for the whole title.
    if (i > 0 && out && bof_host_read_posts(list, out, i, 1, NULL) != 1)
        bof_post_import(out, &fh);
    return i;
}
