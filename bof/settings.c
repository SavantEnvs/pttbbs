/*
 * settings.c - bof (Birds Of Feather): the settings of a board that its
 * moderators change, with their names in the modlog.
 *
 * Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
 * SPDX-License-Identifier: MIT
 */

#include "bof_int.h"

static const bof_bbs_setting_t settings[] = {
    { BRD_HIDE, bof_str_set_hidden, bof_str_hidden, bof_str_open_to_all },
    { BRD_BMCOUNT, bof_str_set_hot_when_hidden, bof_str_may, bof_str_may_not },
    { BRD_RESTRICTEDPOST, bof_str_set_post_by_others, bof_str_off, bof_str_on },
    { BRD_NOREPLY, bof_str_set_reply, bof_str_off, bof_str_on },
    { BRD_NOSELFDELPOST, bof_str_set_self_delete, bof_str_off, bof_str_on },
    { BRD_NO_COMMENTS, bof_str_set_comments, bof_str_off, bof_str_on },
    { BRD_COMMENT_READONLY, bof_str_set_comment_edit, bof_str_off, bof_str_on },
#if IS_ENABLED(CONFIG_NEST)
    { BRD_SCORE, bof_str_set_rating, bof_str_on, bof_str_off },
#endif
    { BRD_NO_DOWNVOTE, bof_str_set_downvote, bof_str_off, bof_str_on },
    { BRD_OVER18, bof_str_set_minors, bof_str_forbidden, bof_str_allowed },
};

const bof_bbs_setting_t *
bof_bbs_get_setting(uint32_t attr)
{
    for (size_t i = 0; i < ARRAY_SIZE(settings); i++)
        if (settings[i].bbs_attr == attr)
            return &settings[i];
    return NULL;
}

int
bof_bbs_may_set_downvote(uint32_t attr)
{
    return IS_ENABLED(CONFIG_RATING) ? !!(attr & BRD_SCORE) :
                                       !(attr & BRD_NO_COMMENTS);
}

char *
bof_bbs_petition_limits(const boardheader_t *bh, char *buf, size_t sz)
{
    int logins = bh->petition_limit_logins * 10;
    int bad = 255 - bh->petition_limit_badpost;     // 255: no limit

    if (logins && bad < 255)
        snprintf(buf, sz, "%s %d %s / %s %d %s", bof_str_limit_logins, logins,
                 bof_str_limit_at_least, bof_str_limit_badpost, bad,
                 bof_str_limit_at_most);
    else if (logins)
        snprintf(buf, sz, "%s %d %s", bof_str_limit_logins, logins,
                 bof_str_limit_at_least);
    else if (bad < 255)
        snprintf(buf, sz, "%s %d %s", bof_str_limit_badpost, bad,
                 bof_str_limit_at_most);
    else
        strlcpy(buf, bof_str_no_limit, sz);
    return buf;
}

static void
note_change(const char *board, const bof_actor_t *actor, const char *label,
            const char *from, const char *to)
{
    bof_modlog_t m;

    bof_modlog_set_change(bof_modlog_init(&m, "%s", bof_str_mod_edit_settings),
                          label, from, to);
    bof_modlog_write(board, actor, NULL, 0, &m);
}

bof_error_t
bof_bbs_edit_settings(const bof_actor_t *actor,
                      const bof_bbs_edit_settings_t *req)
{
    bof_community_t c;
    boardheader_t old, bh;
    bof_edit_community_t ed = { .bbs_header = &bh };
    char title[ANSILINELEN], stored[ANSILINELEN], from[ANSILINELEN];
    uint32_t known = 0, asked, changed;
    bof_error_t err;

    if (!req)
        return BOF_ERR_INVALID_BODY_FIELD;
    if ((err = bof_bbs_get_community_at(req->bbs_board_id, &c)) != BOF_OK)
        return err;
    if (actor && actor->bbs_person &&
        !bof_bbs_may_moderate(actor->bbs_person, &c))
        return BOF_ERR_NOT_A_MODERATOR;
    // As it is now: others may have changed the rest of it since the caller
    // showed it.
    if (get_boardheader(&old, req->bbs_board_id) <= 0)
        return BOF_ERR_COULDNT_FIND_COMMUNITY;
    bh = old;

    asked = req->bbs_attr_on | req->bbs_attr_off;
    for (size_t i = 0; i < ARRAY_SIZE(settings); i++)
        known |= settings[i].bbs_attr;
    if ((asked & ~known) || (req->bbs_attr_on & req->bbs_attr_off))
        return BOF_ERR_INVALID_BODY_FIELD;
    bh.brdattr = (bh.brdattr | req->bbs_attr_on) & ~req->bbs_attr_off;
    changed = bh.brdattr ^ old.brdattr;
    if (((changed & BRD_NO_DOWNVOTE) || (req->bbs_attr_off & BRD_NO_DOWNVOTE)) &&
        !bof_bbs_may_set_downvote(bh.brdattr))
        return BOF_ERR_BBS_NOT_ALLOWED;
    // A hidden board hides its posts as well.
    if (changed & BRD_HIDE)
        bh.brdattr = (bh.brdattr & BRD_HIDE) ? bh.brdattr | BRD_POSTMASK :
                                               bh.brdattr & ~BRD_POSTMASK;

    if (req->petition_limit_logins) {
        int v = *req->petition_limit_logins;
        if (v < 0 || v > 2550)
            return BOF_ERR_INVALID_BODY_FIELD;
        bh.petition_limit_logins = (uint8_t)(v / 10);
    }
    if (req->petition_limit_badpost) {
        int v = *req->petition_limit_badpost;
        if (v < 0 || v > 255)
            return BOF_ERR_INVALID_BODY_FIELD;
        bh.petition_limit_badpost = (uint8_t)(255 - v);
    }

    if (req->title) {
        strlcpy(title, req->title, sizeof(title));
        strip_control_sequence(title, title);
        for (char *p = title; *p; p++)
            if (*p == '\n' || *p == '\r' || *p == '\t')
                *p = ' ';
        mb_to_storage(title, stored, sizeof(stored));
        if (!*stored || strlen(stored) > BTLEN)
            return BOF_ERR_INVALID_BODY_FIELD;
        // c.title is as the files keep it.
        if (strcmp(stored, c.title) != 0)
            ed.title = title;
    }

    bool limits = bh.petition_limit_logins != old.petition_limit_logins ||
        bh.petition_limit_badpost != old.petition_limit_badpost;
    if (!changed && !limits && !ed.title)
        return BOF_OK;
    ed.bbs_board_id = req->bbs_board_id;
    if ((err = bof_edit_community(actor, &ed)) != BOF_OK)
        return err;
    if (changed & BRD_HIDE) {
        hbflreload(req->bbs_board_id);
        board_touch_perm(req->bbs_board_id, time(NULL));
    }

    if (ed.title) {
        storage_to_mb(c.title, from, sizeof(from));
        note_change(c.name, actor, bof_str_set_title, from, title);
    }
    for (size_t i = 0; i < ARRAY_SIZE(settings); i++) {
        const bof_bbs_setting_t *s = &settings[i];
        if (changed & s->bbs_attr)
            note_change(c.name, actor, s->label,
                        (old.brdattr & s->bbs_attr) ? s->on : s->off,
                        (bh.brdattr & s->bbs_attr) ? s->on : s->off);
    }
    if (limits) {
        char a[80], b[80];
        note_change(c.name, actor, bof_str_set_petition_limits,
                    bof_bbs_petition_limits(&old, a, sizeof(a)),
                    bof_bbs_petition_limits(&bh, b, sizeof(b)));
    }
    return BOF_OK;
}
