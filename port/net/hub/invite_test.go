package hub

import (
	"crypto/ecdsa"
	"crypto/elliptic"
	"crypto/x509"
	"net/netip"
	"strings"
	"testing"
	"time"
)

// What browsers ask of a certificate they take by its hash.
func TestCertificateForBrowsers(t *testing.T) {
	now := time.Now()
	made, _, err := newCertificate(now)
	if err != nil {
		t.Fatal(err)
	}
	c, err := x509.ParseCertificate(made.Certificate[0])
	if err != nil {
		t.Fatal(err)
	}
	key, good := c.PublicKey.(*ecdsa.PublicKey)
	if c.Version != 3 || !good || key.Curve != elliptic.P256() {
		t.Error("not an X.509v3 certificate with an ECDSA key on P-256")
	}
	if c.NotAfter.Sub(c.NotBefore) > 14*24*time.Hour || now.Before(c.NotBefore) || now.After(c.NotAfter) {
		t.Error("not valid now, or for more than 14 days")
	}
}

func TestInviteAddresses(t *testing.T) {
	var own []netip.Addr
	for _, one := range []string{"127.0.0.1", "::1", "2001:db8::5", "192.0.2.7", "fe80::1", "198.51.100.9"} {
		own = append(own, netip.MustParseAddr(one))
	}
	found, err := reachable(netip.MustParseAddrPort("0.0.0.0:2510"), own)
	if err != nil || strings.Join(found, " ") != "192.0.2.7:2510 198.51.100.9:2510 [2001:db8::5]:2510" {
		t.Error(found, err)
	}
	if found, err = reachable(netip.MustParseAddrPort("[::1]:2510"), own); err != nil || len(found) != 1 || found[0] != "[::1]:2510" {
		t.Error(found, err)
	}
	if _, err = reachable(netip.MustParseAddrPort("[::]:2510"), own[:2]); err == nil {
		t.Error("nobody can reach that")
	}
	var many []string
	for range 60 {
		many = append(many, "[2001:db8:1111:2222:3333:4444:5555:6666]:2510")
	}
	i := invite{addresses: many}
	if text := i.String(); len(text) >= InviteMost {
		t.Error("the invite is too long:", len(text))
	} else if back, err := parseInvite(text); err != nil || len(back.addresses) < 5 {
		t.Error(back, err)
	}
}

func FuzzInvite(f *testing.F) {
	i := invite{addresses: []string{"127.0.0.1:2510", "example.org:1"}}
	f.Add(i.String())
	f.Fuzz(func(t *testing.T, text string) {
		if i, err := parseInvite(text); err == nil {
			if again, err := parseInvite(i.String()); err != nil || again.hash != i.hash || again.key != i.key {
				t.Error("not the same when written and read again")
			}
		}
	})
}
