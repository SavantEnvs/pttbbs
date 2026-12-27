/*
 * bof_const.h - what bof and the BBS it is built into agree on: sizes of
 * names, the bits of posts, boards and accounts, and names of files.
 *
 * Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
 * SPDX-License-Identifier: MIT
 *
 * The bits are as the BBS keeps them in its records: never change them.
 */

#ifndef BOF_CONST_H
#define BOF_CONST_H

#include <stddef.h>

#include "bof_config.h"

/* Sizes ("SIZE" with the NUL) of the names of persons and boards, passwords
 * and addresses; IDLEN is also made into a string, so it is only a number. */
#define IDLEN 12
#define BRDNAME_SIZE (IDLEN + 1)
#define IPV4LEN 15
#define EMAILSZ 50
#define PW_PLAIN_LEN 72             /* what bcrypt takes */
#define PW_PLAIN_SIZE (PW_PLAIN_LEN + 1)
/* Titles of boards and posts, and the file name of a post. */
#define BTLEN 41
#define TTLEN 64
#define FNSIZE 22
#define FNLEN (FNSIZE - 1)
/* Buffers of short texts, and of a line with its colors. */
#define STRLEN 80
#define ANSILINELEN 511

/* bof_post_t.bbs_modes. Mails and gem entries give some bits a meaning of
 * their own. */
#define FILE_LOCAL            0x0001    /* posts: not sent elsewhere */
#define FILE_READ             0x0001    /* mails */
#define FILE_MARKED           0x0002
#define FILE_DIGEST           0x0004    /* posts: old ones only */
#define FILE_REPLIED          0x0004    /* mails */
#define FILE_BOTTOM           0x0008    /* posts: a pinned copy */
#define FILE_MULTI            0x0008    /* mails: to many */
#define FILE_SOLVED           0x0010
#define FILE_HIDE             0x0020    /* posts: locked; gem: hidden */
#define FILE_PETITION         0x0040
#define FILE_BM               0x0040    /* gem: for moderators */
#define FILE_LEGACY_ANONYMOUS 0x0080    /* old ones only */
#define FILE_SUSPICIOUS       0x0100
/* Posts whose money is something else, or none. */
#define INVALIDMONEY_MODES (FILE_DIGEST | FILE_PETITION)

/* bof_community_t.bbs_attr; three more were used long ago. */
#define BRD_NOCOUNT           0x00000002    /* not in statistics */
#define BRD_GROUPBOARD        0x00000008
#define BRD_HIDE              0x00000010    /* read by its members only */
#define BRD_POSTMASK          0x00000020    /* bbs_level is to post, not read */
#define BRD_ANONYMOUS         0x00000040
#define BRD_DEFAULTANONYMOUS  0x00000080
#define BRD_NOCREDIT          0x00000100    /* posts earn nothing */
#define BRD_PETITION          0x00000200
#define BRD_WARNEL            0x00000400    /* to be closed */
#define BRD_TOP               0x00000800    /* the group of hot boards */
#define BRD_NO_COMMENTS       0x00001000
#define BRD_ANGELANONYMOUS    0x00002000
#define BRD_BMCOUNT           0x00004000
#define BRD_SYMBOLIC          0x00008000    /* unused */
#define BRD_NO_DOWNVOTE       0x00010000
#define BRD_RESTRICTEDPOST    0x00040000    /* its members only post */
#define BRD_NOREG_CAN_POST    0x00080000
#define BRD_COOLDOWN          0x00100000    /* slow mode */
#define BRD_CPLOG             0x00200000    /* a post tells of crossposts */
#define BRD_NO_FAST_COMMENT   0x00400000
#define BRD_COMMENT_SHOWIP    0x00800000
#define BRD_OVER18            0x01000000
#define BRD_NOREPLY           0x02000000
#define BRD_ALIGNEDCMT        0x04000000
#define BRD_NOSELFDELPOST     0x08000000    /* authors do not delete */
#define BRD_BM_MASK_CONTENT   0x10000000    /* moderators mask text */
#define BRD_SCORE             0x20000000
#define BRD_COMMENT_READONLY  0x40000000

/* bbs_perms of a person, and bbs_level of a board. All 32 are taken. */
#define PERM_BASIC            0x00000001    /* log in */
#define PERM_CHAT             0x00000002
#define PERM_PAGE             0x00000004    /* talk to others */
#define PERM_POST             0x00000008
#define PERM_ACCEPTED         0x00000010    /* verified */
#define PERM_MAILLIMIT        0x00000020    /* no quota of mails */
#define PERM_CLOAK            0x00000040
#define PERM_SEECLOAK         0x00000080
#define PERM_XEMPT            0x00000100    /* never expires */
#define PERM_SYSOPHIDE        0x00000200    /* not shown as a sysop */
#define PERM_BM               0x00000400    /* may be a moderator */
#define PERM_ACCOUNTS         0x00000800    /* admin of accounts */
#define PERM_CHATROOM         0x00001000    /* admin of chat rooms */
#define PERM_BOARDS           0x00002000    /* admin of boards */
#define PERM_SYSOP            0x00004000
#define PERM_BBSADM           0x00008000
#define PERM_NOTOP            0x00010000    /* not ranked */
#define PERM_VIOLATELAW       0x00020000    /* being punished */
#define PERM_ANGEL            0x00040000
#define PERM_NEED_APPROVAL    0x00080000    /* accepted by hand only */
#define PERM_VIEWSYSOP        0x00100000    /* shown as a sysop */
#define PERM_LOGUSER          0x00200000    /* watched by the logs */
#define PERM_NOCITIZEN        0x00400000    /* no votes */
#define PERM_GROUP_LEAD       0x00800000
#define PERM_ACCTREG          0x01000000    /* reviews accounts */
#define PERM_PRG              0x02000000    /* programs the BBS */
#define PERM_ACTION           0x04000000    /* runs events */
#define PERM_PAINT            0x08000000    /* draws */
#define PERM_POLICE_MAN       0x10000000    /* leads the police */
#define PERM_GROUP_OP         0x20000000    /* moderates a group */
#define PERM_OLDSYSOP         0x40000000
#define PERM_POLICE           0x80000000
#define NUMPERMS 32

/* What an account begins with; what reads mails. */
#define PERM_DEFAULT (PERM_BASIC | PERM_CHAT | PERM_PAGE)
#define PERM_READMAIL PERM_BASIC
/* What Lemmy's AddAdmin gives, and what it takes back: not what every user
 * may have. */
#define PERM_ADMIN_ONLY \
    (PERM_CLOAK | PERM_SEECLOAK | PERM_XEMPT | PERM_SYSOPHIDE | \
     PERM_ACCOUNTS | PERM_CHATROOM | PERM_BOARDS | PERM_SYSOP | PERM_BBSADM)
#define PERM_SITE_ADMIN \
    (PERM_ADMIN_ONLY | PERM_DEFAULT | PERM_POST | PERM_ACCEPTED | \
     PERM_MAILLIMIT | PERM_BM)

/* bbs_2fa: when a code is asked. */
typedef enum {
    U_2FA_OFF = 0,
    U_2FA_ALWAYS = 1,
    U_2FA_NEWIP = 2,            /* from another address than the last */
} U_2FA;

/* bbs_pager: whose chat messages are taken. */
#define CHATMSG_OFF           0
#define CHATMSG_ON            1             /* all but the reject list */
#define CHATMSG_FRIENDONLY    4

/* Alerts for the sessions of a person (ipc_alert_send()). */
#define ALERT_NEW_MAIL        0x01
#define ALERT_PWD_PERM        0x02

/* Names that are no account's: a guest, one to be made. */
#define STR_GUEST "guest"
#define STR_REGNEW "new"

/* Kinds of titles, see subject_ex(). */
enum {
    SUBJECT_NORMAL,
    SUBJECT_REPLY,
    SUBJECT_FORWARD,
    SUBJECT_HIDDEN,
    SUBJECT_BLOCKED,
};

/* Files of a board, a person, or the site. */
#define FN_DIR ".DIR"
#define FN_MODLOG "modlog"                  /* may be edited */
#define FN_MODLOG_AUDIT "modlog.audit"      /* may not */
#define FN_MUTED "muted"
#define FN_OVERRIDES "overrides"
#define FN_REJECT "reject"
#define FN_VISABLE "visable"                /* (sic) who may read */
#define FN_POLL_VOTERS "can_vote"
#define FN_POST_NOTE "post.note"
#define FN_POSTTYPE "posttype"
#define FN_USER_MUTED_HISTORY "muted.history"
#define FN_RECENTPAY "money.recent"
#define FN_USIES "usies"
#define FN_CONF_RESERVED_ID "etc/reserved.id"
#define FN_HIDDEN_POST "etc/hidden_post"    /* what is shown of one */
#define FN_MAIL_NEWUSER_NOTICE "etc/mail_newuser_notice"
#define GEM_DIGEST_DIR "DIGEST"             /* in the gem area of a board */
#define DIR_PURGED_HOME "purged/home"
#ifndef FN_SAFEDEL
#define FN_SAFEDEL ".deleted"               /* the file of a deleted post */
#endif
#ifndef SZ_RECENTPAY
#define SZ_RECENTPAY 16000
#endif
#ifndef GET_SVC_SOCKET
#define GET_SVC_SOCKET(name) (BBSHOME "/run/" #name ".svc.sock")
#endif

/* Deleted posts stay in the list on boards with so many users (0: all). */
#ifndef SAFE_ARTICLE_DELETE_NUSER
#define SAFE_ARTICLE_DELETE_NUSER 50
#endif

/* The indent of the fields of a modlog record; what begins each comment that
 * nest.svc writes, which no one can type. */
#define MODLOG_INDENT "  "
#define COMMENT_LINE_MARK '\x1e'

#define DAY_SECONDS 86400

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif
#ifndef ARRAY_SIZE
#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))
#endif

#endif
