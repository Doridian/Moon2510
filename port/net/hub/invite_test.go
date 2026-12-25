package hub

import (
	"crypto/ecdsa"
	"crypto/elliptic"
	"crypto/x509"
	"fmt"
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
	if err != nil || fmt.Sprint(found) != "[192.0.2.7:2510 198.51.100.9:2510 [2001:db8::5]:2510]" {
		t.Error(found, err)
	}
	if found, err = reachable(netip.MustParseAddrPort("[::1]:2510"), own); err != nil || fmt.Sprint(found) != "[[::1]:2510]" {
		t.Error(found, err)
	}
	if _, err = reachable(netip.MustParseAddrPort("[::]:2510"), own[:2]); err == nil {
		t.Error("nobody can reach that")
	}
	var many []netip.Addr
	for n := range 60 {
		many = append(many, netip.MustParseAddr(fmt.Sprintf("2001:db8:1111:2222:3333:4444:5555:%x", 0x6660+n)))
	}
	many = append(many, own...)
	if found, err = reachable(netip.MustParseAddrPort("[::]:65535"), many); err != nil || len(found) != addressesMost {
		t.Fatal(found, err)
	}
	if found[0].String() != "192.0.2.7:65535" || found[1].String() != "198.51.100.9:65535" {
		t.Error("IPv4 isn't first:", found)
	}
	long := invite{}
	for range addressesMost {
		long.addresses = append(long.addresses, netip.MustParseAddrPort("[2001:db8:1111:2222:3333:4444:5555:6666]:65535"))
	}
	if text := long.String(); len(text) >= InviteMost {
		t.Error("the invite is too long:", len(text))
	} else if back, err := parseInvite(text); err != nil || len(back.addresses) != addressesMost {
		t.Error(back, err)
	}
}

// An invite has IP addresses only, and not many: whoever opens one asks no name's server and
// calls at no crowd.
func TestInvitesThatAreRefused(t *testing.T) {
	good := invite{addresses: []netip.AddrPort{netip.MustParseAddrPort("192.0.2.1:1")}}
	text := good.String()
	if _, err := parseInvite(text); err != nil {
		t.Fatal(err)
	}
	if _, err := parseInvite(text + strings.Repeat(",192.0.2.2:1", addressesMost-1)); err != nil {
		t.Error("the most there may be:", err)
	}
	if _, err := parseInvite(text + strings.Repeat(",192.0.2.2:1", addressesMost)); err == nil {
		t.Error("one address too many was taken")
	}
	for _, address := range []string{"example.org:1", "localhost:1", "192.0.2.1:0", "192.0.2.1", "0.0.0.0:1", "[::]:1",
		"224.0.0.1:1", "255.255.255.255:1", "[fe80::1%25eth0]:1", "[fe80::1%eth0]:1", "192.0.2.1:http", "", "127.1:1"} {
		if _, err := parseInvite(strings.Replace(text, "192.0.2.1:1", address, 1)); err == nil {
			t.Error("taken as the first address:", address)
		}
		if _, err := parseInvite(text + "," + address); err == nil {
			t.Error("taken as a further address:", address)
		}
	}
}

func FuzzInvite(f *testing.F) {
	i := invite{addresses: []netip.AddrPort{
		netip.MustParseAddrPort("127.0.0.1:2510"), netip.MustParseAddrPort("[2001:db8::1]:1")}}
	f.Add(i.String())
	f.Fuzz(func(t *testing.T, text string) {
		if i, err := parseInvite(text); err == nil {
			if again, err := parseInvite(i.String()); err != nil || again.hash != i.hash || again.key != i.key {
				t.Error("not the same when written and read again")
			}
		}
	})
}
