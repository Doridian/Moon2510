package hub

import (
	"context"
	"net"
	"net/netip"
	"strings"
	"testing"
	"time"

	"github.com/quic-go/quic-go"
)

// A put-out makes the invite another, and the host is told which.
func TestInviteAfterPutOut(t *testing.T) {
	s, a := hosted(t)
	before := s.Invite()
	b := joined(t, before, "b")
	c := joined(t, before, "c")
	a.expect(text(Came, 2, 0, "b"), text(Came, 3, 0, "c"))
	if err := a.PutOut(2); err != nil {
		t.Fatal(err)
	}
	after := s.Invite()
	for until := time.Now().Add(time.Second); after == before && time.Now().Before(until); after = s.Invite() {
		time.Sleep(time.Millisecond)
	}
	a.expect(text(Gone, 2, GonePutOut, ""), text(Invite, 0, 0, after))
	b.expect(text(Came, 1, 0, "host"), text(Came, 3, 0, "c"), text(Lost, 0, LostPutOut, ""))
	if _, err := Join(before, "b"); err == nil || !strings.Contains(err.Error(), "invite") {
		t.Error("by the old invite:", err)
	}
	d := joined(t, after, "d")
	if d.Own() != 4 {
		t.Error("the next one has the number", d.Own())
	}
	c.expect(text(Came, 1, 0, "host"), text(Came, 2, 0, "b"), text(Gone, 2, GonePutOut, ""), text(Came, 4, 0, "d"))
}

// In a hub by itself: a new host is told the invite, a renewal makes another, and so does
// the end of a session.
func TestInvitesOfAHubByItself(t *testing.T) {
	s := listen(t)
	first := s.Invite()
	a, b := joined(t, first, "a"), joined(t, first, "b")
	b.expect(text(Came, 1, 0, "a"))
	<-a.Close()
	b.expect(text(Gone, 1, GoneLeft, ""), text(HostNow, 2, 0, ""), text(Invite, 0, 0, first))
	if err := s.Renew(); err != nil {
		t.Fatal(err)
	}
	second := s.Invite()
	if second == first {
		t.Fatal("the same invite after a renewal")
	}
	b.expect(text(Invite, 0, 0, second))
	select {
	case <-s.Changed():
	default:
		t.Error("the program isn't told of it")
	}
	joined(t, second, "c")
	b.Close()
	for until := time.Now().Add(5 * time.Second); s.Players() > 1 && time.Now().Before(until); {
		time.Sleep(time.Millisecond)
	}
	if s.Invite() != second {
		t.Error("another invite in the middle of a session")
	}
}

func TestInviteOfTheNextSession(t *testing.T) {
	s := listen(t)
	first := s.Invite()
	joined(t, first, "a").Close()
	select {
	case <-s.Changed():
	case <-time.After(5 * time.Second):
		t.Fatal("no new invite after the session")
	}
	if _, err := Join(first, "a"); err == nil {
		t.Error("in the next session by the last one's invite")
	}
	if a := joined(t, s.Invite(), "a"); a.Own() != 1 || a.Host() != 1 {
		t.Error("not the first of a new session")
	}
}

func TestPlayersOfOneAddress(t *testing.T) {
	s, err := Listen(here, Options{PlayersOfAddress: 2})
	if err != nil {
		t.Fatal(err)
	}
	t.Cleanup(s.End)
	joined(t, s.Invite(), "a")
	b := joined(t, s.Invite(), "b")
	if _, err := Join(s.Invite(), "c"); err == nil || !strings.Contains(err.Error(), "this address") {
		t.Error("the third:", err)
	}
	b.Close()
	for until := time.Now().Add(5 * time.Second); s.Players() > 1 && time.Now().Before(until); {
		time.Sleep(time.Millisecond)
	}
	joined(t, s.Invite(), "c")
}

func TestWhatAddressesCountAs(t *testing.T) {
	for address, want := range map[string]string{
		"192.0.2.7:1":                 "192.0.2.7",
		"[::ffff:192.0.2.7]:1":        "192.0.2.7",
		"[2001:db8:1:2:3:4:5:6]:1":    "2001:db8:1:2::",
		"[2001:db8:1:2:9:9:9:9]:2":    "2001:db8:1:2::",
		"[2001:db8:1:3:3:4:5:6]:1":    "2001:db8:1:3::",
		"[fe80::1:2:3:4%interface]:1": "fe80::",
		"[::1]:1":                     "::1",
	} {
		at := net.UDPAddrFromAddrPort(netip.MustParseAddrPort(address))
		if got := countedAs(at).String(); got != want {
			t.Errorf("%s counts as %s", address, got)
		}
	}
}

// One that reads, but far too slowly: 3 KB a second. It's put out, and what the others are
// sent goes on. Where nothing more than that is sent to it, it stays.
func TestGuestThatReadsSlowly(t *testing.T) {
	t.Parallel()
	s, a := hosted(t)
	b := joined(t, s.Invite(), "b")
	c := raw(t, s)
	go func() {
		room := make([]byte, 300)
		for {
			if _, err := c.Read(room); err != nil {
				return
			}
			time.Sleep(100 * time.Millisecond)
		}
	}()
	a.expect(text(Came, 2, 0, "b"), text(Came, 3, 0, "raw"))
	began := time.Now()
	const count = 5000
	go func() {
		for range count { // 2.5 MB a second for 10 seconds
			a.Send(All, make([]byte, 5000), true)
			time.Sleep(2 * time.Millisecond)
		}
	}()
	if got, good := takes(b, count, 30*time.Second); !good {
		t.Errorf("another guest got %d of %d messages", got, count)
	}
	t.Log("the other guest had all after", time.Since(began).Round(time.Millisecond))
	select {
	case <-c.Context().Done():
	case <-time.After(5 * time.Second):
		t.Error("the slow one is still there")
	}
}

// A line that takes 40 KB a second is slow, and good enough: what waits for it goes on.
func TestSlowLineIsLeftAlone(t *testing.T) {
	t.Parallel()
	s, a := hosted(t)
	c := raw(t, s)
	go func() {
		room := make([]byte, 4000)
		for {
			if _, err := c.Read(room); err != nil {
				return
			}
			time.Sleep(100 * time.Millisecond)
		}
	}()
	a.expect(text(Came, 2, 0, "raw"))
	const size = 3 << 20 // (more than what's on the way without its reading)
	for range size / 50000 {
		if _, err := a.Send(2, make([]byte, 50000), true); err != nil {
			t.Fatal(err)
		}
	}
	select {
	case <-c.Context().Done():
		t.Error("put out")
	case <-time.After(slowTime + 6*time.Second):
	}
}

// A break in the network is no slowness: the player has its connection's own time
// (silenceMost), and then what was on its way comes. How far apart the library's tries
// are goes by the line's delay: with some of these the next one after the break is
// too late for a connection that doesn't ask by itself, or later than a slow player's time.
func TestBreakInTheNetwork(t *testing.T) {
	t.Parallel()
	for _, one := range []struct{ lasts, delay time.Duration }{
		{slowTime + 3*time.Second, time.Millisecond},
		{slowTime + 3*time.Second, 170 * time.Millisecond},
		{silenceMost - 6*time.Second, 110 * time.Millisecond},
		{silenceMost - 4*time.Second, 110 * time.Millisecond},
		{silenceMost - 4*time.Second, 120 * time.Millisecond},
	} {
		t.Run(one.lasts.String()+" "+one.delay.String(), func(t *testing.T) {
			t.Parallel()
			s, a := hosted(t)
			n := newBadNetwork(t, addressOf(s), 1, 0, one.delay, 0)
			b := joined(t, strings.Replace(s.Invite(), addressOf(s), n.address(), 1), "b")
			b.expect(text(Came, 1, 0, "host"))
			a.expect(text(Came, 2, 0, "b"))
			n.set(true)
			const count = 300
			for range count {
				if _, err := a.Send(2, make([]byte, 3000), true); err != nil {
					t.Fatal(err)
				}
			}
			time.Sleep(one.lasts)
			n.set(false)
			// The library's next try may be as long after the break as that was
			if got, good := takes(b, count, one.lasts+15*time.Second); !good {
				t.Errorf("after the break %d of %d messages came", got, count)
			}
		})
	}
}

// The first packets that show an address to be forged or not leave nothing in the hub.
func TestStrangersOfOneAddress(t *testing.T) {
	s, _ := hosted(t)
	ctx, cancel := context.WithTimeout(t.Context(), 10*time.Second)
	defer cancel()
	var conns []*quic.Conn
	for range strangersOfAddressMost {
		conn, err := quic.DialAddr(ctx, addressOf(s), hashChecked(s.certified.Load().hash), quicConfig())
		if err != nil {
			t.Fatal(err)
		}
		conns = append(conns, conn)
	}
	if _, err := quic.DialAddr(ctx, addressOf(s), hashChecked(s.certified.Load().hash), quicConfig()); err == nil {
		t.Error("one more than an address may have was taken")
	}
	for _, conn := range conns {
		conn.CloseWithError(0, "")
	}
	for until := time.Now().Add(5 * time.Second); time.Now().Before(until); time.Sleep(time.Millisecond) {
		s.mu.Lock()
		left := len(s.strangers) + len(s.perHost)
		s.mu.Unlock()
		if left == 0 {
			joined(t, s.Invite(), "b")
			return
		}
	}
	t.Error("they're still counted")
}

// What the host says of the session doesn't wait behind its messages, though a guest holds
// those up; and the last description counts, whichever stream it came by.
func TestHostsWordDoesNotWait(t *testing.T) {
	s := listen(t)
	a := joined(t, s.Invite(), "a")
	raw(t, s) // number 2, which reads nothing
	c := joined(t, s.Invite(), "c")
	a.expect(text(Came, 2, 0, "raw"), text(Came, 3, 0, "c"))
	if err := a.Describe([]byte("first")); err != nil {
		t.Fatal(err)
	}
	for {
		if _, err := a.Send(2, make([]byte, MessageMost), true); err != nil {
			break // (16 MB wait)
		}
	}
	at := time.Now()
	if err := a.Describe([]byte("second")); err != nil {
		t.Fatal(err)
	}
	if err := a.PutOut(3); err != nil {
		t.Fatal(err)
	}
	c.expect(text(Came, 1, 0, "a"), text(Came, 2, 0, "raw"), text(Lost, 0, LostPutOut, ""))
	if took := time.Since(at); took > time.Second {
		t.Error("put out after", took)
	}
	d := joined(t, s.Invite(), "d")
	if string(d.Description()) != "second" {
		t.Errorf("the description is %q", d.Description())
	}
}
