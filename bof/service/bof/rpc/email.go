// Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
// SPDX-License-Identifier: MIT

package rpc

import (
	"bof/lib/svcmsg"
	"bof/service/bof/flow"
)

func init() {
	register(map[string]command{
		// accept: also accept the account by it.
		"SET_CONTACT_EMAIL": func(f *flow.Flows, r *request) (m svcmsg.Msg, err error) {
			email, accept := r.Text("email"), r.Bool("accept")
			if r.err != nil {
				return nil, r.err
			}
			return nil, f.SetContactEmail(r.Actor, email, accept)
		},
	})
}
