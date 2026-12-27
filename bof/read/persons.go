// Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
// SPDX-License-Identifier: MIT

package read

import (
	"bytes"
	"encoding/binary"
	"fmt"
	"strings"

	"bof/lib/big5uao"
	"bof/policy"
	"bof/shm"
)

const (
	errNoPerson = policy.Error("couldnt_find_person")
	errNoPost   = policy.Error("couldnt_find_post")
	errInvalid  = policy.Error("invalid_body_field")
)

// Person is an account.
type Person struct {
	ID           uint32
	Name         string
	DisplayName  string
	Published    int64
	Perms        uint32
	ShowNSFW     bool
	NumLoginDays int
	NumPosts     int
	Badpost      int
	Email        string
	Agreement    int  // the version of the user agreement last agreed to
	TOTPEnabled  bool // 2FA is on
}

func (p *Person) Admin() bool { return p.Perms&shm.PERM_SYSOP != 0 }

func (p *Person) policy() policy.Person {
	return policy.Person{ID: p.ID, Perms: p.Perms, ShowNSFW: p.ShowNSFW}
}

// validUserID is is_validuserid() of the BBS.
func validUserID(s string) bool {
	if len(s) < 2 || len(s) > shm.MaxUserID {
		return false
	}
	for i := 0; i < len(s); i++ {
		c := s[i] | 0x20
		if !(c >= 'a' && c <= 'z' || i > 0 && s[i] >= '0' && s[i] <= '9') {
			return false
		}
	}
	return true
}

// Person asks person.svc for the account named name: the SHM has not all of
// it.
func (s *Reader) Person(name string) (Person, error) {
	if !validUserID(name) {
		return Person{}, errInvalid
	}
	e, ok := s.persons.ByName(name)
	if !ok {
		return Person{}, errNoPerson
	}
	rec, err := s.person.Call(fmt.Sprintf("GET_ACCOUNT %d", e.ID), nil)
	if err != nil || len(rec) != shm.UserecSize {
		return Person{}, errNoPerson
	}
	u32 := func(off int) uint32 { return binary.LittleEndian.Uint32(rec[off:]) }
	text := func(off, n int) []byte {
		b, _, _ := bytes.Cut(rec[off:off+n], []byte{0})
		return b
	}
	return Person{
		ID:           e.ID,
		Name:         e.Name,
		DisplayName:  big5uao.Decode(text(shm.UserecNickname, shm.UserecNicknameLen)),
		Published:    int64(u32(shm.UserecFirstlogin)),
		Perms:        u32(shm.UserecUserlevel),
		ShowNSFW:     rec[shm.UserecOver18] != 0,
		NumLoginDays: int(u32(shm.UserecNumlogindays)),
		NumPosts:     int(u32(shm.UserecNumposts)),
		Badpost:      int(rec[shm.UserecBadpost]),
		Email:        string(text(shm.UserecEmail, shm.UserecEmailLen)),
		Agreement:    int(rec[shm.UserecAgreement]),
		TOTPEnabled:  rec[shm.Userec2FA] != 0,
	}, nil
}

// PersonName is the userid of the account of a person ID.
func (s *Reader) PersonName(id uint64) (string, error) {
	if id == 0 || id > 1<<31-1 {
		return "", errNoPerson
	}
	if e, ok := s.persons.ByID(uint32(id)); ok && e.Name != "" {
		return e.Name, nil
	}
	return "", errNoPerson
}

// Complete gives up to limit userids that start with prefix, in any case.
func (s *Reader) Complete(prefix string, limit int) []string {
	out := []string{}
	if prefix == "" || limit <= 0 {
		return out
	}
	s.persons.Each(func(p shm.Person) bool {
		if len(p.Name) >= len(prefix) && strings.EqualFold(p.Name[:len(prefix)], prefix) {
			out = append(out, p.Name)
		}
		return len(out) < limit
	})
	return out
}
