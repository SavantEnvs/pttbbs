// Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
// SPDX-License-Identifier: MIT

package read

import "testing"

func TestParseListed(t *testing.T) {
	for in, want := range map[string]ListedUser{
		"abc":                       {"abc", ""},
		"  abc note here\r":         {"abc", "note here"},
		"abc#1700000000":            {"abc", ""},
		"abc#1700000000 \xa4\xa4":   {"abc", "中"},
		"abc#":                      {},
		"abc#12x":                   {},
		"":                          {},
		"   ":                       {},
		"averyveryverylonguserid x": {},
	} {
		got, ok := parseListed([]byte(in))
		if got != want || ok != (want.UserID != "") {
			t.Errorf("parseListed(%q) = %+v, %v; want %+v", in, got, ok, want)
		}
	}
}

func TestValidUserID(t *testing.T) {
	for in, want := range map[string]bool{
		"ab": true, "SYSOP": true, "a1": true,
		"": false, "a": false, "1a": false, "a/b": false, "..": false, "a_b": false,
		"abcdefghijkl": true, "abcdefghijklm": false,
	} {
		if validUserID(in) != want {
			t.Errorf("validUserID(%q) = %v", in, !want)
		}
	}
}
