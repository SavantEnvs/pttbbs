// Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
// SPDX-License-Identifier: MIT

package rpc

import (
	"bof/lib/svcmsg"
	"bof/service/bof/flow"
)

func init() {
	register(map[string]command{
		// Those not there stay as they are.
		"SAVE_USER_SETTINGS": func(f *flow.Flows, r *request) (svcmsg.Msg, error) {
			var s flow.Settings
			if v, ok := r.Get("display_name"); ok {
				t := string(v)
				s.DisplayName = &t
			}
			if _, ok := r.Get("show_nsfw"); ok {
				b := r.Bool("show_nsfw")
				s.ShowNSFW = &b
			}
			if v, ok := r.Get("bio"); ok {
				t := string(v)
				s.Bio = &t
			}
			if r.err != nil {
				return nil, r.err
			}
			return nil, f.SaveSettings(r.Actor, s)
		},
		"CHANGE_PASSWORD": func(f *flow.Flows, r *request) (svcmsg.Msg, error) {
			return nil, f.ChangePassword(r.Actor, r.Text("old_password"), r.Text("new_password"), r.Text("new_password_verify"))
		},
		// The caller checked the code mailed to email.
		"PASSWORD_CHANGE_AFTER_RESET": func(f *flow.Flows, r *request) (svcmsg.Msg, error) {
			return nil, f.ResetPassword(r.Actor, r.Text("new_password"), r.Text("email"))
		},
		"BBS_SET_PASSWORD": func(f *flow.Flows, r *request) (svcmsg.Msg, error) {
			return nil, f.SetPassword(r.Actor, r.Text("new_password"))
		},
		"BBS_VERIFY_PASSWORD": func(f *flow.Flows, r *request) (svcmsg.Msg, error) {
			return nil, f.VerifyPassword(r.Actor, r.Text("password"))
		},
		"GENERATE_TOTP_SECRET": func(f *flow.Flows, r *request) (m svcmsg.Msg, err error) {
			t, err := f.GenerateTotp(r.Actor, r.Text("password"))
			if err != nil {
				return nil, err
			}
			m.Add("totp_secret_url", t.URL)
			m.Add("bbs_secret", t.Secret)
			for _, c := range t.BackupCodes {
				m.Add("bbs_backup_code", c)
			}
			return m, nil
		},
		"UPDATE_TOTP": func(f *flow.Flows, r *request) (svcmsg.Msg, error) {
			on := r.Bool("enabled")
			if r.err != nil {
				return nil, r.err
			}
			return nil, f.UpdateTotp(r.Actor, r.Text("password"), r.Text("totp_token"), on)
		},
		// A backup code is used up.
		"BBS_VERIFY_TOTP": func(f *flow.Flows, r *request) (svcmsg.Msg, error) {
			return nil, f.BBS.VerifyTotp(r.Actor, r.Text("totp_token"))
		},
		"BBS_ACCEPT_USER_AGREEMENT": func(f *flow.Flows, r *request) (svcmsg.Msg, error) {
			v := r.Int("version")
			if v < 0 || v > 255 {
				r.bad("version")
			}
			if r.err != nil {
				return nil, r.err
			}
			return nil, f.BBS.SetAgreement(r.Actor, int(v))
		},
		// The caller had person.svc unlock the account, by an email.
		"BBS_ACCOUNT_UNLOCKED": func(f *flow.Flows, r *request) (svcmsg.Msg, error) {
			return nil, f.BBS.LogUnlocked(r.Actor)
		},
		// user is the name.
		"BBS_CHECK_NEW_NAME": func(f *flow.Flows, r *request) (svcmsg.Msg, error) {
			return nil, f.BBS.CheckNewName(r.Name)
		},
	})
}
