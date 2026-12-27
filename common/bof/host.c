/*
 * host.c - what bof calls of the BBS (bof_host.h) that takes its structs: the
 * lists of posts (.DIR) and the board cache.
 *
 * Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
 * SPDX-License-Identifier: MIT
 */

#include "files_int.h"

extern SHM_t *SHM;
extern boardheader_t *bcache;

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

/* ------------------------------------------------------------------------
 * The board cache
 * ------------------------------------------------------------------------ */

int
bof_host_attach(void)
{
    return SHM || attach_check_SHM() ? 0 : -1;
}

int
bof_host_communities(void)
{
    return SHM && bcache ? num_boards() : 0;
}

int
bof_host_find_community(const char *name)
{
    return SHM && bcache && name && *name ? getbnum(name) : 0;
}

int
bof_host_find_lemmy_community(const char *name)
{
    return SHM && bcache && name && *name ? getbnum_by_community_name(name) : 0;
}

// The board at bid, or NULL if there is none.
static const boardheader_t *
board_at(int bid)
{
    const boardheader_t *bh;

    if (!SHM || !bcache || bid < 1 || bid > MAX_BOARD ||
        !(bh = getbcache(bid))->brdname[0])
        return NULL;
    return bh;
}

int
bof_host_get_community(int id, bof_community_t *out, int access_only)
{
    const boardheader_t *bh = board_at(id);

    if (!bh)
        return 0;
    if (access_only)
        bof_community_import_access(out, bh, id);
    else
        bof_community_import_stored(out, bh, id);
    return 1;
}

int64_t
bof_host_last_post_at(int id)
{
    return SHM && id >= 1 && id <= MAX_BOARD ? getbrt(id)->lastposttime : 0;
}

int
bof_host_users_in(int id)
{
    return SHM && id >= 1 && id <= MAX_BOARD ? getbrt(id)->nuser : 0;
}

// bh as stored: resolve_board_bottoms() makes it of the cache.
static int
save_header(int bid, const boardheader_t *bh)
{
    return store_boardheader(bh, bid);
}

int
bof_host_is_pinned(int id, const char *file, int *count)
{
    aidu_t aid = aidu_raw(fn2aidu(file));
    const boardheader_t *bh = board_at(id);
    int pinned = 0;

    *count = 0;
    if (!bh || !aid)
        return 0;
    // Without those that are gone.
    resolve_board_bottoms(id, NULL, save_header);
    for (int i = 0; i < MAX_BOTTOM_POSTS; i++) {
        aidu_t a = aidu_raw(bh->bottom[i]);
        *count += a != 0;
        pinned |= a == aid;
    }
    return pinned;
}

void
bof_host_pin_post(int id, const char *file, int index, int pinned)
{
    aidu_t aid = aidu_raw(fn2aidu(file));
    boardheader_t bh;
    int n = 0;

    if (!aid || !board_at(id) || get_boardheader(&bh, id) <= 0)
        return;
    // In the order they were pinned, without gaps.
    for (int i = 0; i < MAX_BOTTOM_POSTS; i++)
        if (aidu_raw(bh.bottom[i]) && aidu_raw(bh.bottom[i]) != aid)
            bh.bottom[n++] = bh.bottom[i];
    if (pinned && n < MAX_BOTTOM_POSTS)
        bh.bottom[n++] = aidu_with_idx(aid, index);
    while (n < MAX_BOTTOM_POSTS)
        bh.bottom[n++] = 0;
    if (modify_boardheader(&bh, id) == 0)
        setbottomtotal(id);
}
