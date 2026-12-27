// Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
// SPDX-License-Identifier: MIT

package daemon

import (
	"bufio"
	"errors"
	"fmt"
	"log"
	"net"
	"strconv"
	"strings"
	"time"

	"bof/lib/svcmsg"
	"bof/service/person/profile"
	"bof/service/person/store"
	"bof/lib/wire"
)

const (
	// The largest request, e.g. a chunk of lines of person.ctl.
	maxRequest = 2 << 20
	// The largest list of accounts; C clients take replies up to 4 MB.
	maxAccounts = 7 << 19
)

// request is a command as it came. The first field that is not what it
// should be is kept in err.
type request struct {
	svcmsg.Msg
	cmd string
	err error
}

var errBadField = errors.New("bad_request")

func (r *request) bad() {
	if r.err == nil {
		r.err = errBadField
	}
}

// Int is a number; 0 if it is not there.
func (r *request) Int(key string) int64 {
	v, ok := r.Get(key)
	if !ok {
		return 0
	}
	n, err := strconv.ParseInt(string(v), 10, 64)
	if err != nil {
		r.bad()
	}
	return n
}

// U32 is a number of 32 bits; 0 if it is not there.
func (r *request) U32(key string) uint32 {
	n := r.Int(key)
	if n < 0 || n > 1<<32-1 {
		r.bad()
	}
	return uint32(n)
}

// ID is one that must be there and not 0.
func (r *request) ID(key string) uint32 {
	id := r.U32(key)
	if id == 0 {
		r.bad()
	}
	return id
}

// Bool is 1, or 0 or not there.
func (r *request) Bool(key string) bool {
	n := r.Int(key)
	if n != 0 && n != 1 {
		r.bad()
	}
	return n == 1
}

// Raw is the bytes of a field, as a string; "" if it is not there.
func (r *request) Raw(key string) string {
	v, _ := r.Get(key)
	return string(v)
}

// Word is one that must be there, without spaces.
func (r *request) Word(key string) string {
	s := r.Raw(key)
	if s == "" || strings.ContainsAny(s, " \t\r\n") {
		r.bad()
	}
	return s
}

// Into sets v (a struct) from the fields.
func (r *request) Into(v any) {
	if wire.Get(r.Msg, v) != nil {
		r.bad()
	}
}

// about names a request for the logs, without what is private in it.
func (r *request) about() string {
	s := r.cmd
	for _, k := range []string{"id", "name", "new_name"} {
		if v, ok := r.Get(k); ok {
			s += fmt.Sprintf(" %.32q", v)
		}
	}
	return s
}

// A command reads its fields, checks r.err, and gives those of the reply.
type command struct {
	run  func(s *Server, r *request) (svcmsg.Msg, error)
	slow bool // e.g. a scan of all the accounts
}

var commands = map[string]command{}

func register(cmds map[string]command) {
	for k, c := range cmds {
		commands[k] = c
	}
}

func one(key, v string) (m svcmsg.Msg) {
	m.Add(key, v)
	return m
}

func number(key string, v int64) (m svcmsg.Msg) {
	m.AddInt(key, v)
	return m
}

func change(before, after int64) (m svcmsg.Msg) {
	m.AddInt("before", before)
	m.AddInt("after", after)
	return m
}

var (
	errTooManyUsers = errors.New("bbs_too_many_users")
	errNotSame      = errors.New("bbs_account_changed")
	errRegLimit     = errors.New("bbs_registration_limit")
	errUnknown      = errors.New("unknown_command")
)

// What users do wrong every day: not logged. ErrNameAmbiguous is also
// ErrNameTaken, so it comes first.
var usualErrors = []error{errBadField, store.ErrNotFound, store.ErrNameAmbiguous, store.ErrNameTaken, store.ErrInsufficient,
	errIncorrectLogin, errMissingTOTP, errIncorrectTOTP, errSiteBan, errLocked, errTOTPRequired,
	errNotLoggedIn, errInactive, errNo2FA}

var otherErrors = []error{store.ErrDeleted, store.ErrFull, store.ErrBadName,
	errTooManyUsers, errNotSame, errRegLimit, store.ErrEmailTaken, store.ErrEmailBlocked,
	store.ErrBadVerification, errBadRequest, errBusy, store.ErrRegFormNotFound, store.ErrRegFormDecided,
	errUnknown, errBackupExists, errBackup}

// reason names err for the wire, as Lemmy's errors, and tells whether it is
// an usual one.
func reason(err error) (string, bool) {
	var pe *profile.Error
	if errors.As(err, &pe) {
		return pe.Name, false
	}
	for i, list := range [][]error{usualErrors, otherErrors} {
		for _, e := range list {
			if errors.Is(err, e) {
				return e.Error(), i == 0
			}
		}
	}
	return "bbs_person_unavailable", false
}

func (s *Server) handle(conn net.Conn) {
	defer conn.Close()
	conn.SetDeadline(time.Now().Add(ioTimeout))
	head, m, err := svcmsg.Read(bufio.NewReader(conn), maxRequest)
	if err != nil {
		if head != "" {
			conn.Write(svcmsg.Encode("ERR", one("error", errBadField.Error())))
		}
		return
	}
	if head == "WATCH" {
		s.handleWatch(conn)
		return
	}
	start := time.Now()
	r := &request{Msg: m, cmd: head}
	c, ok := commands[head]
	if !ok {
		head = "UNKNOWN"
		c.run = func(*Server, *request) (svcmsg.Msg, error) { return nil, errUnknown }
	}
	if c.slow {
		conn.SetDeadline(time.Now().Add(backupTimeout))
	}
	out, err := c.run(s, r)
	d := time.Since(start)
	s.stats.Observe(head, d, err != nil)
	if err != nil {
		name, usual := reason(err)
		if !usual || s.Verbose {
			log.Printf("[person.svc] %s: %v", r.about(), err)
		}
		conn.Write(svcmsg.Encode("ERR", one("error", name)))
	} else {
		conn.Write(svcmsg.Encode("OK", out))
	}
	if s.Verbose {
		log.Printf("[person.svc] %s (%s)", r.about(), d)
	}
}
