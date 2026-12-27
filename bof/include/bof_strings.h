/*
 * bof_strings.h - the texts that BoF shows or keeps for people, which who
 * links libbof gives (common/bbs/bof_strings.c): BoF has none of its own.
 *
 * Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
 * SPDX-License-Identifier: MIT
 */

#ifndef BOF_STRINGS_H
#define BOF_STRINGS_H

/* Arrays, so that they can be in the tables of static data. */

/* Settings of boards. */
extern const char bof_str_set_hidden[];
extern const char bof_str_set_hot_when_hidden[];
extern const char bof_str_set_post_by_others[];
extern const char bof_str_set_reply[];
extern const char bof_str_set_self_delete[];
extern const char bof_str_set_comments[];
extern const char bof_str_set_comment_edit[];
extern const char bof_str_set_rating[];
extern const char bof_str_set_downvote[];
extern const char bof_str_set_minors[];
extern const char bof_str_set_title[];
extern const char bof_str_set_petition_limits[];

/* Their values. */
extern const char bof_str_hidden[];
extern const char bof_str_open_to_all[];
extern const char bof_str_may[];
extern const char bof_str_may_not[];
extern const char bof_str_off[];
extern const char bof_str_on[];
extern const char bof_str_forbidden[];
extern const char bof_str_allowed[];
extern const char bof_str_no_limit[];

/* Limits, as "<logins> 20 <at least> / <badpost> 3 <at most>". */
extern const char bof_str_limit_logins[];
extern const char bof_str_limit_badpost[];
extern const char bof_str_limit_at_least[];
extern const char bof_str_limit_at_most[];

/* What moderators write for a board. */
extern const char bof_str_file_notes[];
extern const char bof_str_file_post_note[];
extern const char bof_str_file_modlog[];
extern const char bof_str_file_visible[];
extern const char bof_str_file_poll_voters[];
extern const char bof_str_file_post_types[];

/* Actions of the modlog. */
extern const char bof_str_mod_edit_settings[];
extern const char bof_str_mod_remove_file[];
extern const char bof_str_mod_edit_file[];
extern const char bof_str_mod_mark_suspicious[];
extern const char bof_str_mod_unmark_suspicious[];
extern const char bof_str_mod_lock_post[];
extern const char bof_str_mod_unlock_post[];

/* Who did them. */
extern const char bof_str_role_moderator[];
extern const char bof_str_role_group_lead[];
extern const char bof_str_role_group_op[];
extern const char bof_str_role_board_admin[];
extern const char bof_str_role_sysop[];
extern const char bof_str_role_staff[];

/* Others. */
extern const char bof_str_item[];
extern const char bof_str_ellipsis[];

#endif
