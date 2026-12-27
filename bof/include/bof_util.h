/*
 * bof_util.h - what bof and the BBS have in common below both: files, times
 * and text (bof/util/).
 *
 * Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
 * SPDX-License-Identifier: MIT
 *
 * They are built into libcmsys (common/sys/Makefile), whose other parts and
 * the BBS use them too.
 */

#ifndef INCLUDE_BOF_UTIL_H
#define INCLUDE_BOF_UTIL_H

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <sys/types.h>

#ifndef GCC_CHECK_FORMAT
#ifdef __GNUC__
#define GCC_CHECK_FORMAT(fmt, args) __attribute__((format(printf, fmt, args)))
#else
#define GCC_CHECK_FORMAT(fmt, args)
#endif
#endif

/* A time in the records of the BBS: 32 bits, unsigned (until 2106). */
typedef int32_t time4_t;
typedef int64_t time8_t;

#define TIME4_INVALID ((time4_t)0)

static inline int time4_is_invalid(time4_t t) {
    return t == 0 || t == (time4_t)-1;
}

static inline int time4_is_valid(time4_t t) {
    return t != 0 && t != (time4_t)-1;
}

/* time4_t to 64-bit time_t conversion helper (Y2038 safe zero-extension) */
static inline time_t time4_to_time(time4_t t) {
    return (time_t)(uint32_t)t;
}

/* time_t to time4_t, e.g. for fileheader_t: the low 32 bits, read back as
 * unsigned by time4_to_time() (until 2106) */
static inline time4_t time_to_time4(time_t t) {
    return (time4_t)(uint32_t)t;
}

/* time4_t Y2038-safe unsigned comparison helpers */
static inline int time4_cmp(time4_t a, time4_t b) {
    uint32_t ua = (uint32_t)a, ub = (uint32_t)b;
    return (ua > ub) - (ua < ub);
}
static inline int time4_gt(time4_t a, time4_t b) { return (uint32_t)a > (uint32_t)b; }
static inline int time4_ge(time4_t a, time4_t b) { return (uint32_t)a >= (uint32_t)b; }
static inline int time4_lt(time4_t a, time4_t b) { return (uint32_t)a < (uint32_t)b; }
static inline int time4_le(time4_t a, time4_t b) { return (uint32_t)a <= (uint32_t)b; }

/* time4_t Y2038-safe unsigned arithmetic & difference helpers */
static inline int64_t time4_diff(time4_t a, time4_t b) {
    return (int64_t)(uint32_t)a - (int64_t)(uint32_t)b;
}

/* t + delta seconds (delta may be negative), wrapping around 32 bits like
 * time4_t on disk; use time4_add_sec() to catch the overflow instead. */
static inline time4_t time4_add(time4_t t, int64_t delta) {
    return (time4_t)(uint32_t)((int64_t)(uint32_t)t + delta);
}

/* A stamp later than last: last + 1 if last is not before now, else now */
static inline time4_t time4_next(time4_t last, time4_t now_time) {
    return time4_ge(last, now_time) ? time4_add(last, 1) : now_time;
}

static inline int time_days_remaining(time_t expire, time_t now_time) {
    if (expire <= now_time)
        return 0;
    return (int)((expire - now_time) / 86400 + 1);
}

// Remaining checks for ceil, usually used by checking if things expired.
static inline int time4_days_remaining(time4_t expire, time4_t now_time) {
    return time_days_remaining(time4_to_time(expire), time4_to_time(now_time));
}

/* Elapsed days calculation (floor, e.g. age, account registration days) */
static inline int time4_days_elapsed(time4_t now_time, time4_t start_time) {
    if (!time4_gt(now_time, start_time))
        return 0;
    return (int)(time4_diff(now_time, start_time) / 86400);
}

static inline int time4_add_sec(time4_t base, uint64_t seconds, time4_t *out) {
    uint64_t res = (uint64_t)(uint32_t)base + seconds;
    if (res > 0xFFFFFFFFULL)
        return -1;
    if (out)
        *out = (time4_t)(uint32_t)res;
    return 0;
}

/* Times (datetime.c). Those as text are in a buffer that the next call
 * uses again. */
const char *Cdate(time_t clock);
const char *Cdatelite4(const time4_t *clock);
const char *Cdatelite(time_t clock);
const char *CdateHM(time_t clock);
const char *Cdate_mdHM(time_t clock);
struct tm *localtime4_r(const time4_t *, struct tm *);
time4_t time4(time4_t *);

/* Files (fileio.c): whether path is a file or a directory; its size, or -1;
 * when it was modified, or 0. */
off_t   dashs(const char *fname);
time_t  dasht(const char *fname);
int dashf(const char *fname);
int dashd(const char *fname);
/* dasht() for time4_t: fileheader_t, now and the time4 helpers */
static inline time4_t dasht4(const char *fname) {
    return time_to_time4(dasht(fname));
}
/* These return 0, or -1. Rename() also moves to another file system. */
int Rename(const char *src, const char *dst);
int Copy(const char *src, const char *dst);
int Mkdir(const char *path);
int RmTree(const char *path);
int OpenCreate(const char *path, int flags);
int file_append_len(const char *file, const char *buf, int len);
int file_append(const char *file, const char *string); // does not append "\n"
int file_appendv(const char *file, const char *fmt, va_list ap) GCC_CHECK_FORMAT(2, 0);
int file_appendf(const char *file, const char *fmt, ...) GCC_CHECK_FORMAT(2,3);
int file_exist_entry(const char *file, const char *key);
int file_find_entry(const char *file, const char *key);

/* Files of records (records.c): how many; how many were read from id (from
 * 1) on, or -1. */
int get_num_records(const char *fpath, size_t size);
int get_records(const char *fpath, void *rptr, size_t size, int id, size_t number);

/* Logs (logfile.c). */
int log_filev(const char *fn, const char *fmt, va_list ap) GCC_CHECK_FORMAT(2, 0);
int log_filef(const char *fn, const char *fmt, ...) GCC_CHECK_FORMAT(2,3);
int log_file(const char *fn, const char *msg);

/* Text (text.c). */
int  mb_bytes(const char *s);
int  mb_width(const char *s);
int    mbs_status(const char *s, int pos);
void   mbs_safe_trim(char *s);
char * mbs_strstr(const char *pool, const char *ptr);
const char *skip_control_sequence(const char *src);
int  strip_control_sequence(char *buf, const char *str);

/* Two-step verification (secrets.c). */
/* Generate 16-character Base32 random secret key. secret_base32 size >= 17. */
void generate_2fa_secret(char secret_base32[17]);
/* Generate 8-digit random backup recovery code */
void generate_backup_code(char code_out[9]);

#endif
