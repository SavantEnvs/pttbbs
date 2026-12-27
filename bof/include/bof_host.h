/*
 * bof_host.h - what bof calls of the BBS that links it.
 *
 * Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
 * SPDX-License-Identifier: MIT
 *
 * bof knows no path, cache or record file of the BBS: whoever links libbof
 * defines these (of pttbbs, common/bbs/, and the variables in mbbsd/var.c),
 * as well as the texts (bof_strings.h) and the files (bof_site of
 * bof_storage.h). They are functions to link rather than a table, as every
 * BBS has all of them, and has just one of each.
 */

#ifndef INCLUDE_BOF_HOST_H
#define INCLUDE_BOF_HOST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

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

/* Paths; buf has PATHLEN bytes. */
/* fname, in the directory of the list direct. */
void setdirpath(char *buf, const char *direct, const char *fname);
/* fname, of a board. */
void setbfile(char *buf, const char *boardname, const char *fname);
/* The directory of an account, the list of its mails, its digest, a file. */
void sethomepath(char *buf, const char *userid);
void sethomedir(char *buf, const char *userid);
void sethomeman(char *buf, const char *userid);
void sethomefile(char *buf, const char *userid, const char *fname);
/* Temporary files of this process. */
const char *scratch_dir(void);
void scratch_path(char *buf, size_t sz, const char *name);
/* Where what is removed goes: name in dir, made if needed. */
void purged_path(char *buf, size_t sz, const char *dir, const char *name);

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
void setbpath(char *buf, const char *boardname);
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

#endif /* INCLUDE_BOF_HOST_H */
