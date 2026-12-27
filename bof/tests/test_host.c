/*
 * Tests of what a BBS provides to bof (bof_site.host): what bof does without,
 * with one that fails, and that ours has all of it.
 *
 * Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
 * SPDX-License-Identifier: MIT
 */

#include "bbs.h"
#include "bof_test.h"
#include "bof_storage.h"
#include "../bof_int.h"

int bof_test_failures;

#define BOARD "Alpha"
#define BDIR  "boards/A/" BOARD

static const char *
slurp(const char *path)
{
    static char buf[4096];
    size_t n = 0;
    FILE *fp = fopen(path, "r");

    if (fp) {
        n = fread(buf, 1, sizeof(buf) - 1, fp);
        fclose(fp);
    }
    buf[n] = '\0';
    return fp ? buf : "(none)";
}

static void
spill(const char *path, const char *text)
{
    FILE *fp = fopen(path, "w");

    if (!fp || fputs(text, fp) == EOF)
        EXPECT(!"spill");
    if (fp)
        fclose(fp);
}

// The names may be in stores, and the files are on every site.
static const struct {
    bof_custom_field_t field;
    const char *name, *path;
} fields[] = {
    { BOF_CUSTOM_FIELD_SIDEBAR, "sidebar", BDIR "/notes" },
    { BOF_CUSTOM_FIELD_SUBMIT_TEXT, "submit_text", BDIR "/" FN_POST_NOTE },
    { BOF_CUSTOM_FIELD_POST_TAGS, "post_tags", BDIR "/" FN_POSTTYPE },
    { BOF_CUSTOM_FIELD_TOPIC_TEMPLATE, "topic_template",
      BDIR "/postsample.3" },
    { BOF_CUSTOM_FIELD_ALLOWED_USERS, "allowed_users", BDIR "/" FN_VISABLE },
    { BOF_CUSTOM_FIELD_POLL_ALLOWED_USERS, "poll_allowed_users",
      BDIR "/" FN_POLL_VOTERS },
    { BOF_CUSTOM_FIELD_BBS_MODLOG_TEXT, "bbs_modlog_text",
      BDIR "/" FN_MODLOG },
    { BOF_CUSTOM_FIELD_REGISTRATION_MODE, "registration_mode", "NO_REG" },
    { BOF_CUSTOM_FIELD_RESERVED_USERNAMES, "reserved_usernames",
      FN_CONF_RESERVED_ID },
};

static void
test_bbs_has_all(void)
{
    // Nothing but pointers to functions.
    void *members[sizeof(bof_host_ops_t) / sizeof(void *)];

    memcpy(members, bof_site.host, sizeof(members));
    for (size_t i = 0; i < ARRAY_SIZE(members); i++)
        EXPECT(members[i] != NULL);

    EXPECT_INT(ARRAY_SIZE(fields), BOF_NUM_CUSTOM_FIELDS);
    for (size_t i = 0; i < ARRAY_SIZE(fields); i++) {
        bof_custom_field_t f = fields[i].field;
        const char *path = fields[i].path;
        const char *c = strncmp(path, BDIR, strlen(BDIR)) == 0 ? BOARD : NULL;
        int n = f == BOF_CUSTOM_FIELD_TOPIC_TEMPLATE ? 3 : 0, changed;
        int64_t at;
        char *text;

        EXPECT_INT(f, i);
        EXPECT_STR(bof_custom_field_name(f), fields[i].name);
        EXPECT_INT(bof_get_custom_field(f, c, n, &text), BOF_OK);
        EXPECT(text == NULL);
        EXPECT_INT(bof_custom_field_updated_at(f, c, n, &at), BOF_OK);
        EXPECT_INT(at, 0);
        if (f == BOF_CUSTOM_FIELD_REGISTRATION_MODE) {
            // The operators make it; bof does not.
            EXPECT(bof_set_custom_field(f, c, n, "closed", NULL) != BOF_OK);
            spill(path, "");
            EXPECT_INT(bof_get_custom_field(f, c, n, &text), BOF_OK);
            EXPECT(text && strcmp(text, "closed") == 0);
            free(text);
            unlink(path);
            continue;
        }
        EXPECT_INT(bof_set_custom_field(f, c, n, "one\ntwo\n", &changed),
                   BOF_OK);
        EXPECT_INT(changed, 1);
        EXPECT_STR(slurp(path), "one\ntwo\n");
        EXPECT_INT(bof_get_custom_field(f, c, n, &text), BOF_OK);
        EXPECT(text && strcmp(text, "one\ntwo\n") == 0);
        free(text);
        EXPECT_INT(bof_custom_field_updated_at(f, c, n, &at), BOF_OK);
        EXPECT(at > time(NULL) - 60 && at <= time(NULL) + 1);
        EXPECT_INT(bof_set_custom_field(f, c, n, NULL, &changed), BOF_OK);
        EXPECT_INT(changed, 1);
        EXPECT(access(path, F_OK) != 0);
        EXPECT_INT(bof_set_custom_field(f, c, n, NULL, &changed), BOF_OK);
        EXPECT_INT(changed, 0);
    }

    // One there that cannot be read is not one that is not there.
    char *text;
    mkdir(BDIR "/" FN_POSTTYPE, 0755);
    EXPECT(bof_get_custom_field(BOF_CUSTOM_FIELD_POST_TAGS, BOARD, 0, &text) !=
           BOF_OK);
    EXPECT(text == NULL);
    rmdir(BDIR "/" FN_POSTTYPE);
}

static void
test_bbs_answers(void)
{
    char *archive = (char[PATHLEN]){ "" }, *mail = (char[PATHLEN]){ "" };

    EXPECT_INT(bof_bbs_registration_open(), 1);
    spill("NO_REG", "");
    EXPECT_INT(bof_bbs_registration_open(), 0);
    unlink("NO_REG");

    // The first word of a line.
    spill(FN_CONF_RESERVED_ID, "# names\n\n badname  why\ngood badword\n");
    EXPECT_INT(bof_bbs_check_new_name("BadName", NULL),
               BOF_ERR_BBS_NOT_ALLOWED);
    EXPECT(bof_bbs_check_new_name("badword", NULL) != BOF_ERR_BBS_NOT_ALLOWED);
    unlink(FN_CONF_RESERVED_ID);
    EXPECT(bof_bbs_check_new_name("badname", NULL) != BOF_ERR_BBS_NOT_ALLOWED);
    EXPECT_INT(bof_bbs_check_new_name("guest", NULL),
               BOF_ERR_INVALID_BODY_FIELD);

    for (int i = 0; i < BOF_NUM_ROLES; i++) {
        const char *name = bof_host_community_of_role(i);
        EXPECT(name && bof_host_has_role(name, i));
        EXPECT(!bof_host_has_role(BOARD, i));
    }

    // As uquery.svc reads it.
    bof_person_note("REGISTER", "tester", "1.2.3.4");
    EXPECT(strstr(slurp(FN_USIES), " REGISTER tester       1.2.3.4\n"));
    EXPECT_INT(bof_host_append_log(BOF_LOG_MODLOG, BOARD, "a\n", "b\n"), 0);
    EXPECT_STR(slurp(BDIR "/" FN_MODLOG), "a\n");
    EXPECT_STR(slurp(BDIR "/" FN_MODLOG_AUDIT), "b\n");

    bof_host_create_person_files("tester");
    EXPECT(dashd("home/t/tester"));
    mkdir("home/t/tester/man", 0755);
    EXPECT_INT(bof_host_restored_mail_folder("tester", mail, PATHLEN), 1);
    EXPECT_STR(mail, "home/t/tester/man");
    EXPECT_INT(bof_host_purge_person_files("tester", archive, PATHLEN), 0);
    EXPECT(dashd(archive) && !dashd("home/t/tester"));
    // An older one there steps aside.
    bof_host_archived_mail_folder(archive, mail, PATHLEN);
    EXPECT(!dashd(mail));
    EXPECT_INT(bof_host_restored_mail_folder("tester", mail, PATHLEN), 0);
}

static void
expect_defaults(void)
{
    bof_bbs_post_type_name_t types[BOF_BBS_MAX_POST_TYPES];
    char *text;
    int64_t at;

    for (size_t i = 0; i < ARRAY_SIZE(fields); i++) {
        bof_custom_field_t f = fields[i].field;
        int site = f == BOF_CUSTOM_FIELD_REGISTRATION_MODE ||
            f == BOF_CUSTOM_FIELD_RESERVED_USERNAMES;
        const char *c = site ? NULL : BOARD;
        bof_error_t err = site ? BOF_OK : BOF_ERR_BBS_STORAGE_NOT_SUPPORTED;
        EXPECT_INT(bof_get_custom_field(f, c, 0, &text), err);
        EXPECT(text == NULL);
        EXPECT_INT(bof_custom_field_updated_at(f, c, 0, &at), err);
        EXPECT_INT(bof_set_custom_field(f, c, 0, "x", NULL),
                   BOF_ERR_BBS_STORAGE_NOT_SUPPORTED);
        EXPECT(access(fields[i].path, F_OK) != 0);
    }
    EXPECT_INT(bof_bbs_registration_open(), 1);
    EXPECT_INT(bof_bbs_get_post_types(BOARD, types), 0);
    EXPECT(bof_bbs_check_new_name("badname", NULL) != BOF_ERR_BBS_NOT_ALLOWED);
}

static void
test_nothing_provided(void)
{
    static const bof_host_ops_t none;
    bof_actor_t actor = { .name = "boss" };
    char path[PATHLEN] = "x";

    unlink(BDIR "/" FN_MODLOG);
    bof_host_set(&none);
    expect_defaults();
    EXPECT_INT(bof_host_append_log(BOF_LOG_MODLOG, BOARD, "a\n", "b\n"), 0);
    EXPECT(access(BDIR "/" FN_MODLOG, F_OK) != 0);
    EXPECT_INT(bof_host_has_role(BN_ALLPOST, BOF_ROLE_ALL_POSTS), 0);
    EXPECT(bof_host_community_of_role(BOF_ROLE_ALL_POSTS) == NULL);
    EXPECT_INT(bof_host_is_system_username("guest"), 0);
    // The files backend has no other way to tell.
    EXPECT_INT(bof_host_ban_expires("tester", BOARD), 0);
    EXPECT_INT(bof_host_purge_person_files("tester", path, sizeof(path)), 0);
    EXPECT_STR(path, "");
    // Nothing was taken out of the services, so nothing goes back.
    EXPECT_INT(bof_bbs_restore_person(&actor, "tester"), BOF_OK);
    bof_host_set(NULL);
}

static int asked, answer;

static int
get_field(const bof_custom_field_key_t *key GCC_UNUSED, char **text GCC_UNUSED)
{
    asked++;
    return answer;
}

static int
set_field(const bof_custom_field_key_t *key GCC_UNUSED,
          const char *text GCC_UNUSED)
{
    asked++;
    return answer;
}

static int
field_updated_at(const bof_custom_field_key_t *key GCC_UNUSED,
                 int64_t *at GCC_UNUSED)
{
    asked++;
    return answer;
}

static int64_t
no_expires(const char *username GCC_UNUSED, const char *community GCC_UNUSED)
{
    return -1;
}

static void
test_provider_fails(void)
{
    static const bof_host_ops_t ops = {
        .get_custom_field = get_field, .set_custom_field = set_field,
        .custom_field_updated_at = field_updated_at, .ban_expires = no_expires,
    };
    bof_bbs_post_type_name_t types[BOF_BBS_MAX_POST_TYPES];
    bof_actor_t actor = { .name = "boss" };
    char *text;
    int64_t at;

    bof_host_set(&ops);
    answer = BOF_HOST_FAILED;
    // Not the defaults: neither open nor with no names reserved.
    for (size_t i = 0; i < ARRAY_SIZE(fields); i++) {
        bof_custom_field_t f = fields[i].field;
        EXPECT_INT(bof_get_custom_field(f, BOARD, 0, &text), BOF_ERR_UNKNOWN);
        EXPECT_INT(bof_custom_field_updated_at(f, BOARD, 0, &at),
                   BOF_ERR_UNKNOWN);
        EXPECT_INT(bof_set_custom_field(f, BOARD, 0, "x", NULL),
                   BOF_ERR_COULDNT_UPDATE_COMMUNITY);
    }
    EXPECT_INT(asked, 3 * BOF_NUM_CUSTOM_FIELDS);
    EXPECT_INT(bof_bbs_registration_open(), -1);
    EXPECT_INT(bof_bbs_check_new_name("badname", NULL), BOF_ERR_UNKNOWN);
    EXPECT_INT(bof_bbs_get_post_types(BOARD, types), -1);
    int id, approved;
    bof_bbs_account_t a = { .name = "badname" };
    EXPECT_INT(bof_bbs_create_account(&actor, &a, "1.2.3.4", &id, &approved),
               BOF_ERR_UNKNOWN);

    // Nobody posts where it is not known whether they are banned.
    bof_person_t p = { .name = "tester", .bbs_perms = PERM_BASIC | PERM_POST };
    bof_community_t c = { .name = BOARD };
    bof_bbs_rule_t rule;
    EXPECT_INT(bof_bbs_can_post(&p, &c, &rule), BOF_ERR_UNKNOWN);

    // One that does not keep a field leaves it to bof.
    answer = BOF_HOST_NOT_KEPT;
    expect_defaults();
    bof_host_set(NULL);
}

int
main(void)
{
    char dir[] = "/tmp/bof_test_XXXXXX", cmd[64];

    if (!mkdtemp(dir) || chdir(dir) != 0)
        return 1;
    mkdir("home", 0755);
    mkdir("home/t", 0755);
    mkdir("boards", 0755);
    mkdir("boards/A", 0755);
    mkdir(BDIR, 0755);
    mkdir("etc", 0755);
    mkdir("log", 0755);
    person_svc_set_socket("/nonexistent/person.svc.sock");
    bof_community_set(&bof_community_files, NULL);
    RUN(test_bbs_has_all);
    RUN(test_bbs_answers);
    RUN(test_nothing_provided);
    RUN(test_provider_fails);
    if (chdir("/") == 0) {
        snprintf(cmd, sizeof(cmd), "rm -rf %s", dir);
        if (system(cmd) != 0)
            return 1;
    }
    return bof_test_report();
}
