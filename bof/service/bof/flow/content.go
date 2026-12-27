// Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
// SPDX-License-Identifier: MIT

package flow

import "log"

// NewPost is a post to make. Markdown: what Body is, or else BBS text.
type NewPost struct {
	Board, Title, Body string
	Markdown           bool
}

// CommentRemoval removes a comment that says Content, or puts it back.
type CommentRemoval struct {
	Vote                    int
	Author, Content, Reason string
	Removed                 bool
}

// contentBBS has the rules of who may do these: they are one step each, and
// the same that BoF has for mbbsd.
type contentBBS interface {
	CreatePost(a Actor, n NewPost) (file string, err error)
	// EditPost is for the author; nil keeps the title or the body.
	EditPost(a Actor, id int32, title, body *string) error
	LikePost(a Actor, id int32, score int) error
	CheckComment(a Actor, id int32) error
	CreateComment(a Actor, id int32, text string, vote int) (floor int, err error)
	EditComment(a Actor, id int32, floor int, content string) error
	DeleteComment(a Actor, id int32, floor int) error
	RemoveComment(a Actor, id int32, floor int, r CommentRemoval) error
}

// CreatePost gives the file of the post, and its ID (0 if nest.svc does not
// tell).
func (f *Flows) CreatePost(a Actor, n NewPost) (id int32, file string, err error) {
	if file, err = f.BBS.CreatePost(a, n); err != nil {
		return 0, "", err
	}
	if id, err = f.BBS.PostID(n.Board, file); err != nil {
		log.Printf("[bof.svc] ID of the new post %s/%s: %v", n.Board, file, err)
		return 0, file, nil
	}
	return id, file, nil
}

func (f *Flows) LikePost(a Actor, id int32, score int) error {
	if score < -1 || score > 1 {
		return &Error{ErrInvalid.Name, "score"}
	}
	return f.BBS.LikePost(a, id, score)
}

func (f *Flows) CreateComment(a Actor, id int32, text string, vote int) (int, error) {
	if text == "" {
		return 0, &Error{ErrInvalid.Name, "content"}
	}
	if vote < -1 || vote > 1 {
		return 0, &Error{ErrInvalid.Name, "bbs_vote"}
	}
	return f.BBS.CreateComment(a, id, text, vote)
}
