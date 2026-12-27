/*
 * account.c - new accounts. See shim.h.
 *
 * Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
 * SPDX-License-Identifier: MIT
 */

#include "shim_int.h"

static uint8_t
user_agreement_version(void)
{
    unsigned v = 0;
    FILE *fp = fopen("etc/UserAgreementVersion", "r");

    if (!fp)
        return 0;
    if (fscanf(fp, "%u", &v) != 1 || v > 255)
        v = 0;
    fclose(fp);
    return (uint8_t)v;
}

int
shim_create_account(const char *name, const char *from, const char *fhash,
                    const char *bhash, const char *email, int over_18,
                    uint32_t uflag, int *id, int *approved)
{
    const time4_t now = time_to_time4(time(NULL));
    userec_t u;
    int err;

    memset(&u, 0, sizeof(u));
    if (strlen(name) >= sizeof(u.userid) || strlen(email) >= sizeof(u.email) ||
        strlen(fhash) >= sizeof(u.pw_fhash) || strlen(bhash) >= sizeof(u.pw_bhash))
        return BOF_ERR_INVALID_BODY_FIELD;
    u.version = PASSWD_VERSION;
    strlcpy(u.userid, name, sizeof(u.userid));
    strlcpy(u.pw_fhash, fhash, sizeof(u.pw_fhash));
    strlcpy(u.pw_bhash, bhash, sizeof(u.pw_bhash));
    strlcpy(u.email, email, sizeof(u.email));
    strlcpy(u.lasthost, from, sizeof(u.lasthost));
    u.over_18 = !!over_18;
    u.firstlogin = u.lastlogin = u.lastseen = now;
    u.userlevel = PERM_DEFAULT;
    u.uflag = UF_BRDSORT | UF_ADBANNER | uflag;
    u.chatmsg = CHATMSG_ON;
    u.numlogindays = 1;
    u.ua_version = user_agreement_version();

    err = bof_bbs_create_account(NULL, &u, from, id, approved);
    explicit_bzero(&u, sizeof(u));
    return err;
}

// Not in shim_create_account(): UTF-8 is longer than userec_t has room for.
int
shim_save_profile(int id, const char *nickname, const char *realname,
                  const char *career, const char *address)
{
    bof_bbs_set_registration_t r = {
        .person = { .id = id },
        .set = BOF_BBS_REG_REALNAME | BOF_BBS_REG_CAREER | BOF_BBS_REG_ADDRESS,
        .realname = realname, .career = career, .address = address,
    };
    bof_bbs_save_settings_t s = {
        .person = { .id = id },
        .set = BOF_BBS_ST_DISPLAY_NAME, .display_name = nickname,
    };
    int err = bof_bbs_set_registration(NULL, &r, NULL);
    int err2 = *nickname ? bof_bbs_save_settings(NULL, &s) : BOF_OK;

    return err ? err : err2;
}
