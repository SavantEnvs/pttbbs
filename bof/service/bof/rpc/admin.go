// Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
// SPDX-License-Identifier: MIT

package rpc

import (
	"math"

	"bof/lib/svcmsg"
	"bof/service/bof/flow"
)

func init() {
	register(map[string]command{
		// The permissions (PERM_*) to set and clear, for a reason. The reply
		// has the person_id and what the permissions (bbs_perms) are then.
		"BBS_SET_PERMS": func(f *flow.Flows, r *request) (m svcmsg.Msg, err error) {
			set, clear := r.Int("set"), r.Int("clear")
			if set < 0 || set > math.MaxUint32 {
				r.bad("set")
			}
			if clear < 0 || clear > math.MaxUint32 {
				r.bad("clear")
			}
			if r.err != nil {
				return nil, r.err
			}
			id, after, err := f.SetPerms(r.Actor, r.Text("person_name"), uint32(set), uint32(clear), r.Text("reason"))
			if err != nil {
				return nil, err
			}
			m.AddInt("person_id", int64(id))
			m.AddInt("bbs_perms", int64(after))
			return m, nil
		},
		"PURGE_PERSON": func(f *flow.Flows, r *request) (svcmsg.Msg, error) {
			return nil, f.PurgePerson(r.Actor, r.Text("person_name"), r.Text("reason"))
		},
		"REMOVE_COMMUNITY": func(f *flow.Flows, r *request) (svcmsg.Msg, error) {
			return nil, f.RemoveCommunity(r.Actor, r.Text("community_name"), r.Text("reason"))
		},
		// By the gateway, after the user changed the password, or reset it
		// by a code mailed to email.
		"BBS_PASSWORD_CHANGED": func(f *flow.Flows, r *request) (svcmsg.Msg, error) {
			return nil, f.PasswordChanged(r.Actor, r.Text("email"))
		},
	})
}
