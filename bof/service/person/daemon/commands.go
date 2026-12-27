// Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
// SPDX-License-Identifier: MIT

package daemon

import (
	"encoding/json"
	"errors"
	"fmt"
	"log"
	"os"
	"path/filepath"
	"strings"
	"time"

	"bof/lib/svcmsg"
	"bof/service/person/store"
	"bof/lib/wire"
	"bof/service/register/disposable"
)

var (
	errBackupExists = errors.New("backup_exists")
	errBackup       = errors.New("couldnt_backup")
)

// checked runs fn if the fields read were good.
func checked(r *request, fn func() (svcmsg.Msg, error)) (svcmsg.Msg, error) {
	if r.err != nil {
		return nil, r.err
	}
	return fn()
}

// ofID is a command about person "id".
func ofID(fn func(s *Server, id uint32) (svcmsg.Msg, error)) command {
	return command{run: func(s *Server, r *request) (svcmsg.Msg, error) {
		id := r.U32("id")
		if _, ok := r.Get("id"); !ok {
			r.bad()
		}
		return checked(r, func() (svcmsg.Msg, error) { return fn(s, id) })
	}}
}

// idOf is a command that gives the "id" of what key names.
func idOf(key string, word bool, fn func(s *Server, v string) (uint32, error)) command {
	return command{run: func(s *Server, r *request) (svcmsg.Msg, error) {
		v := r.Raw(key)
		if word {
			v = r.Word(key)
		}
		return checked(r, func() (svcmsg.Msg, error) {
			id, err := fn(s, v)
			if err != nil {
				return nil, err
			}
			return number("id", int64(id)), nil
		})
	}}
}

// doc gives v as JSON in the field key.
func doc(key string, v any, err error) (svcmsg.Msg, error) {
	if err != nil {
		return nil, err
	}
	b, err := json.Marshal(v)
	return one(key, string(b)), err
}

func text(v string, err error) (svcmsg.Msg, error) { return one("text", v), err }

func fields(v any, err error) (svcmsg.Msg, error) {
	if err != nil {
		return nil, err
	}
	return wire.Msg(v), nil
}

func init() {
	register(map[string]command{
		"PING": {run: func(*Server, *request) (svcmsg.Msg, error) { return nil, nil }},
		"METRICS": {run: func(s *Server, _ *request) (svcmsg.Msg, error) {
			next, _ := s.store.NextID()
			return text(fmt.Sprintf("up %s\nnext person id %d\nperson SHM %d of %d accounts\n\n%s",
				time.Since(s.started).Round(time.Second), next, s.accts.Count(), s.shmCap.Load(),
				s.store.Metrics()), nil)
		}},
		"STATS": {run: func(s *Server, _ *request) (svcmsg.Msg, error) {
			b, err := json.MarshalIndent(s.stats.Report(false), "", "  ")
			return text(string(b)+"\n", err)
		}},
		"PERSON": ofID(func(s *Server, id uint32) (svcmsg.Msg, error) { return fields(s.store.Get(id)) }),
		"PROFILE": ofID(func(s *Server, id uint32) (svcmsg.Msg, error) {
			p, err := s.Profile(id)
			var m svcmsg.Msg
			m.Add("bbs_realname", p.Realname)
			m.Add("bbs_career", p.Career)
			m.Add("bbs_address", p.Address)
			return m, err
		}),
		"BY_NAME":   idOf("name", true, func(s *Server, v string) (uint32, error) { return s.store.ByName(v) }),
		"ANONYMOUS": idOf("name", false, func(s *Server, v string) (uint32, error) { return s.store.Anonymous(v) }),
		"LEGACY":    idOf("name", true, func(s *Server, v string) (uint32, error) { return s.store.Legacy(v) }),
		"EMAIL_OWNER": idOf("email", false, func(s *Server, v string) (uint32, error) {
			id, found, err := s.store.EmailOwner(v)
			if err == nil && !found {
				err = store.ErrNotFound
			}
			return id, err
		}),
		"WHO_HAD": {run: func(s *Server, r *request) (svcmsg.Msg, error) {
			name, t := r.Word("name"), r.Int("time")
			return checked(r, func() (svcmsg.Msg, error) {
				id, err := s.store.WhoHad(name, t)
				return number("id", int64(id)), err
			})
		}},
		"NAME_HISTORY": {run: func(s *Server, r *request) (svcmsg.Msg, error) {
			name := r.Word("name")
			return checked(r, func() (svcmsg.Msg, error) {
				uses, err := s.store.NameHistory(name)
				return doc("history", uses, err)
			})
		}},
		"NAME_AVAILABLE": {run: func(s *Server, r *request) (svcmsg.Msg, error) {
			name, id := r.Word("name"), r.U32("id")
			return checked(r, func() (svcmsg.Msg, error) { return nil, s.store.NameRefused(name, id) })
		}},

		// Accounts.
		"GET_ACCOUNT": ofID(func(s *Server, id uint32) (svcmsg.Msg, error) { return fields(s.Account(id)) }),
		"LIST_ACCOUNTS": {run: func(s *Server, r *request) (svcmsg.Msg, error) {
			from, n := r.U32("from"), r.ID("limit")
			return checked(r, func() (svcmsg.Msg, error) { return s.ListAccounts(from, int(n)) })
		}},
		"REGISTER": {run: func(s *Server, r *request) (svcmsg.Msg, error) {
			var a store.Account
			r.Word("name")
			r.Into(&a)
			return checked(r, func() (svcmsg.Msg, error) {
				id, err := s.Register(&a, r.Raw("ip"))
				return number("id", int64(id)), err
			})
		}},
		"RESTORE": {run: func(s *Server, r *request) (svcmsg.Msg, error) {
			var a store.Account
			id := r.ID("id")
			r.Into(&a)
			return checked(r, func() (svcmsg.Msg, error) { return nil, s.Restore(id, &a) })
		}},
		"SET_PASSWORD": {run: func(s *Server, r *request) (svcmsg.Msg, error) {
			id, name := r.ID("id"), r.Word("name")
			return checked(r, func() (svcmsg.Msg, error) {
				return nil, s.SetPassword(id, name, r.Raw("bbs_fhash"), r.Raw("bbs_bhash"))
			})
		}},
		"PURGE": {run: func(s *Server, r *request) (svcmsg.Msg, error) {
			id, name := r.ID("id"), r.Word("name")
			var d *store.Deletion
			if r.Raw("kind") != "" {
				d = &store.Deletion{}
				r.Into(d)
			}
			return checked(r, func() (svcmsg.Msg, error) {
				archive, err := s.Purge(id, name, d)
				return one("archive", string(archive)), err
			})
		}},
		"RENAME": {run: func(s *Server, r *request) (svcmsg.Msg, error) {
			id, from, to := r.ID("id"), r.Word("name"), r.Word("new_name")
			o := store.RenameOptions{Lookalike: r.Bool("lookalike"), Release: r.Bool("release")}
			return checked(r, func() (svcmsg.Msg, error) {
				_, err := s.Rename(id, from, to, o)
				return nil, err
			})
		}},
		"INACTIVE": ofID(func(s *Server, id uint32) (svcmsg.Msg, error) {
			in, err := s.Inactive(id)
			return number("inactive", int64(b2i(in))), err
		}),
		"UNLOCK": {run: func(s *Server, r *request) (svcmsg.Msg, error) {
			id := r.ID("id")
			return checked(r, func() (svcmsg.Msg, error) { return nil, s.Unlock(id, r.Raw("by")) })
		}},
		"REG_HISTORY": ofID(func(s *Server, id uint32) (svcmsg.Msg, error) { return fields(s.RegHistory(id)) }),

		// Emails, and other verifications.
		"EMAIL_AVAILABLE": {run: func(s *Server, r *request) (svcmsg.Msg, error) {
			id := r.U32("id")
			return checked(r, func() (svcmsg.Msg, error) {
				return nil, s.store.EmailAvailable(r.Raw("email"), id)
			})
		}},
		"EMAIL_USERS": {run: func(s *Server, r *request) (svcmsg.Msg, error) { return s.EmailUsers(r.Raw("email")) }},
		"EMAILS": ofID(func(s *Server, id uint32) (svcmsg.Msg, error) {
			emails, err := s.store.Emails(id)
			var m svcmsg.Msg
			for _, e := range emails {
				m.Add("email", e)
			}
			return m, err
		}),
		"EMAIL_TIMES":  ofID(func(s *Server, id uint32) (svcmsg.Msg, error) { return list(s.store.EmailsWithTime(id)) }),
		"EMAIL_EVENTS": ofID(func(s *Server, id uint32) (svcmsg.Msg, error) { return list(s.store.EmailEvents(id)) }),
		"VERIFY_SET": {run: func(s *Server, r *request) (svcmsg.Msg, error) {
			id, method, t := r.U32("id"), r.U32("method"), r.Int("time")
			return checked(r, func() (svcmsg.Msg, error) {
				return nil, s.store.SetVerification(id, method, r.Raw("key"), t)
			})
		}},
		"VERIFICATIONS": ofID(func(s *Server, id uint32) (svcmsg.Msg, error) {
			return list(s.store.Verifications(id))
		}),
		"VERIFIED_BY": {run: func(s *Server, r *request) (svcmsg.Msg, error) {
			method := r.U32("method")
			return checked(r, func() (svcmsg.Msg, error) {
				return list(s.store.VerifiedBy(method, r.Raw("key")))
			})
		}},

		"BLOCKS": ofID(func(s *Server, id uint32) (m svcmsg.Msg, err error) {
			ps, err := s.store.Blocks(id)
			for _, p := range ps {
				wire.Add(&m, p)
			}
			return m, err
		}),
		// The reply is the person of "target_id".
		"BLOCK": {run: func(s *Server, r *request) (svcmsg.Msg, error) {
			id, target, block := r.U32("id"), r.U32("target_id"), r.Bool("block")
			return checked(r, func() (svcmsg.Msg, error) { return fields(s.store.SetBlock(id, target, block)) })
		}},

		// For person.ctl; "text" is lines.
		"BLOCK_EMAILS": {slow: true, run: func(s *Server, r *request) (svcmsg.Msg, error) {
			n, err := s.store.BlockEmails(strings.Fields(r.Raw("text")))
			if err == nil {
				log.Printf("[person.svc] BLOCK_EMAILS: %d new", n)
			}
			return number("count", int64(n)), err
		}},
		"IMPORT_REGMAILD": {slow: true, run: func(s *Server, r *request) (svcmsg.Msg, error) {
			return text(s.ImportRegmaild([]byte(r.Raw("text"))))
		}},
		"NO_EMAIL": {slow: true, run: func(s *Server, _ *request) (svcmsg.Msg, error) {
			out, err := s.NoEmail()
			return text(string(out), err)
		}},
		// "path" is the list of domains, too large for a message.
		"CLEAR_EMAILS": {slow: true, run: func(s *Server, r *request) (svcmsg.Msg, error) {
			dry := r.Bool("dry")
			f, err := os.Open(r.Raw("path"))
			if err != nil {
				r.bad()
			} else {
				defer f.Close()
			}
			return checked(r, func() (svcmsg.Msg, error) {
				out, err := s.ClearEmails(disposable.Parse(f), dry)
				return text(string(out), err)
			})
		}},
		"RESTORE_EMAILS": {slow: true, run: func(s *Server, r *request) (svcmsg.Msg, error) {
			dry := r.Bool("dry")
			return checked(r, func() (svcmsg.Msg, error) { return text(s.RestoreEmails([]byte(r.Raw("text")), dry)) })
		}},
		"BACKUP": {slow: true, run: func(s *Server, r *request) (svcmsg.Msg, error) {
			name := r.Raw("name")
			if name == "" {
				name = time.Now().Format("20060102-150405")
			}
			if strings.ContainsAny(name, "/\\ \t\r\n") || name == "." || name == ".." {
				return nil, errBadField
			}
			dest := filepath.Join(s.store.BackupDir(), name)
			if _, err := os.Stat(dest); err == nil {
				return nil, errBackupExists
			}
			if err := s.store.Checkpoint(dest); err != nil {
				return nil, fmt.Errorf("%w: %s: %v", errBackup, dest, err)
			}
			log.Printf("[person.svc] backup in %s", dest)
			return one("path", dest), nil
		}},
	})
}

func list[T any](vs []T, err error) (m svcmsg.Msg, _ error) {
	for _, v := range vs {
		wire.Add(&m, v)
	}
	return m, err
}
