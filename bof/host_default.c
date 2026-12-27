/*
 * host_default.c - bof (Birds Of Feather): what the BBS provides
 * (bof_site.host, see bof_host.h), or what bof does where it provides nothing.
 *
 * Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
 * SPDX-License-Identifier: MIT
 */

#include "bof_int.h"
#include "bof_storage.h"

static const struct {
    const char *name;
    bof_scope_t scope;
} fields[] = {
#define X(id, name, scope) \
    [BOF_CUSTOM_FIELD_##id] = { #name, BOF_SCOPE_##scope },
    BOF_CUSTOM_FIELDS(X)
#undef X
};

static const bof_host_ops_t none, *test_ops;

void
bof_host_set(const bof_host_ops_t *ops)
{
    test_ops = ops;
}

static const bof_host_ops_t *
host(void)
{
    return test_ops ? test_ops : bof_site.host ? bof_site.host : &none;
}

/* ------------------------------------------------------------------------
 * The texts
 * ------------------------------------------------------------------------ */

typedef enum { GET, SET, UPDATED_AT } action_t;

// A field that the BBS does not keep. The one place where stash.svc can be put
// in: (scope, name) is its root and name there.
static bof_error_t
default_field(action_t action, const char *name GCC_UNUSED, bof_scope_t scope)
{
    // The site then has the usual: open, and no names reserved.
    return action != SET && scope == BOF_SCOPE_SITE ? BOF_OK :
        BOF_ERR_BBS_STORAGE_NOT_SUPPORTED;
}

// The table, if it has the fields; all three calls, or none.
static const bof_host_ops_t *
field_host(void)
{
    const bof_host_ops_t *h = host();

    return h->get_custom_field && h->set_custom_field &&
        h->custom_field_updated_at ? h : NULL;
}

static bof_error_t
field_result(int r, action_t action, bof_custom_field_t field)
{
    if (r == BOF_HOST_NOT_KEPT)
        return default_field(action, fields[field].name, fields[field].scope);
    if (r < 0)
        return action == SET ? BOF_ERR_COULDNT_UPDATE_COMMUNITY :
                               BOF_ERR_UNKNOWN;
    return BOF_OK;
}

bof_error_t
bof_get_custom_field(bof_custom_field_t field, const char *community,
                     int index, char **text)
{
    const bof_custom_field_key_t key = { field, community, index };
    const bof_host_ops_t *h = field_host();

    *text = NULL;
    return field_result(h ? h->get_custom_field(&key, text) :
                        BOF_HOST_NOT_KEPT, GET, field);
}

bof_error_t
bof_set_custom_field(bof_custom_field_t field, const char *community,
                     int index, const char *text, int *changed)
{
    const bof_custom_field_key_t key = { field, community, index };
    const bof_host_ops_t *h = field_host();
    int r = h ? h->set_custom_field(&key, text) : BOF_HOST_NOT_KEPT;

    if (changed)
        *changed = r > 0;
    return field_result(r, SET, field);
}

bof_error_t
bof_custom_field_updated_at(bof_custom_field_t field, const char *community,
                            int index, int64_t *updated_at)
{
    const bof_custom_field_key_t key = { field, community, index };
    const bof_host_ops_t *h = field_host();

    *updated_at = 0;
    return field_result(h ? h->custom_field_updated_at(&key, updated_at) :
                        BOF_HOST_NOT_KEPT, UPDATED_AT, field);
}

const char *
bof_custom_field_name(bof_custom_field_t field)
{
    return fields[field].name;
}

/* ------------------------------------------------------------------------
 * The rest
 * ------------------------------------------------------------------------ */

int
bof_host_append_log(bof_log_t log, const char *community, const char *text,
                    const char *audit_text)
{
    const bof_host_ops_t *h = host();

    return h->append_log ? h->append_log(log, community, text, audit_text) : 0;
}

int
bof_host_has_role(const char *community, bof_role_t role)
{
    const bof_host_ops_t *h = host();

    return h->has_role ? h->has_role(community, role) : 0;
}

const char *
bof_host_community_of_role(bof_role_t role)
{
    const bof_host_ops_t *h = host();

    return h->community_of_role ? h->community_of_role(role) : NULL;
}

int
bof_host_is_system_username(const char *username)
{
    const bof_host_ops_t *h = host();

    return h->is_system_username ? h->is_system_username(username) : 0;
}

int64_t
bof_host_ban_expires(const char *username, const char *community)
{
    const bof_host_ops_t *h = host();

    int64_t expires = 0;
    bof_error_t err;

    if (h->ban_expires)
        return h->ban_expires(username, community);
    err = bof_get_ban_expires(community, username, &expires);
    return err == BOF_OK ? expires :
        err == BOF_ERR_BBS_STORAGE_NOT_SUPPORTED ? 0 : -1;
}

void
bof_host_create_person_files(const char *username)
{
    const bof_host_ops_t *h = host();

    if (h->create_person_files)
        h->create_person_files(username);
}

int
bof_host_purge_person_files(const char *username, char *archive, size_t sz)
{
    const bof_host_ops_t *h = host();

    archive[0] = '\0';
    return h->purge_person_files ?
        h->purge_person_files(username, archive, sz) : 0;
}

void
bof_host_purged_person_files(const char *username, char *archive, size_t sz)
{
    const bof_host_ops_t *h = host();

    archive[0] = '\0';
    if (h->purged_person_files)
        h->purged_person_files(username, archive, sz);
}

void
bof_host_archived_mail_folder(const char *archive, char *path, size_t sz)
{
    const bof_host_ops_t *h = host();

    path[0] = '\0';
    if (h->archived_mail_folder)
        h->archived_mail_folder(archive, path, sz);
}

int
bof_host_restored_mail_folder(const char *username, char *path, size_t sz)
{
    const bof_host_ops_t *h = host();

    path[0] = '\0';
    return h->restored_mail_folder ?
        h->restored_mail_folder(username, path, sz) : 0;
}
