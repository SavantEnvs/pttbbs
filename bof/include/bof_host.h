/*
 * bof_host.h - what bof calls of the BBS that links it.
 *
 * Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
 * SPDX-License-Identifier: MIT
 *
 * bof knows no path, cache or record file of the BBS. What it cannot do
 * without are functions to link: whoever links libbof defines them (of
 * pttbbs, common/bbs/, and the variables in mbbsd/var.c), as well as the
 * texts (bof_strings.h) and bof_site (bof_storage.h).
 *
 * What a BBS may leave to bof is a table, bof_site.host: bof says what it
 * wants, the BBS decides where that is. For what the table does not have
 * (NULL), bof does as told at each member below. A provider that fails is an
 * error, never a reason for that.
 */

#ifndef INCLUDE_BOF_HOST_H
#define INCLUDE_BOF_HOST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>

#include "bof.h"
#include "bof_const.h"
#include "bof_util.h"

/* Attaches the memory that the BBS shares, before bof is used (gateway.c):
 * 0, or -1 if the BBS is not running. */
int bof_host_attach(void);

/* How titles of replies and crossposts start. */
extern char * const str_reply;
extern char * const str_forward;

/* Names: whether one may be of an account or of a board, and of a board
 * that is already there. */
int is_validuserid(const char *id);
bool is_valid_brdname(const char *brdname);
bool is_valid_existing_brdname(const char *brdname);
/* The title without its reply and crosspost prefixes; *ptype: which. */
const char *subject_ex(const char *title, int *ptype);

/* Temporary files of this process (buf has PATHLEN bytes, as every path here);
 * whether path is of one. */
const char *scratch_dir(void);
void scratch_path(char *buf, size_t sz, const char *name);
int bof_host_is_scratch(const char *path);

/* Communities (boards), by their places in the board cache (bbs_board_id,
 * from 1): how many places it has (0 if it is not attached), the place of a
 * name (0: none), also by its Lemmy name (lowercase), and the community at a
 * place: 1, or 0 if there is none. With access_only, only what the rules of
 * reading look at is set (nsfw to bbs_level, moderators, bbs_group_id), for
 * the lists of boards. */
struct bof_community_t;
int bof_host_communities(void);
int bof_host_find_community(const char *name);
int bof_host_find_lemmy_community(const char *name);
int bof_host_get_community(int id, struct bof_community_t *out,
                           int access_only);
/* When it had its last post (0: not known), and how many are in it now. */
int64_t bof_host_last_post_at(int id);
int bof_host_users_in(int id);
/* Whether the post named file is pinned in it, with how many are in *count;
 * and to pin the post (at index of the list) or not. */
int bof_host_is_pinned(int id, const char *file, int *count);
void bof_host_pin_post(int id, const char *file, int index, int pinned);
/* What the cache has of a board: posts, the time of its last post, its
 * permissions, and who may read it if it is hidden. */
void touchbpostnum(int bid, int delta);
void board_set_lastposttime(int bid, time_t t);
void board_touch_perm(int bid, time_t now_time);
void hbflreload(int bid);
int is_hidden_board_friend(int bid, uint32_t person);
/* A number that changes as the readers of any hidden board do. */
int get_hbfl_generation(void);
int bump_hbfl_generation(void);

/* Accounts, by person ID. searchuser() and get_user_firstlogin() give that
 * of a name, or 0 (the latter also -1); rightid is the name as its owner
 * spells it. bof_host_get_account(): 0, or -1; bof_host_find_account(): the
 * person ID of the account named name, or -1. */
struct bof_bbs_account_t;
int searchuser(const char *userid, char *rightid);
int bof_host_get_account(int id, struct bof_bbs_account_t *out);
int bof_host_find_account(const char *name, struct bof_bbs_account_t *out);
/* Whether plain (wiped) is the password of the hashes fhash and bhash; and to
 * make them. */
#define BOF_HOST_FHASH_SIZE 16
#define BOF_HOST_BHASH_SIZE 72
int bof_host_check_password(const char *fhash, const char *bhash, char *plain);
void bof_host_hash_password(const char *plain, char fhash[BOF_HOST_FHASH_SIZE],
                            char bhash[BOF_HOST_BHASH_SIZE]);
int get_user_firstlogin(const char *userid, uint32_t *out_firstlogin);
void log_account_event(const char *action, int id,
                       const struct bof_bbs_account_t *a, const char *from);

/* The line of an account in a list of users (e.g. who sees a board). */
void userlist_format(char *buf, size_t sz, const char *userid,
                     uint32_t firstlogin, const char *desc);

/* The posts of a list (or the mails of a mailbox) on disk, by index from 1.
 * How many it has; bof_host_read_posts() reads number of them from index:
 * how many it did, or -1. With fd (-1 at first), the list is left open there
 * for the next call. bof_host_find_post() gives the index of the post named
 * file, or 0; what it says of it in *out (may be NULL). */
struct bof_post_t;
int bof_host_count_posts(const char *list);
int bof_host_read_posts(const char *list, struct bof_post_t *out, int index,
                        int number, int *fd);
int bof_host_find_post(const char *list, const char *file,
                       struct bof_post_t *out);

/* The rest is of bof.svc (service/bof/) alone; programs that link only libbof
 * need not have them. */
const char *subject(const char *title);
/* The cache: the boards in order, the posts of a board, and that what was
 * found by a search in it is old. */
void sort_bcache(void);
void setbtotal(int bid);
void board_touch_sr(int bid, time_t now_time);
int purge_user_account(int id, const char *userid, const char *action_tag,
                       uint32_t by, const char *reason);
/* The process of the (first) session of a person, or 0. */
pid_t bof_host_session_pid(uint32_t person);
int userlist_has(const char *fpath, const char *userid);
int mail_internet(const char *fpath, const char *title, const char *rcpt,
                  const char *from);
int append_record(const char *fpath, const void *record, size_t size);
/* Logs. */
int log_payment(const char *filename, int money, int oldm, int newm,
                const char *reason, time4_t now);
int log_user_security(const char *user, const char *fmt, ...)
    GCC_CHECK_FORMAT(2, 3);
int rotate_text_logfile(const char *filename, off_t max_size,
                        float keep_ratio);

/* ------------------------------------------------------------------------
 * What a BBS may provide (bof_site.host)
 * ------------------------------------------------------------------------ */

/* The texts kept for a community or the site, as the custom fields of
 * Discourse: X(enum, name, scope), named as Lemmy, Discourse or Reddit do.
 * The names are for storing them (scope and name: the root and the name in
 * stash.svc, once bof keeps what a BBS does not): never change one, not even
 * with its enum. */
#define BOF_CUSTOM_FIELDS(X) \
    X(SIDEBAR, sidebar, COMMUNITY)                 /* shown on entering it */ \
    X(SUBMIT_TEXT, submit_text, COMMUNITY)         /* shown before posting */ \
    X(POST_TAGS, post_tags, COMMUNITY)             /* one in a line */ \
    X(TOPIC_TEMPLATE, topic_template, POST_TAG)    /* what posts start as */ \
    X(ALLOWED_USERS, allowed_users, COMMUNITY)     /* see a hidden one */ \
    X(POLL_ALLOWED_USERS, poll_allowed_users, COMMUNITY) \
    X(BBS_MODLOG_TEXT, bbs_modlog_text, COMMUNITY) /* moderators edit it */ \
    X(REGISTRATION_MODE, registration_mode, SITE)  /* open, closed */ \
    X(RESERVED_USERNAMES, reserved_usernames, SITE) /* one in a line */

typedef enum {
    BOF_SCOPE_SITE,
    BOF_SCOPE_COMMUNITY,
    BOF_SCOPE_POST_TAG,         /* one for each tag: <name>.<index>, from 0 */
} bof_scope_t;

typedef enum {
#define X(id, name, scope) BOF_CUSTOM_FIELD_##id,
    BOF_CUSTOM_FIELDS(X)
#undef X
    BOF_NUM_CUSTOM_FIELDS
} bof_custom_field_t;

/* Which text: community is NULL for the site, index 0 but for a post tag. */
typedef struct bof_custom_field_key_t {
    bof_custom_field_t field;
    const char *community;
    int index;
} bof_custom_field_key_t;

enum {
    BOF_HOST_FAILED = -1,
    BOF_HOST_NOT_KEPT = -2,     /* the BBS does not keep it */
};

/* Logs that are only appended to. */
typedef enum {
    BOF_LOG_MODLOG,             /* of a community; public and audit records */
    BOF_LOG_USER_HISTORY,       /* what became of accounts */
    BOF_LOG_BBS_MODERATOR_REMOVED,
    BOF_NUM_LOGS
} bof_log_t;

/* What a community is for. */
typedef enum {
    BOF_ROLE_ALL_POSTS,         /* lists those of the open communities */
    BOF_ROLE_HIDDEN_POSTS,
    BOF_ROLE_NEW_PERSONS_POSTS,
    BOF_ROLE_UNANONYMOUS_POSTS, /* with who wrote the anonymous ones */
    BOF_ROLE_SYSOP,             /* anyone may write to the sysops */
    BOF_ROLE_TEST,
    BOF_NUM_ROLES
} bof_role_t;

typedef struct bof_host_ops_t {
    /* The custom fields; all three or none. Texts are in the encoding of the
     * files (STORAGE). Each returns 1, 0 if there is none, or an error above.
     * get_custom_field(): *text is to free(). set_custom_field() replaces it
     * (text NULL or "": removes it; 0 if there was nothing to remove). By
     * default the site has none, and those of communities are
     * bbs_storage_not_supported. */
    int (*get_custom_field)(const bof_custom_field_key_t *key, char **text);
    int (*set_custom_field)(const bof_custom_field_key_t *key,
                            const char *text);
    int (*custom_field_updated_at)(const bof_custom_field_key_t *key,
                                   int64_t *updated_at);

    /* Appends text, and for the modlog audit_text (either may be NULL):
     * 0 or -1. By default nowhere (nest.svc has a modlog of its own). */
    int (*append_log)(bof_log_t log, const char *community, const char *text,
                      const char *audit_text);

    /* Whether a community has the role, and the name of the one that has it.
     * By default none. */
    int (*has_role)(const char *community, bof_role_t role);
    const char *(*community_of_role)(bof_role_t role);

    /* Whether the BBS needs the name for itself. By default none. */
    int (*is_system_username)(const char *username);

    /* Until when (Unix time) username is banned from community; 0 if it is
     * not, or -1. By default nest.svc is asked, if it is the backend (else
     * nobody is). */
    int64_t (*ban_expires)(const char *username, const char *community);

    /* The files of an account (paths relative to BBSHOME, "": none). By
     * default an account has none, and what the services keep of one deleted
     * stays there.
     * create: makes a place for them, if there is none. purge: takes away
     * those left by an account that is gone, if any; archive gets where they
     * are then; 0 or -1. purged: where those of an account just deleted are. */
    void (*create_person_files)(const char *username);
    int (*purge_person_files)(const char *username, char *archive, size_t sz);
    void (*purged_person_files)(const char *username, char *archive,
                                size_t sz);
    /* Where the mail folder goes in archive, with nothing there yet; and
     * where it is, after the BBS put the files back: 1, or 0 if none. */
    void (*archived_mail_folder)(const char *archive, char *path, size_t sz);
    int (*restored_mail_folder)(const char *username, char *path, size_t sz);
} bof_host_ops_t;

/* Has bof use ops; NULL: those of bof_site again. For tests. */
void bof_host_set(const bof_host_ops_t *ops);

/* What bof calls: the table, or else the default (bof/host_default.c). */
bof_error_t bof_get_custom_field(bof_custom_field_t field,
                                 const char *community, int index,
                                 char **text);          /* NULL: none */
bof_error_t bof_set_custom_field(bof_custom_field_t field,
                                 const char *community, int index,
                                 const char *text, int *changed);
bof_error_t bof_custom_field_updated_at(bof_custom_field_t field,
                                        const char *community, int index,
                                        int64_t *updated_at);   /* 0: none */
const char *bof_custom_field_name(bof_custom_field_t field);
int bof_host_append_log(bof_log_t log, const char *community,
                        const char *text, const char *audit_text);
int bof_host_has_role(const char *community, bof_role_t role);
const char *bof_host_community_of_role(bof_role_t role);
int bof_host_is_system_username(const char *username);
int64_t bof_host_ban_expires(const char *username, const char *community);
void bof_host_create_person_files(const char *username);
int bof_host_purge_person_files(const char *username, char *archive,
                                size_t sz);
void bof_host_purged_person_files(const char *username, char *archive,
                                  size_t sz);
void bof_host_archived_mail_folder(const char *archive, char *path,
                                   size_t sz);
int bof_host_restored_mail_folder(const char *username, char *path,
                                  size_t sz);

#endif /* INCLUDE_BOF_HOST_H */
