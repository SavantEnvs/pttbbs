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

#include "bof_struct.h"
#include "bof_util.h"

/* Memory that the BBS shares, attached before bof is used (gateway.c asks
 * for it: NULL if the BBS is not running); the boards in it. */
SHM_t *attach_check_SHM(void);
extern SHM_t *SHM;
extern boardheader_t *bcache;
#define getbcache(bid) (bcache + bid - 1)
#define getbrt(bid) (&SHM->brt[(bid) - 1])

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

/* Boards, by bid (1-based). get_boardheader() reads one from the cache: 1,
 * 0 if there is none, or -1; modify_boardheader() writes it to the disk and
 * the cache: 0, or -1. Both have texts in the encoding of the program. */
int get_boardheader(boardheader_t *bh, int bid);
int modify_boardheader(const boardheader_t *bh, int bid);
int num_boards(void);
/* The bid of a name, or 0; by its Lemmy name (lowercase) too. */
int getbnum(const char *bname);
int getbnum_by_community_name(const char *bname);
/* What the cache has of a board: posts, pinned posts (their positions;
 * save is told if the board has to be written), the time of its last post,
 * its permissions, and who may read it if it is hidden. */
void touchbpostnum(int bid, int delta);
void setbottomtotal(int bid);
int resolve_board_bottoms(int bid, int32_t out_recs[MAX_BOTTOM_POSTS],
                          int (*save)(int bid, const boardheader_t *bh));
void board_set_lastposttime(int bid, time_t t);
void board_touch_perm(int bid, time_t now_time);
void hbflreload(int bid);
int is_hidden_board_friend(int bid, uint32_t person);
/* A number that changes as the readers of any hidden board do. */
int get_hbfl_generation(void);
int bump_hbfl_generation(void);

/* Accounts, by person ID. searchuser() and get_user_firstlogin() give that
 * of a name, or 0 (the latter also -1); rightid is the name as its owner
 * spells it. passwd_query(): 0, or -1. */
int searchuser(const char *userid, char *rightid);
int passwd_query(int id, userec_t *buf);
/* From the encoding of the program to that of records (bof_charset.h). */
void userec_mem_to_storage(userec_t *u);
int checkuser_passwd(const userec_t *u, char *test);
void setuser_passwd(userec_t *u, const char *plain);
int get_user_firstlogin(const char *userid, uint32_t *out_firstlogin);
void log_account_event(const char *action, int id, const userec_t *u,
                       const char *from);

/* The line of an account in a list of users (e.g. who sees a board). */
void userlist_format(char *buf, size_t sz, const char *userid,
                     uint32_t firstlogin, const char *desc);

/* Lists of records on disk, from record id (1-based); how many were read,
 * or -1. _keep() leaves the file open in *fd for the next. */
int get_fileheaders(const char *fpath, fileheader_t *rptr, int id,
                    size_t number);
int get_fileheaders_keep(const char *fpath, fileheader_t *rptr, int id,
                         size_t number, int *fd);
#define get_fileheader(fpath, rptr, id) get_fileheaders(fpath, rptr, id, 1)
#define get_fileheader_keep(fpath, rptr, id, fd) get_fileheaders_keep(fpath, rptr, id, 1, fd)
/* The position of filename in the list direct, or 0. */
int search_dir_by_filename(const char *direct, const char *filename,
                           fileheader_t *out);
/* The number that names the file fn of a post (AID). */
aidu_t fn2aidu(const char *fn);

/* The rest is of bof.svc (service/bof/) alone; programs that link only libbof
 * need not have them. */
const char *subject(const char *title);
void setbpath(char *buf, const char *boardname);
/* The cache: the boards in order, the posts of a board, and that what was
 * found by a search in it is old. */
void sort_bcache(void);
void setbtotal(int bid);
void board_touch_sr(int bid, time_t now_time);
/* The account of a name: its person ID, or -1. */
int passwd_load_user(const char *userid, userec_t *buf);
int purge_user_account(int id, const char *userid, const char *action_tag,
                       uint32_t by, const char *reason);
/* The n-th (from 1) session of a person, or NULL. */
userinfo_t *utmp_person(uint32_t person, int n);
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
