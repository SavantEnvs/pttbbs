// Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
// SPDX-License-Identifier: MIT

package flow

import (
	"errors"
	"log"

	"bof/service/person/profile"
)

// NewAccount is an account to make. The caller had the person agree to the
// terms, and verify Email ("": none).
type NewAccount struct {
	FHash, BHash string // of the password, as userec_t has them
	DisplayName  string
	Profile      profile.Profile
	Email        string
	Over18       bool
	UFlag        uint32 // besides those every new account has
}

type accountBBS interface {
	// CreateAccount also accepts it if Email may do so: approved is 1, 0, or
	// -1 if it should be but could not.
	CreateAccount(a Actor, n NewAccount) (id int, approved int, err error)
	SaveProfile(id int, displayName string, p profile.Profile) error
}

// CheckProfile tells what is wrong with a field of a new account.
func (f *Flows) CheckProfile(field profile.Field, value string) error {
	return profileError(profile.Check(field, value, profile.Account, f.BBS.ReadRegFile))
}

// CreateAccount makes the account a.Name for who is at a.From.
func (f *Flows) CreateAccount(a Actor, n NewAccount) (id, approved int, err error) {
	if n.FHash == "" && n.BHash == "" {
		return 0, 0, ErrInvalid
	}
	if err := n.Profile.Check(profile.Account, f.BBS.ReadRegFile); err != nil {
		return 0, 0, profileError(err)
	}
	if id, approved, err = f.BBS.CreateAccount(a, n); err != nil {
		return 0, 0, err
	}
	// The account is there without it; a form will have it again.
	if err := f.BBS.SaveProfile(id, n.DisplayName, n.Profile); err != nil {
		log.Printf("[bof.svc] profile of the new account %s: %v", a.Name, err)
	}
	return id, approved, nil
}

func profileError(err error) error {
	var e *profile.Error
	if errors.As(err, &e) {
		return &Error{e.Name, e.Message}
	}
	return err
}
