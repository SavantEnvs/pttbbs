// Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
// SPDX-License-Identifier: MIT

package daemon

import (
	"encoding/json"
	"fmt"
	"log"
	"os"
	"path/filepath"
	"sort"
	"strconv"
	"strings"
	"time"

	"bof/lib/big5uao"
	"bof/service/person/profile"
	"bof/service/person/store"
)

const (
	permPost         uint32 = 0o00000000010
	permBM           uint32 = 0o00000002000
	permNeedApproval uint32 = 0o00002000000
)

// RegFormView is a registration form enriched with account metadata.
type RegFormView struct {
	store.RegForm
	Username      string `json:"username,omitempty"`
	AdminName     string `json:"admin_name,omitempty"`
	NeedApproval  bool   `json:"bbs_need_approval,omitempty"`
	IsBM          bool   `json:"bbs_is_bm,omitempty"`
	Nickname      string `json:"bbs_nickname,omitempty"`
	FirstLoginAt  int64  `json:"bbs_firstlogin_at,omitempty"`
	LastLoginAt   int64  `json:"bbs_lastlogin_at,omitempty"`
	NumLoginDays  int64  `json:"bbs_numlogindays,omitempty"`
	NumPosts      int64  `json:"bbs_numposts,omitempty"`
	Over18        bool   `json:"bbs_over_18,omitempty"`
	Justify       string `json:"bbs_justify,omitempty"`
	EmailVerified bool   `json:"bbs_email_verified,omitempty"`
}

// RegFormListResponse is returned by REGFORM_LIST.
type RegFormListResponse struct {
	Applications []RegFormView `json:"applications"`
	NextPage     string        `json:"next_page,omitempty"`
}

func truncateBig5(s string, maxBytes int) store.Text {
	out := make([]byte, 0, maxBytes)
	for _, r := range strings.TrimSpace(s) {
		b, _ := big5uao.EncodeLossy(string(r))
		if len(out)+len(b) > maxBytes {
			break
		}
		out = append(out, b...)
	}
	return store.Text(out)
}

func (s *Server) regFormView(rf *store.RegForm) RegFormView {
	v := RegFormView{RegForm: *rf}
	if p, err := s.store.Get(rf.PersonID); err == nil {
		v.Username = p.Name
	}
	if f, err := s.accountRec(rf.PersonID); err == nil {
		v.NeedApproval = (f.Userlevel & permNeedApproval) != 0
		v.IsBM = (f.Userlevel & permBM) != 0
		v.Nickname = big5uao.DecodeSGR66(f.Settings.DisplayName)
		v.FirstLoginAt = int64(f.Firstlogin)
		v.Over18 = f.Settings.ShowNSFW != 0
		v.Justify = big5uao.DecodeSGR66(f.Registration.Justify)
		if c, err := s.store.Counters(rf.PersonID, &f.Counters); err == nil {
			v.LastLoginAt = c.LastLogin
			v.NumLoginDays = c.NumLoginDays
			v.NumPosts = c.NumPosts
		}
		if e := string(f.Registration.Email); store.NormalizeEmail(e) != "" {
			// Of a decided form, the one it had then.
			if v.Email == "" || rf.Status == store.RegFormPending {
				v.Email = e
			}
			if users, err := s.store.EmailUsers(e); err == nil {
				for _, u := range users {
					if u.ID == rf.PersonID {
						v.EmailVerified = true
						break
					}
				}
			}
		}
	}
	if rf.AdminID != 0 {
		if p, err := s.store.Get(rf.AdminID); err == nil {
			v.AdminName = p.Name
		}
	}
	return v
}

// readEtc is the text of a file in etc/; "": none.
func (s *Server) readEtc(name string) string {
	raw, err := os.ReadFile(filepath.Join(s.BBSHome, "etc", name))
	if s.BBSHome == "" || err != nil {
		return ""
	}
	return big5uao.DecodeSGR66(raw)
}

// Profile is what account id has told of itself, for the next form.
func (s *Server) Profile(id uint32) (profile.Profile, error) {
	f, err := s.accountRec(id)
	if err != nil {
		return profile.Profile{}, err
	}
	r := &f.Registration
	return profile.Profile{Realname: big5uao.DecodeSGR66(r.Realname),
		Career: big5uao.DecodeSGR66(r.Career), Address: big5uao.DecodeSGR66(r.Address)}, nil
}

// SubmitRegForm validates and queues a registration form for account id.
func (s *Server) SubmitRegForm(id uint32, in store.RegForm) (*RegFormView, error) {
	f, err := s.accountRec(id)
	if err != nil {
		return nil, err
	}
	if f.Userlevel&store.PermAccepted != 0 {
		return nil, store.ErrRegFormDecided
	}
	in.IsLivingInTW = nil // no longer asked: the address is in Taiwan
	p := profile.Profile{Realname: in.Realname, Career: in.Career, Address: in.Address}
	if err := p.Check(profile.Form, s.readEtc); err != nil {
		return nil, err
	}
	if in.Lasthost == "" {
		in.Lasthost = f.LastHost
	}
	rf, err := s.store.SubmitRegForm(id, in)
	if err != nil {
		return nil, err
	}
	realname := truncateBig5(rf.Realname, profile.Account[profile.Realname])
	career := truncateBig5(rf.Career, profile.Account[profile.Career])
	address := truncateBig5(rf.Address, profile.Account[profile.Address])
	justify := store.Text("<Manual>")
	if _, _, err := s.ChangeRegistration(id, &store.RegistrationChange{
		Realname: &realname,
		Career:   &career,
		Address:  &address,
		Justify:  &justify,
	}, "regform submitted"); err != nil {
		log.Printf("[person.svc] REGFORM_SUBMIT #%d: ChangeRegistration failed: %v", id, err)
	}
	v := s.regFormView(rf)
	log.Printf("[person.svc] REGFORM_SUBMIT %s #%d: app #%d", f.UserID, id, rf.ID)
	return &v, nil
}

// GetRegForm returns the latest registration form of account id.
func (s *Server) GetRegForm(id uint32) (*RegFormView, error) {
	rf, err := s.store.GetRegForm(id)
	if err != nil {
		return nil, err
	}
	v := s.regFormView(rf)
	return &v, nil
}

// ListRegForms returns registration forms ordered oldest-first for pending items.
func (s *Server) ListRegForms(unreadOnly bool, limit int, cursor string) (*RegFormListResponse, error) {
	forms, next, err := s.store.ListRegForms(unreadOnly, limit, cursor)
	if err != nil {
		return nil, err
	}
	apps := make([]RegFormView, 0, len(forms))
	for i := range forms {
		apps = append(apps, s.regFormView(&forms[i]))
	}
	return &RegFormListResponse{Applications: apps, NextPage: next}, nil
}

// ApproveRegForm approves or denies appID on behalf of adminID.
func (s *Server) ApproveRegForm(appID, adminID uint32, approve bool, denyReason string) (*RegFormView, error) {
	if !approve && strings.TrimSpace(denyReason) == "" {
		return nil, fmt.Errorf("%w: deny_reason is required", errBadRequest)
	}
	email := ""
	if pid, err := s.store.RegFormPersonID(appID); err == nil {
		if f, err := s.accountRec(pid); err == nil {
			email = string(f.Registration.Email)
		}
	}
	rf, err := s.store.DecideRegForm(appID, adminID, approve, denyReason, email)
	if err != nil {
		return nil, err
	}
	adminName := strconv.FormatUint(uint64(adminID), 10)
	if p, err := s.store.Get(adminID); err == nil && p.Name != "" {
		adminName = p.Name
	}
	if approve {
		realname := truncateBig5(rf.Realname, profile.Account[profile.Realname])
		career := truncateBig5(rf.Career, profile.Account[profile.Career])
		address := truncateBig5(rf.Address, profile.Account[profile.Address])
		justify := store.Text(fmt.Sprintf("[%s] %s", adminName, time.Now().Format("01/02/2006 15:04:05 Mon")))
		c := &store.RegistrationChange{
			Realname: &realname,
			Career:   &career,
			Address:  &address,
			Justify:  &justify,
			Set:      store.PermAccepted | permPost,
		}
		if _, _, err := s.ChangeRegistration(rf.PersonID, c, "regform approved by "+adminName); err != nil {
			log.Printf("[person.svc] REGFORM_APPROVE #%d: ChangeRegistration failed: %v", appID, err)
			return nil, err
		}
	}
	v := s.regFormView(rf)
	action := "denied"
	if approve {
		action = "approved"
	}
	log.Printf("[person.svc] REGFORM_APPROVE app #%d (%s #%d): %s by %s", appID, v.Username, rf.PersonID, action, adminName)
	return &v, nil
}

// ImportRegFormEventInput is an entry of register.log.
type ImportRegFormEventInput struct {
	Username  string `json:"username"`
	AdminName string `json:"admin_name,omitempty"`
	store.RegFormEvent
}

// ImportRegFormEvents keeps entries of register.log, and counts what came of
// them (store.RegFormEvent*). It may be run again.
func (s *Server) ImportRegFormEvents(entries []ImportRegFormEventInput) (map[string]int, error) {
	n := map[string]int{}
	for _, in := range entries {
		id, err := s.store.ByName(in.Username)
		if err != nil {
			return n, err
		}
		f, err := s.accountRec(id)
		if err != nil { // no such account now
			n[store.RegFormEventSkipped]++
			continue
		}
		e := in.RegFormEvent
		if in.AdminName != "" {
			e.AdminID, _ = s.store.ByName(in.AdminName)
		}
		how, err := s.store.ImportRegFormEvent(id, e, int64(f.Firstlogin))
		if err != nil {
			return n, err
		}
		n[how]++
	}
	return n, nil
}

func (s *Server) handleRegForm(cmd string, f []string, r interface{ Read([]byte) (int, error) }, fail func(string, error), replyFn func([]byte), errFn func(string)) bool {
	switch cmd {
	case "REGFORM_SUBMIT":
		if len(f) != 3 {
			errFn("bad_request")
			return true
		}
		id, ok := parseU32(f[1])
		n, err := strconv.Atoi(f[2])
		if !ok || err != nil || n < 0 || n > maxPayload {
			errFn("bad_request")
			return true
		}
		buf := make([]byte, n)
		if _, err := readFull(r, buf); err != nil {
			errFn("bad_request")
			return true
		}
		var in store.RegForm
		if err := json.Unmarshal(buf, &in); err != nil {
			errFn("bad_request")
			return true
		}
		out, err := s.SubmitRegForm(id, in)
		if err != nil {
			fail(cmd, err)
			return true
		}
		b, _ := json.Marshal(out)
		replyFn(b)
		return true
	case "REGFORM_GET":
		if len(f) != 2 {
			errFn("bad_request")
			return true
		}
		id, ok := parseU32(f[1])
		if !ok {
			errFn("bad_request")
			return true
		}
		out, err := s.GetRegForm(id)
		if err != nil {
			fail(cmd, err)
			return true
		}
		b, _ := json.Marshal(out)
		replyFn(b)
		return true
	case "REGFORM_HISTORY":
		if len(f) != 2 {
			errFn("bad_request")
			return true
		}
		id, ok := parseU32(f[1])
		if !ok {
			errFn("bad_request")
			return true
		}
		hist, err := s.store.RegFormHistory(id)
		if err != nil {
			fail(cmd, err)
			return true
		}
		b, _ := json.Marshal(hist)
		replyFn(b)
		return true
	case "REGFORM_HISTORY_ALL":
		limit := 200
		if len(f) == 2 {
			n, err := strconv.Atoi(f[1])
			if err != nil || n < 0 {
				errFn("bad_request")
				return true
			}
			limit = n
		} else if len(f) > 2 {
			errFn("bad_request")
			return true
		}
		type histItem struct {
			store.RegFormEvent
			PersonID  uint32 `json:"person_id"`
			Username  string `json:"username,omitempty"`
			AdminName string `json:"admin_name,omitempty"`
		}
		names := map[uint32]string{}
		resolve := func(id uint32) string {
			if id == 0 {
				return ""
			}
			if n, ok := names[id]; ok {
				return n
			}
			if p, err := s.store.Get(id); err == nil {
				names[id] = p.Name
				return p.Name
			}
			names[id] = ""
			return ""
		}
		var items []histItem
		err := s.store.ScanRegFormHistory(func(pid uint32, e store.RegFormEvent) bool {
			items = append(items, histItem{
				RegFormEvent: e,
				PersonID:     pid,
				Username:     resolve(pid),
				AdminName:    resolve(e.AdminID),
			})
			return true
		})
		if err != nil {
			fail(cmd, err)
			return true
		}
		sort.Slice(items, func(i, j int) bool {
			if items[i].Time != items[j].Time {
				return items[i].Time > items[j].Time
			}
			if items[i].PersonID != items[j].PersonID {
				return items[i].PersonID > items[j].PersonID
			}
			return items[i].AppID > items[j].AppID
		})
		if limit > 0 && len(items) > limit {
			items = items[:limit]
		}
		b, _ := json.Marshal(items)
		replyFn(b)
		return true
	case "IMPORT_REGFORM_EVENTS":
		if len(f) != 2 {
			errFn("bad_request")
			return true
		}
		n, err := strconv.Atoi(f[1])
		if err != nil || n < 0 || n > maxPayload {
			errFn("bad_request")
			return true
		}
		buf := make([]byte, n)
		if _, err := readFull(r, buf); err != nil {
			errFn("bad_request")
			return true
		}
		var entries []ImportRegFormEventInput
		if err := json.Unmarshal(buf, &entries); err != nil {
			errFn("bad_request")
			return true
		}
		n2, err := s.ImportRegFormEvents(entries)
		if err != nil {
			fail(cmd, err)
			return true
		}
		b, _ := json.Marshal(n2)
		replyFn(b)
		return true
	case "REGFORM_DELETE":
		if len(f) != 3 {
			errFn("bad_request")
			return true
		}
		id, ok1 := parseU32(f[1])
		adminID, ok2 := parseU32(f[2])
		if !ok1 || !ok2 {
			errFn("bad_request")
			return true
		}
		if err := s.store.DropRegForm(id, adminID); err != nil {
			fail(cmd, err)
			return true
		}
		replyFn(nil)
		return true
	case "REGFORM_COUNT":
		n, err := s.store.CountPendingRegForms()
		if err != nil {
			fail(cmd, err)
			return true
		}
		replyFn([]byte(strconv.Itoa(n)))
		return true
	case "REGFORM_LIST":
		if len(f) < 3 || len(f) > 4 {
			errFn("bad_request")
			return true
		}
		unread := f[1] == "1"
		limit, err := strconv.Atoi(f[2])
		if err != nil {
			errFn("bad_request")
			return true
		}
		cursor := ""
		if len(f) == 4 {
			cursor = f[3]
		}
		out, err := s.ListRegForms(unread, limit, cursor)
		if err != nil {
			fail(cmd, err)
			return true
		}
		b, _ := json.Marshal(out)
		replyFn(b)
		return true
	case "REGFORM_APPROVE":
		if len(f) != 5 {
			errFn("bad_request")
			return true
		}
		appID, ok1 := parseU32(f[1])
		adminID, ok2 := parseU32(f[2])
		approve := f[3] == "1"
		n, err := strconv.Atoi(f[4])
		if !ok1 || !ok2 || err != nil || n < 0 || n > maxPayload {
			errFn("bad_request")
			return true
		}
		buf := make([]byte, n)
		if _, err := readFull(r, buf); err != nil {
			errFn("bad_request")
			return true
		}
		out, err := s.ApproveRegForm(appID, adminID, approve, string(buf))
		if err != nil {
			fail(cmd, err)
			return true
		}
		b, _ := json.Marshal(out)
		replyFn(b)
		return true
	}
	return false
}

func readFull(r interface{ Read([]byte) (int, error) }, buf []byte) (int, error) {
	total := 0
	for total < len(buf) {
		n, err := r.Read(buf[total:])
		total += n
		if err != nil {
			return total, err
		}
	}
	return total, nil
}
