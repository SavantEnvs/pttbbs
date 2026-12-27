/*
 * friend.c - the client of friend.svc: friends online and members of hidden
 * boards.
 *
 * Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
 * SPDX-License-Identifier: MIT
 */

#include "client_int.h"

extern SHM_t *SHM;

static int send_friendd_req(const char *json_payload) {
    char resp[256];
    if (svc_request(GET_SVC_SOCKET(friend), json_payload, resp, sizeof(resp)) < 0) {
        return -1;
    }
    return (strstr(resp, "\"success\":true") != NULL) ? 0 : -1;
}

/* For state-changing, idempotent requests: with no local fallback, a request
 * dropped by friend.svc ("service overloaded") must not be silently lost. */
static int send_friendd_req_retry(const char *json_payload) {
    int ret = -1;
    for (int tries = 0; tries < 3 && ret != 0; tries++) {
        if (tries)
            usleep(20000);
        ret = send_friendd_req(json_payload);
    }
    return ret;
}

int friend_svc_login(const char *userid, pid_t pid, int sid) {
    if (!userid || !*userid) {
        return -1;
    }
    AUTO_STR(payload, "{\"action\":\"login\",\"userid\":\"%s\",\"pid\":%d,\"sid\":%d}\n", userid, (int)pid, sid);
    return send_friendd_req(payload);
}

int friend_svc_logout(const char *userid, pid_t pid) {
    if (!userid || !*userid) {
        return -1;
    }
    AUTO_STR(payload, "{\"action\":\"logout\",\"userid\":\"%s\",\"pid\":%d}\n", userid, (int)pid);
    return send_friendd_req_retry(payload);
}

int friend_svc_reload(const char *userid) {
    if (!userid || !*userid) {
        return -1;
    }
    AUTO_STR(payload, "{\"action\":\"reload\",\"userid\":\"%s\"}\n", userid);
    return send_friendd_req(payload);
}

int friend_svc_sync(const char *userid, uint32_t person, pid_t pid, int sid) {
    if (!userid || !*userid || !person || pid <= 0 || sid < 0) {
        return -1;
    }
    AUTO_STR(payload, "{\"action\":\"friend_sync\",\"userid\":\"%s\",\"uid\":%u,\"pid\":%d,\"sid\":%d}\n",
             userid, person, (int)pid, sid);
    return send_friendd_req_retry(payload);
}

static uint32_t hbfl_cached_uid = 0;
static int     hbfl_cached_gen = -1;
static time4_t hbfl_cached_time = 0;
static time4_t hbfl_fail_time = 0;
static int     hbfl_cached_count = 0;
static int     hbfl_cached_cap = 0;
static int    *hbfl_cached_bids = NULL;

int friend_svc_hbfl_reload(int bid) {
    hbfl_cached_gen = -1;
    hbfl_fail_time = 0;
    bump_hbfl_generation();

    const char *brdname = "";
    if (SHM && bid >= 1 && bid <= MAX_BOARD && SHM->bcache[bid - 1].brdname[0]) {
        brdname = SHM->bcache[bid - 1].brdname;
    }

    AUTO_STR(payload, "{\"action\":\"hbfl_reload\",\"bid\":%d,\"brdname\":\"%s\"}\n", bid, brdname);
    /* A dropped reload (e.g. "service overloaded") would leave friend.svc
     * serving a stale list with no later mtime poll; reload is idempotent. */
    return send_friendd_req_retry(payload);
}

static int friend_svc_hbfl_query_user(uint32_t person) {
    AUTO_STR(payload, "{\"action\":\"hbfl_user\",\"uid\":%u}\n", person);

    char resp[16384];
    if (svc_request(GET_SVC_SOCKET(friend), payload, resp, sizeof(resp)) < 0) {
        return -1;
    }

    if (strstr(resp, "\"success\":true") == NULL) {
        return -1;
    }

    /* The cache is rewritten below; invalidate first so a parse failure
     * can't leave another uid's cache entry "valid" but emptied. */
    hbfl_cached_uid = 0;
    hbfl_cached_gen = -1;
    hbfl_cached_count = 0;
    const char *bids_ptr = strstr(resp, "\"bids\":[");
    if (bids_ptr != NULL) {
        bids_ptr += 8;
        if (strchr(bids_ptr, ']') == NULL) {
            return -1;
        }
        while (*bids_ptr && *bids_ptr != ']') {
            while (*bids_ptr && (*bids_ptr < '0' || *bids_ptr > '9') && *bids_ptr != ']') {
                bids_ptr++;
            }
            if (*bids_ptr == ']' || !*bids_ptr) {
                break;
            }
            char *endptr = NULL;
            long b = strtol(bids_ptr, &endptr, 10);
            if (endptr == bids_ptr) {
                break;
            }
            if (b >= 1 && b <= MAX_BOARD) {
                int bid_val = (int)b;
                if (hbfl_cached_count == 0 || bid_val > hbfl_cached_bids[hbfl_cached_count - 1]) {
                    if (hbfl_cached_count >= hbfl_cached_cap) {
                        int new_cap = hbfl_cached_cap ? hbfl_cached_cap * 2 : 16;
                        int *new_buf = (int *)realloc(hbfl_cached_bids, (size_t)new_cap * sizeof(int));
                        if (!new_buf) {
                            return -1;
                        }
                        hbfl_cached_bids = new_buf;
                        hbfl_cached_cap = new_cap;
                    }
                    hbfl_cached_bids[hbfl_cached_count++] = bid_val;
                }
            }
            bids_ptr = endptr;
        }
    }
    return 0;
}

int friend_svc_is_hidden_board_friend(int bid, uint32_t uid) {
    if (bid <= 0 || bid > MAX_BOARD || !uid) {
        return 0;
    }
    int shm_gen = get_hbfl_generation();
    time4_t cur_time = time4(NULL);

    if (hbfl_cached_uid != uid ||
        hbfl_cached_gen < 0 ||
        hbfl_cached_gen != shm_gen ||
        time4_diff(cur_time, hbfl_cached_time) >= HBFLexpire) {
        if (time4_is_valid(hbfl_fail_time) && time4_diff(cur_time, hbfl_fail_time) < 5) {
            return -1;
        }
        if (friend_svc_hbfl_query_user(uid) < 0) {
            hbfl_fail_time = cur_time;
            return -1;
        }
        hbfl_fail_time = 0;
        hbfl_cached_uid = uid;
        hbfl_cached_gen = shm_gen; /* generation observed before the query */
        hbfl_cached_time = cur_time;
    }

    if (hbfl_cached_count <= 0 || !hbfl_cached_bids) {
        return 0;
    }
    int lo = 0, hi = hbfl_cached_count - 1;
    while (lo <= hi) {
        int mid = lo + ((hi - lo) >> 1);
        int v = hbfl_cached_bids[mid];
        if (v == bid) {
            return 1;
        }
        if (v < bid) {
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
    }
    return 0;
}
