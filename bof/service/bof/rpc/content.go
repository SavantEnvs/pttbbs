// Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
// SPDX-License-Identifier: MIT

package rpc

import (
	"bof/lib/svcmsg"
	"bof/service/bof/flow"
)

func init() {
	// The floor of a comment: it is named by its post and that.
	floor := func(r *request) int { return int(r.ID("bbs_floor", 17)) }
	register(map[string]command{
		"CREATE_POST": func(f *flow.Flows, r *request) (m svcmsg.Msg, err error) {
			n := flow.NewPost{Board: r.Text("community_name"), Title: r.Text("name"), Body: r.Text("body"),
				Markdown: r.Bool("markdown")}
			if r.err != nil {
				return nil, r.err
			}
			id, file, err := f.CreatePost(r.Actor, n)
			if err != nil {
				return nil, err
			}
			m.AddInt("post_id", int64(id))
			m.Add("bbs_post_file", file)
			return m, nil
		},
		// By its author. Those not there stay as they are.
		"BBS_EDIT_OWN_POST": func(f *flow.Flows, r *request) (svcmsg.Msg, error) {
			id := int32(r.ID("post_id", 32))
			if r.err != nil {
				return nil, r.err
			}
			opt := func(key string) *string {
				v, ok := r.Get(key)
				if !ok {
					return nil
				}
				s := string(v)
				return &s
			}
			return nil, f.BBS.EditPost(r.Actor, id, opt("name"), opt("body"))
		},
		"CREATE_POST_LIKE": func(f *flow.Flows, r *request) (svcmsg.Msg, error) {
			id, score := int32(r.ID("post_id", 32)), int(r.Int("score"))
			if r.err != nil {
				return nil, r.err
			}
			return nil, f.LikePost(r.Actor, id, score)
		},
		// Whether user may comment on a post, and so vote for its comments.
		"BBS_CHECK_COMMENT": func(f *flow.Flows, r *request) (svcmsg.Msg, error) {
			id := int32(r.ID("post_id", 32))
			if r.err != nil {
				return nil, r.err
			}
			return nil, f.BBS.CheckComment(r.Actor, id)
		},
		"CREATE_COMMENT": func(f *flow.Flows, r *request) (m svcmsg.Msg, err error) {
			id, vote := int32(r.ID("post_id", 32)), int(r.Int("bbs_vote"))
			if r.err != nil {
				return nil, r.err
			}
			n, err := f.CreateComment(r.Actor, id, r.Text("content"), vote)
			if err != nil {
				return nil, err
			}
			m.AddInt("bbs_floor", int64(n))
			return m, nil
		},
		"EDIT_COMMENT": func(f *flow.Flows, r *request) (svcmsg.Msg, error) {
			id, n := int32(r.ID("post_id", 32)), floor(r)
			if r.err != nil {
				return nil, r.err
			}
			return nil, f.BBS.EditComment(r.Actor, id, n, r.Text("content"))
		},
		"DELETE_COMMENT": func(f *flow.Flows, r *request) (svcmsg.Msg, error) {
			id, n := int32(r.ID("post_id", 32)), floor(r)
			if r.err != nil {
				return nil, r.err
			}
			return nil, f.BBS.DeleteComment(r.Actor, id, n)
		},
		// person_name and content are of the comment, for the modlog.
		"REMOVE_COMMENT": func(f *flow.Flows, r *request) (svcmsg.Msg, error) {
			id, n := int32(r.ID("post_id", 32)), floor(r)
			c := flow.CommentRemoval{Vote: int(r.Int("bbs_vote")), Author: r.Text("person_name"),
				Content: r.Text("content"), Reason: r.Text("reason"), Removed: r.Bool("removed")}
			if r.err != nil {
				return nil, r.err
			}
			return nil, f.BBS.RemoveComment(r.Actor, id, n, c)
		},
	})
}
