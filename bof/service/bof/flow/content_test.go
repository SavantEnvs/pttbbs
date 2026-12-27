// Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
// SPDX-License-Identifier: MIT

package flow

import (
	"errors"
	"testing"
)

type contBBS struct {
	*bbs
	idErr error
	calls int
}

func (b *contBBS) CreatePost(Actor, NewPost) (string, error) { return "M.1.A.000", nil }
func (b *contBBS) PostID(string, string) (int32, error)      { return 9, b.idErr }
func (b *contBBS) LikePost(Actor, int32, int) error          { b.calls++; return nil }
func (b *contBBS) CreateComment(Actor, int32, string, int) (int, error) {
	b.calls++
	return 3, nil
}

func TestContent(t *testing.T) {
	b := &contBBS{bbs: &bbs{}}
	f, a := &Flows{BBS: b}, Actor{Name: "a"}
	if id, file, err := f.CreatePost(a, NewPost{Board: "Test"}); id != 9 || file == "" || err != nil {
		t.Error(id, file, err)
	}
	// It is posted, whatever is known of it.
	b.idErr = errors.New("unknown")
	if id, file, err := f.CreatePost(a, NewPost{Board: "Test"}); id != 0 && id != 9 || file == "" || err != nil {
		t.Error(id, file, err)
	}
	for _, score := range []int{-2, 2} {
		if f.LikePost(a, 1, score) == nil {
			t.Errorf("score %d was taken", score)
		}
		if _, err := f.CreateComment(a, 1, "x", score); err == nil {
			t.Errorf("vote %d was taken", score)
		}
	}
	if _, err := f.CreateComment(a, 1, "", 0); err == nil || b.calls != 0 {
		t.Error(err, b.calls)
	}
	if n, err := f.CreateComment(a, 1, "x", 1); n != 3 || err != nil {
		t.Error(n, err)
	}
}
