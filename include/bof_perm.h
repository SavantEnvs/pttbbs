/*
 * bof_perm.h - the permissions and roles of accounts.
 * From the headers of pttbbs, see its LICENSE.
 */

#ifndef INCLUDE_BOF_PERM_H
#define INCLUDE_BOF_PERM_H

#include "bof_struct.h"

#define PERM_BASIC        000000000001 /* log in */
#define PERM_CHAT         000000000002 /* chat rooms */
#define PERM_PAGE         000000000004 /* talk to others */
#define PERM_POST         000000000010 /* post */
#define PERM_ACCEPTED     000000000020 /* verified */
#define PERM_MAILLIMIT    000000000040 /* no mail quota */
#define PERM_CLOAK        000000000100 /* cloaked */
#define PERM_SEECLOAK     000000000200 /* sees the cloaked */
#define PERM_XEMPT        000000000400 /* never expires */
#define PERM_SYSOPHIDE    000000001000 /* hidden as a sysop */
#define PERM_BM           000000002000 /* may moderate */
#define PERM_ACCOUNTS     000000004000 /* account admin */
#define PERM_CHATROOM     000000010000 /* chat room admin */
#define PERM_BOARDS       000000020000 /* board admin */
#define PERM_SYSOP        000000040000 /* sysop */
#define PERM_BBSADM       000000100000 /* BBSADM */
#define PERM_NOTOP        000000200000 /* not in rankings */
#define PERM_VIOLATELAW   000000400000 /* punished */
#define PERM_ANGEL        000001000000 /* may be an angel */
#define PERM_NEED_APPROVAL    000002000000 /* needs approval by hand */
#define PERM_VIEWSYSOP    000004000000 /* shown as a sysop */
#define PERM_LOGUSER      000010000000 /* logged */
#define PERM_NOCITIZEN    000020000000 /* may not vote */
#define PERM_GROUP_LEAD   000040000000 /* group lead */
#define PERM_ACCTREG      000100000000 /* account reviewer */
#define PERM_PRG          000200000000 /* programmer */
#define PERM_ACTION       000400000000 /* event staff */
#define PERM_PAINT        001000000000 /* art staff */
#define PERM_POLICE_MAN   002000000000 /* police admin */
#define PERM_GROUP_OP     004000000000 /* group moderator */
#define PERM_OLDSYSOP     010000000000 /* retired sysop */
#define PERM_POLICE       020000000000 /* police */
// All 32 are taken.

#define NUMPERMS        32

#define PERM_DEFAULT    (PERM_BASIC | PERM_CHAT | PERM_PAGE )
#define PERM_MANAGER    (PERM_ACCTREG | PERM_ACTION | PERM_PAINT)
#define PERM_ADMIN      (PERM_ACCOUNTS | PERM_BOARDS | PERM_SYSOP | \
                         PERM_GROUP_OP | PERM_GROUP_LEAD | PERM_MANAGER)
#define PERM_LOGINCLOAK (PERM_SYSOP | PERM_ACCOUNTS)
/* A site admin (Lemmy's local_user.admin), see person.ctl enable-sysop. */
#define PERM_SITE_ADMIN (PERM_BASIC | PERM_CHAT | PERM_PAGE | PERM_POST | \
                         PERM_ACCEPTED | PERM_MAILLIMIT | PERM_CLOAK |     \
                         PERM_SEECLOAK | PERM_XEMPT | PERM_SYSOPHIDE |    \
                         PERM_BM | PERM_ACCOUNTS | PERM_CHATROOM |        \
                         PERM_BOARDS | PERM_SYSOP | PERM_BBSADM)
/* What taking an admin away removes: not what every user has. */
#define PERM_ADMIN_ONLY (PERM_SITE_ADMIN & ~(PERM_DEFAULT | PERM_POST |     \
                                             PERM_ACCEPTED | PERM_MAILLIMIT | \
                                             PERM_BM))
#define PERM_SEEULEVELS (PERM_SYSOP)
#define PERM_SEEBLEVELS (PERM_SYSOP | PERM_BM)
#define PERM_NOTIMEOUT  (PERM_SYSOP)
#define PERM_READMAIL   (PERM_BASIC)
#define PERM_FORWARD    (PERM_ACCEPTED)    /* to do the forwarding */
#define PERM_INTERNET   (PERM_ACCEPTED)

/* Staff levels, highest first: PERM_LEVEL_N is any permission of level N or
 * above. 2 is registered (PERM_ACCEPTED), 1 everyone else; see perm_level(). */
#define PERM_LEVEL_6    (PERM_SYSOP | PERM_BBSADM | PERM_BOARDS | \
                         PERM_ACCOUNTS | PERM_POLICE_MAN)
#define PERM_LEVEL_5    (PERM_LEVEL_6 | PERM_GROUP_LEAD | PERM_POLICE | \
                         PERM_ACCTREG)
#define PERM_LEVEL_4    (PERM_LEVEL_5 | PERM_GROUP_OP | PERM_ACTION | PERM_PAINT | \
                         PERM_CHATROOM | PERM_PRG | PERM_OLDSYSOP | \
                         PERM_VIEWSYSOP)
#define PERM_LEVEL_3    (PERM_LEVEL_4 | PERM_BM | PERM_ANGEL)
#define PERM_LEVEL_2    (PERM_LEVEL_3 | PERM_ACCEPTED)

static inline int
perm_level(unsigned int userlevel)
{
    return (userlevel & PERM_LEVEL_6) ? 6 : (userlevel & PERM_LEVEL_5) ? 5 :
           (userlevel & PERM_LEVEL_4) ? 4 : (userlevel & PERM_LEVEL_3) ? 3 :
           (userlevel & PERM_LEVEL_2) ? 2 : 1;
}

#define PERM_HIDE(u)    (u && (u)->userlevel & PERM_SYSOPHIDE)

#define ROLE_ANGEL_CIA          0x00000001  /* Angel: CIA. */
#define ROLE_ANGEL_ACTIVITY     0x00000002  /* Angel: For activities, no assign. */
#define ROLE_ANGEL_ARCHANGEL    0x00000080  /* Angel: Arch-Angel */
#define ROLE_POLICE_ANONYMOUS   0x00000100  /* Police: Anonymous account. */

#define ROLE_HIDE_FROM          (ROLE_ANGEL_CIA | ROLE_POLICE_ANONYMOUS)

#define IS_BOARD(bptr)   ((bptr)->brdname[0] && \
                          !((bptr)->brdattr & BRD_GROUPBOARD))
#define IS_GROUP(bptr)   ((bptr)->brdname[0] && \
                          ((bptr)->brdattr & BRD_GROUPBOARD))
/* A group whose list shows the boards in it: entering the hot board group
 * shows the hot boards instead. */
#define GROUP_LISTS_BOARDS(bptr) (IS_GROUP(bptr) && \
                          !((bptr)->brdattr & BRD_TOP))

#define IS_OPENBRD(bptr) \
   (!(((bptr)->brdattr & (BRD_HIDE | BRD_TOP)) ||             \
      ((bptr)->level && !((bptr)->brdattr & BRD_POSTMASK) &&  \
       ((bptr)->level &                                       \
        ~(PERM_BASIC|PERM_CHAT|PERM_PAGE|PERM_POST|PERM_ACCEPTED)))))

#endif /* INCLUDE_BOF_PERM_H */
