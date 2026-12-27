// Copyright (c) 2026 Hung-Te Lin (piaip) <hungte@gmail.com>
// SPDX-License-Identifier: MIT

package policy

import (
	"os"
	"os/exec"
	"testing"

	s "bof/site/shm"
)

// TestSameAsC compares every case with bof/policy.c (gen/cases.c).
func TestSameAsC(t *testing.T) {
	if _, err := os.Stat("gen/cases"); err != nil {
		t.Skip("gen/cases is not built: use make -C bof/site/read test")
	}
	want, err := exec.Command("./gen/cases").Output()
	if err != nil {
		t.Fatal(err)
	}
	perms := []uint32{s.PERM_BASIC, s.PERM_ACCEPTED, s.PERM_SYSOP, s.PERM_BM, s.PERM_POLICE,
		s.PERM_POLICE_MAN, s.PERM_BOARDS, s.PERM_NOCITIZEN, s.PERM_POST}
	attrs := []uint32{s.BRD_HIDE, s.BRD_POSTMASK, s.BRD_OVER18}
	pick := func(set int, of []uint32) (v uint32) {
		for i, x := range of {
			if set>>i&1 != 0 {
				v |= x
			}
		}
		return v
	}
	n, bad := 0, 0
	for ps := 0; ps < 1<<len(perms); ps++ {
		for as := 0; as < 1<<len(attrs); as++ {
			for _, level := range []uint32{0, s.PERM_BM, s.PERM_POST} {
				for mod := 0; mod < 4; mod++ {
					for bits := 0; bits < 16; bits++ {
						p := Person{Perms: pick(ps, perms), ShowNSFW: bits&4 != 0}
						if bits&8 != 0 {
							p.ID = 7
						}
						b := Board{Attr: pick(as, attrs), Level: level}
						if mod != 0 {
							b.NModerators = 1
							b.Moderators[0] = [4]uint32{0, 7, 8, 0}[mod]
						}
						rule, err := CanRead(&p, &b, func() bool { return bits&2 != 0 })
						got := map[error]byte{nil: 0, ErrNoCommunity: 1, ErrNotAllowed: 2}[err] + 4*byte(rule)
						if MayModerate(&p, &b, func() bool { return bits&1 != 0 }) {
							got += 32
						}
						if n >= len(want) {
							t.Fatalf("only %d cases from C", len(want))
						}
						if got != want[n] {
							if bad++; bad <= 10 {
								t.Errorf("%+v %+v friend=%d groupOp=%d: got %d, C %d", p, b, bits>>1&1, bits&1, got, want[n])
							}
						}
						n++
					}
				}
			}
		}
	}
	if n != len(want) {
		t.Errorf("%d cases, %d from C", n, len(want))
	}
	t.Logf("%d cases, %d differ", n, bad)
}
