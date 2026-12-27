/*
 * email.c - contact emails. See shim.h.
 *
 * Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
 * SPDX-License-Identifier: MIT
 */

#include "shim_int.h"

int
shim_contact(const char *user, shim_contact_t *out)
{
    bof_person_t p;
    userec_t u;
    int err;

    memset(out, 0, sizeof(*out));
    if ((err = bof_get_person(user, &p)) != BOF_OK)
        return err;
    if (person_svc_account((uint32_t)p.bbs_local_user, &u) < 0)
        return BOF_ERR_BBS_PERSON_UNAVAILABLE;
    strlcpy(out->email, u.email, sizeof(out->email));
    out->may_accept = !(u.userlevel & (PERM_ACCEPTED | PERM_NEED_APPROVAL)) &&
        (REGISTER_MIN_ACCOUNT_DAYS <= 0 ||
         time4_days_elapsed(time_to_time4(time(NULL)), u.firstlogin) >=
         REGISTER_MIN_ACCOUNT_DAYS);
    return BOF_OK;
}

int
shim_email_accepts(const char *email, int *accepts)
{
    bool contact = false, approve = false;

    if (register_svc_email_policy(email, &contact, &approve) < 0)
        return BOF_ERR_BBS_PERSON_UNAVAILABLE;
    *accepts = contact && approve;
    return BOF_OK;
}

int
shim_set_contact(const char *user, const char *from, const char *email,
                 const char *justify)
{
    bof_person_t p;
    bof_actor_t actor = { .name = user, .from = from };
    int err;

    if ((err = bof_get_person(user, &p)) != BOF_OK)
        return err;
    bof_bbs_set_registration_t req = {
        .person = { .name = p.name, .bbs_local_user = p.bbs_local_user },
    };
    if (email && *email) {
        req.set |= BOF_BBS_REG_EMAIL | BOF_BBS_REG_EMAIL_VERIFIED;
        req.email = email;
    }
    if (*justify) {
        req.set |= BOF_BBS_REG_JUSTIFY;
        req.justify = justify;
        req.perm_set = PERM_ACCEPTED | PERM_POST;
    }
    return bof_bbs_set_registration(&actor, &req, NULL);
}

int
shim_contact_changed(const char *user, const char *from, const char *tag,
                     const char *old, const char *email)
{
    char title[STRLEN * 2], stored[STRLEN * 2], home[PATHLEN];

    // Who never logged in to mbbsd has no home.
    sethomepath(home, user);
    mkdir(home, 0755);
    log_user_security(user, "%s (%s) %s -> %s\n", from, tag, old, email);
    if (!strchr(old, '@'))
        return BOF_OK;
    snprintf(title, sizeof(title), " %s - %s (%s) - 聯絡信箱已變更", bof_str_site_name,
             user, from);
    mb_to_storage(title, stored, sizeof(stored));
    return mail_internet("etc/emailchanged", stored, old, "non-exist") < 0 ?
        BOF_ERR_UNKNOWN : BOF_OK;
}
