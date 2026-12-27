/*
 * bof_convert.h - the records of the BBS (bof_struct.h) from and to those of
 * bof (bof.h): the only place that knows both (common/bof/convert.c).
 *
 * Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
 * SPDX-License-Identifier: MIT
 *
 * Import fills all of the struct of bof. Export changes a record of the BBS
 * (zeroed first if new): fields that say the same already keep their bytes,
 * and what bof does not know (reserved bytes) stays.
 */

#ifndef INCLUDE_BOF_CONVERT_H
#define INCLUDE_BOF_CONVERT_H

#include "bof.h"
#include "bof_struct.h"

#ifdef __cplusplus
extern "C" {
#endif

/* What was too long for the record, as export returns: text is cut to fit
 * (between characters), but a file name is left as it was. */
#define BOF_CUT_NAME          (1u << 0)
#define BOF_CUT_CREATOR_NAME  (1u << 1)
#define BOF_CUT_DATE          (1u << 2)
#define BOF_CUT_POST_FILE     (1u << 3)
#define BOF_CUT_COUNTS        (1u << 4)   /* out of int16_t: the nearest */

/* A fileheader_t in memory, its texts in the encoding of the program. */
bof_post_t *bof_post_import(bof_post_t *p, const fileheader_t *fh);
unsigned bof_post_export(fileheader_t *fh, const bof_post_t *p);

/* A fileheader_t as it is in the file, its texts in that of the files: in
 * UTF-8 builds, without cutting long titles as those in memory are. */
bof_post_t *bof_post_import_stored(bof_post_t *p, const fileheader_t *fh);
unsigned bof_post_export_stored(fileheader_t *fh, const bof_post_t *p);

/* fh as a const bof_post_t * for a call of bof, until the end of the block;
 * NULL if fh is. */
#define BOF_POST(fh) bof_post_import(&(bof_post_t){ .bbs_modes = 0 }, (fh))

#ifdef __cplusplus
}
#endif

#endif /* INCLUDE_BOF_CONVERT_H */
