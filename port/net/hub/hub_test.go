package hub

import (
	"bytes"
	"context"
	"encoding/binary"
	"fmt"
	"math/rand/v2"
	"net"
	"net/netip"
	"runtime"
	"strings"
	"testing"
	"time"
)

const here = "127.0.0.1:0"

// A tested is a client whose events the test waits for.
type tested struct {
	*Client
	t    *testing.T
	name string
}

func listen(t *testing.T) *Server {
	t.Helper()
	s, err := Listen(here, Options{})
	if err != nil {
		t.Fatal(err)
	}
	t.Cleanup(s.End)
	return s
}

func joined(t *testing.T, invite, name string) *tested {
	t.Helper()
	c, err := Join(invite, name)
	if err != nil {
		t.Fatalf("%s: %v", name, err)
	}
	t.Cleanup(func() { c.Close() })
	return &tested{c, t, name}
}

func hosted(t *testing.T) (*Server, *tested) {
	t.Helper()
	s, c, err := Host(here, "host")
	if err != nil {
		t.Fatal(err)
	}
	t.Cleanup(s.End)
	return s, &tested{c, t, "host"}
}

func all(Event) bool { return true }

// next waits for the next event.
func (p *tested) next(within time.Duration) (Event, bool) {
	for until := time.Now().Add(within); ; time.Sleep(time.Millisecond) {
		if e, good := p.Next(all); good {
			return e, true
		}
		if time.Now().After(until) {
			return Event{}, false
		}
	}
}

func (e Event) String() string {
	text := string(e.Bytes)
	if len(text) > 40 {
		text = fmt.Sprintf("%d bytes", len(text))
	}
	return fmt.Sprintf("%d player %d value %d %q", e.Kind, e.Player, e.Value, text)
}

// expect waits for exactly these, in this order.
func (p *tested) expect(events ...Event) {
	p.t.Helper()
	p.expectWithin(5*time.Second, events...)
}

func (p *tested) expectWithin(each time.Duration, events ...Event) {
	p.t.Helper()
	for n, want := range events {
		got, good := p.next(each)
		if !good {
			p.t.Fatalf("%s: event %d, %v, didn't come", p.name, n, want)
		}
		if got.String() != want.String() || !bytes.Equal(got.Bytes, want.Bytes) {
			p.t.Fatalf("%s: event %d is %v, not %v", p.name, n, got, want)
		}
	}
}

func (p *tested) nothing(within time.Duration) {
	p.t.Helper()
	if e, good := p.next(within); good {
		p.t.Fatalf("%s: %v came", p.name, e)
	}
}

func (p *tested) send(to int, message string) int {
	p.t.Helper()
	number, err := p.Send(to, []byte(message), true)
	if err != nil {
		p.t.Fatalf("%s: %v", p.name, err)
	}
	return number
}

func text(kind, player, value int, bytes string) Event {
	return Event{Kind: kind, Player: player, Value: value, Bytes: []byte(bytes)}
}

// The menu's page knows a port that's taken by these words (port/net/pages.cpp).
func TestPortTaken(t *testing.T) {
	first, err := Listen(here, Options{})
	if err != nil {
		t.Fatal(err)
	}
	defer first.End()
	second, err := Listen(first.socket.LocalAddr().String(), Options{})
	if err == nil {
		second.End()
		t.Fatal("two hubs listen on one port")
	}
	if !strings.Contains(err.Error(), "address already in use") {
		t.Fatalf("a taken port is told as %q", err)
	}
}

func TestASession(t *testing.T) {
	s, a := hosted(t)
	if err := a.Describe([]byte("a game")); err != nil {
		t.Fatal(err)
	}
	if err := a.SetData([]byte("red")); err != nil {
		t.Fatal(err)
	}
	time.Sleep(50 * time.Millisecond)
	if d, err := Ask(s.Invite()); err != nil || string(d) != "a game" {
		t.Fatalf("asked: %q, %v", d, err)
	}
	b := joined(t, s.Invite(), "guest")
	if b.Own() != 2 || b.Host() != 1 || a.Own() != 1 || a.Host() != 1 || string(b.Description()) != "a game" {
		t.Fatal("the numbers or the description are wrong", b.Own(), b.Host(), string(b.Description()))
	}
	b.expect(text(Came, 1, 0, "host"), text(Data, 1, 0, "red"))
	if string(b.PlayerData(1)) != "red" {
		t.Fatal("no data")
	}
	a.expect(text(Came, 2, 0, "guest"))
	c := joined(t, s.Invite(), "")
	c.expect(text(Came, 1, 0, "host"), text(Data, 1, 0, "red"), text(Came, 2, 0, "guest"))
	a.expect(text(Came, 3, 0, ""))
	b.expect(text(Came, 3, 0, ""))

	number := a.send(2, "to b")
	b.expect(text(Message, 1, 1, "to b"))
	a.expect(text(Sent, 0, number, ""))
	number = b.send(All, "to all")
	a.expect(text(Message, 2, 1, "to all"))
	c.expect(text(Message, 2, 1, "to all"))
	b.expect(text(Sent, 0, number, ""))
	if err := c.Say(All, []byte("good evening, Ægir")); err != nil {
		t.Fatal(err)
	}
	a.expect(text(Chat, 3, 0, "good evening, Ægir"))
	b.expect(text(Chat, 3, 0, "good evening, Ægir"))
	if err := c.Say(2, []byte("psst")); err != nil {
		t.Fatal(err)
	}
	b.expect(text(Chat, 3, 0, "psst"))
	a.nothing(50 * time.Millisecond)

	if _, err := b.Send(All, []byte("small"), false); err != nil {
		t.Fatal(err)
	}
	a.expect(text(Message, 2, 0, "small"))
	c.expect(text(Message, 2, 0, "small"))
	large := strings.Repeat("large", MessageMost/5)
	for _, message := range []string{strings.Repeat("x", 1300), strings.Repeat("y", 5000), large} {
		if _, err := a.Send(3, []byte(message), false); err != nil {
			t.Fatal(err)
		}
		c.expect(text(Message, 1, 0, message))
	}
	a.send(3, large)
	c.expect(text(Message, 1, 1, large))
	if e, good := a.next(time.Second); !good || e.Kind != Sent {
		t.Fatal("no Sent")
	}

	if b.PutOut(3) == nil || b.Describe([]byte("mine")) == nil {
		t.Fatal("not only the host may")
	}
	if err := a.PutOut(3); err != nil {
		t.Fatal(err)
	}
	c.expect(text(Lost, 0, LostPutOut, ""))
	a.expect(text(Gone, 3, GonePutOut, ""), text(Invite, 0, 0, s.Invite()))
	b.expect(text(Gone, 3, GonePutOut, ""))
	if _, err := c.Send(1, []byte("late"), true); err == nil {
		t.Fatal("sent after Lost")
	}
	if _, err := a.Send(3, []byte("late"), true); err == nil {
		t.Fatal("sent to nobody")
	}
	at := time.Now()
	<-b.Close()
	if took := time.Since(at); took > lingerTime/2 {
		t.Error("leaving took", took)
	}
	a.expect(text(Gone, 2, GoneLeft, ""))
	number = a.send(All, "to nobody")
	a.expect(text(Sent, 0, number, ""))
	d := joined(t, s.Invite(), "another")
	if d.Own() != 4 {
		t.Fatal("a number given twice")
	}
}

// What was sent just before leaving still comes, and in one order everywhere.
func TestOrderAndLeaving(t *testing.T) {
	s := listen(t)
	var all []*tested
	for n := range 5 {
		all = append(all, joined(t, s.Invite(), fmt.Sprint("p", n+1)))
	}
	for n, p := range all[1:] {
		go func() {
			for i := range 200 {
				p.Send(All, []byte(fmt.Sprintf("%d of %d", i, n+2)), true)
			}
			p.Close()
		}()
	}
	p := all[0]
	counts := map[int]int{}
	for left := 4; left > 0; {
		e, good := p.next(10 * time.Second)
		if !good {
			t.Fatal("not all came", counts)
		}
		switch e.Kind {
		case Message:
			if want := fmt.Sprintf("%d of %d", counts[e.Player], e.Player); string(e.Bytes) != want {
				t.Fatalf("%q, not %q", e.Bytes, want)
			}
			counts[e.Player]++
		case Gone:
			if counts[e.Player] != 200 || e.Value != GoneLeft {
				t.Fatalf("player %d gone (%d) after %d messages", e.Player, e.Value, counts[e.Player])
			}
			left--
		}
	}
}

func TestSameOrderForAll(t *testing.T) {
	s := listen(t)
	n1 := newBadNetwork(t, addressOf(s), 5, 0.03, time.Millisecond, 20*time.Millisecond)
	senders := []*tested{joined(t, s.Invite(), "1"), joined(t, through(s, n1), "2"), joined(t, s.Invite(), "3")}
	watchers := []*tested{joined(t, s.Invite(), "4"), joined(t, through(s, n1), "5")}
	for _, p := range senders {
		go func() {
			for i := range 300 {
				p.Send(All, []byte(fmt.Sprint(i)), true)
				if i%50 == 0 {
					p.SetData([]byte(fmt.Sprint(i)))
					p.Say(All, []byte(fmt.Sprint(i)))
				}
			}
		}()
	}
	var orders [2]strings.Builder
	for n, w := range watchers {
		for got := 0; got < 3*(300+6+6); {
			e, good := w.next(20 * time.Second)
			if !good {
				t.Fatal("not all came")
			}
			if e.Kind == Came {
				continue
			}
			fmt.Fprintln(&orders[n], e)
			got++
		}
	}
	if orders[0].String() != orders[1].String() {
		t.Fatal("two players had different orders")
	}
}

func addressOf(s *Server) string { return s.socket.LocalAddr().String() }

func through(s *Server, n *badNetwork) string {
	i := invite{addresses: []netip.AddrPort{netip.MustParseAddrPort(n.address())}, hash: s.certified.Load().hash, key: s.key}
	return i.String()
}

func TestBadNetwork(t *testing.T) {
	t.Parallel()
	for _, loss := range []float64{0, 0.05, 0.2} {
		t.Run(fmt.Sprint(loss), func(t *testing.T) {
			t.Parallel()
			s, a := hosted(t)
			n := newBadNetwork(t, addressOf(s), 7, loss, 20*time.Millisecond, 30*time.Millisecond)
			b := joined(t, through(s, n), "far")
			a.expect(text(Came, 2, 0, "far"))
			const count = 400
			started := time.Now()
			go func() {
				for i := range count {
					message := binary.LittleEndian.AppendUint32(nil, uint32(i))
					a.Send(b.Own(), append(message, make([]byte, i%700)...), true)
					a.Send(b.Own(), append(message, make([]byte, i%700)...), false)
					time.Sleep(2 * time.Millisecond)
				}
			}()
			sure, loose, late := 0, map[uint32]bool{}, 0
			var last uint32
			var end time.Time
			for end.IsZero() || time.Since(end) < 300*time.Millisecond {
				e, good := b.next(100 * time.Millisecond)
				if !good {
					if time.Since(started) > 60*time.Second {
						t.Fatal("not all sure messages came", sure)
					}
					continue
				}
				if e.Kind != Message {
					continue
				}
				i := binary.LittleEndian.Uint32(e.Bytes)
				if len(e.Bytes) != 4+int(i)%700 {
					t.Fatal("a message in part")
				}
				if e.Value == 1 {
					if int(i) != sure {
						t.Fatalf("sure message %d, not %d", i, sure)
					}
					if sure++; sure == count {
						end = time.Now()
					}
				} else {
					if loose[i] {
						t.Fatal("an unsure message twice")
					}
					loose[i] = true
					if i < last {
						late++
					}
					last = max(last, i)
				}
			}
			t.Logf("%d sure messages in %v, %d unsure ones, %d of them in another order", sure, end.Sub(started).Round(time.Millisecond), len(loose), late)
			if loss == 0 && len(loose) < count*9/10 {
				t.Error("too many unsure messages lost by themselves")
			}
			if float64(len(loose)) < count*(1-loss)*0.7 {
				t.Error("far more unsure messages lost than the network loses")
			}
			sent := 0
			for e, good := a.next(time.Second); good; e, good = a.next(100 * time.Millisecond) {
				if e.Kind == Sent && e.Value > 0 {
					sent++
				}
			}
			if sent != count {
				t.Errorf("%d Sent for %d messages", sent, count)
			}
		})
	}
}

func shortSilence(t *testing.T, silence time.Duration) {
	before := silenceMost
	silenceMost = silence
	t.Cleanup(func() { silenceMost = before })
}

// A client that goes without a word, and one that's only slow.
func TestSilence(t *testing.T) {
	shortSilence(t, 2*time.Second)
	s := listen(t)
	n := newBadNetwork(t, addressOf(s), 3, 0, 0, 0)
	silent := joined(t, through(s, n), "silent") // the lowest number, so the host
	b, c := joined(t, s.Invite(), "b"), joined(t, s.Invite(), "c")
	b.expect(text(Came, 1, 0, "silent"), text(Came, 3, 0, "c"))
	c.expect(text(Came, 1, 0, "silent"), text(Came, 2, 0, "b"))
	// a program that takes nothing for longer than the silence is still there
	time.Sleep(3 * time.Second)
	n.set(true)
	at := time.Now()
	number := b.send(1, "are you there?") // (the hub's writing buffers this: it's written)
	for _, p := range []*tested{b, c} {
		if p == b {
			if e, good := p.next(5 * time.Second); !good || e.Kind != Sent || (e.Value != number && e.Value != -number) {
				t.Fatal("no Sent for the message to the silent one", e)
			}
		}
		p.expect(text(Gone, 1, GoneLost, ""), text(HostNow, 2, 0, ""))
	}
	t.Logf("told after %v", time.Since(at).Round(10*time.Millisecond))
	if b.Host() != 2 || c.Host() != 2 {
		t.Fatal("the new host isn't the lowest number")
	}
	silent.expect(text(Came, 2, 0, "b"), text(Came, 3, 0, "c"), text(Lost, 0, LostConnection, ""))
	if err := b.PutOut(3); err != nil {
		t.Fatal("the new host can't put out:", err)
	}
	c.expect(text(Lost, 0, LostPutOut, ""))
}

// A short break is nothing but a delay.
func TestBreak(t *testing.T) {
	shortSilence(t, 5*time.Second)
	s, a := hosted(t)
	n := newBadNetwork(t, addressOf(s), 3, 0, 0, 0)
	b := joined(t, through(s, n), "b")
	a.expect(text(Came, 2, 0, "b"))
	b.expect(text(Came, 1, 0, "host"))
	n.set(true)
	a.send(2, "held up")
	time.Sleep(2 * time.Second)
	n.set(false)
	b.expect(text(Message, 1, 1, "held up"))
}

// The program with the hub in it leaves: nobody is told of a new host first.
func TestHostLeaves(t *testing.T) {
	t.Parallel()
	s, a := hosted(t)
	b, c := joined(t, s.Invite(), "b"), joined(t, s.Invite(), "c")
	b.expect(text(Came, 1, 0, "host"), text(Came, 3, 0, "c"))
	c.expect(text(Came, 1, 0, "host"), text(Came, 2, 0, "b"))
	a.send(All, "farewell")
	at := time.Now()
	<-a.Close()
	s.End()
	t.Logf("over after %v", time.Since(at).Round(time.Millisecond))
	for _, p := range []*tested{b, c} {
		p.expect(text(Message, 1, 1, "farewell"), text(Lost, 0, LostEnded, ""))
		p.nothing(20 * time.Millisecond)
	}
	if _, err := Join(s.Invite(), "late"); err == nil {
		t.Fatal("joined a session that's over")
	}
}

// A player that's put out is told so, also if the host ends the session right after: here
// while the network is away for a moment.
func TestPutOutThenEnd(t *testing.T) {
	s, a := hosted(t)
	n := newBadNetwork(t, addressOf(s), 1, 0, 0, 0)
	b := joined(t, through(s, n), "b")
	b.expect(text(Came, 1, 0, "host"))
	a.expect(text(Came, 2, 0, "b"))
	n.set(true)
	if err := a.PutOut(2); err != nil {
		t.Fatal(err)
	}
	a.expect(text(Gone, 2, GonePutOut, ""))
	time.AfterFunc(200*time.Millisecond, func() { n.set(false) })
	a.Close()
	s.End()
	b.expect(text(Lost, 0, LostPutOut, ""))
}

// The host's own description stands: nothing the hub sent before it wipes it out.
func TestHostsDescription(t *testing.T) {
	s := listen(t)
	is := func(p *tested, want string) {
		t.Helper()
		for until := time.Now().Add(5 * time.Second); string(p.Description()) != want; time.Sleep(time.Millisecond) {
			if e, good := p.Next(all); good {
				t.Fatal("not expected:", e)
			}
			if time.Now().After(until) {
				t.Fatalf("%s has the description %q, not %q", p.name, p.Description(), want)
			}
		}
	}
	a := joined(t, s.Invite(), "a")
	if err := a.Describe([]byte("a's")); err != nil { // before it has taken anything
		t.Fatal(err)
	}
	a.nothing(100 * time.Millisecond)
	is(a, "a's")
	b := joined(t, s.Invite(), "b")
	is(b, "a's") // there as soon as one has joined
	a.expect(text(Came, 2, 0, "b"))
	b.expect(text(Came, 1, 0, "a"))
	// the last one of the host before, not taken yet when the new host has its own
	a.Describe([]byte("a's second"))
	a.Close()
	b.expect(text(Gone, 1, GoneLeft, ""), text(HostNow, 2, 0, ""), text(Invite, 0, 0, s.Invite()))
	if err := b.Describe([]byte("b's")); err != nil {
		t.Fatal(err)
	}
	b.nothing(100 * time.Millisecond)
	is(b, "b's")
	is(joined(t, s.Invite(), "c"), "b's")
}

// As many as there can be, all talking at once.
func TestFullHouse(t *testing.T) {
	s := listen(t)
	var all []*tested
	for n := range PlayersMost {
		all = append(all, joined(t, s.Invite(), fmt.Sprint(n)))
	}
	const count = 60
	for _, p := range all {
		go func() {
			for i := range count {
				p.Send(All, make([]byte, 300), false)
				p.Send(All, []byte(fmt.Sprint(i)), true)
				time.Sleep(10 * time.Millisecond)
			}
		}()
	}
	least := count * PlayersMost
	for _, p := range all {
		sure, loose, sent := 0, 0, 0
		for sure < count*(PlayersMost-1) || sent < count {
			e, good := p.next(10 * time.Second)
			switch {
			case !good:
				t.Fatalf("%s has %d messages, and %d Sent", p.name, sure, sent)
			case e.Kind == Message && e.Value == 1:
				sure++
			case e.Kind == Message:
				loose++
			case e.Kind == Sent:
				sent++
			}
		}
		least = min(least, loose)
	}
	t.Logf("of %d unsure messages each has at least %d", count*(PlayersMost-1), least)
}

// A hub by itself goes on without its players.
func TestSessionAfterSession(t *testing.T) {
	s := listen(t)
	a := joined(t, s.Invite(), "a")
	a.Describe([]byte("the first"))
	<-a.Close()
	b := joined(t, s.Invite(), "b")
	if b.Own() != 1 || b.Host() != 1 || b.Description() != nil {
		t.Fatal("the session before is still there")
	}
}

func TestRefused(t *testing.T) {
	t.Parallel()
	s := listen(t)
	good, err := parseInvite(s.Invite())
	if err != nil {
		t.Fatal(err)
	}
	if good.String() != s.Invite() || len(s.Invite()) > InviteMost {
		t.Fatal("the invite isn't read as it's written")
	}
	refused := func(what, name string, change func(*invite), says string) {
		t.Helper()
		i := *good
		change(&i)
		at := time.Now()
		_, err := Join(i.String(), name)
		if err == nil || !strings.Contains(err.Error(), says) {
			t.Fatalf("%s: %v", what, err)
		}
		if strings.Contains(err.Error(), strings.Split(s.Invite(), ".")[len(strings.Split(s.Invite(), "."))-1]) {
			t.Fatalf("%s: the key is in %v", what, err)
		}
		t.Logf("%s: %v (after %v)", what, err, time.Since(at).Round(time.Millisecond))
	}
	nobody := netip.MustParseAddrPort("127.0.0.1:9")
	refused("another certificate", "x", func(i *invite) { i.hash[5] ^= 1 }, errOtherCertificate.Error())
	if n := s.Players(); n != 0 {
		t.Fatal("players:", n)
	}
	refused("another key", "x", func(i *invite) { i.key[5] ^= 1 }, refusals[refusedKey])
	refused("nobody there", "x", func(i *invite) { i.addresses = []netip.AddrPort{nobody} }, "nobody answers")
	refused("a name with a 0", "x\x00", func(*invite) {}, "name")
	refused("a long name", strings.Repeat("x", 65), func(*invite) {}, "name")
	for _, text := range []string{"", "hello", "https://127.0.0.1/moon2510", "http" + s.Invite()[5:], s.Invite()[:80],
		strings.Repeat("x", 5000), "https://127.0.0.1:99999" + s.Invite()[strings.Index(s.Invite(), "/moon"):], s.Invite() + ",nowhere"} {
		if _, err := Join(text, "x"); err != errInvite {
			t.Fatalf("%q: %v", text, err)
		}
	}
	// a second address that is right helps where the first isn't
	i := *good
	i.addresses = []netip.AddrPort{nobody, i.addresses[0]}
	joined(t, i.String(), "second address").Close()

	time.Sleep(100 * time.Millisecond)
	for n := range PlayersMost {
		joined(t, s.Invite(), fmt.Sprint(n))
	}
	refused("the invite of the session before", "x", func(*invite) {}, refusals[refusedKey])
	if good, err = parseInvite(s.Invite()); err != nil {
		t.Fatal(err)
	}
	refused("the 17th", "x", func(*invite) {}, refusals[refusedFull])
	if err := s.Renew(); err != nil {
		t.Fatal(err)
	}
	refused("a renewed certificate", "x", func(*invite) {}, errOtherCertificate.Error())
}

func TestAnotherVersion(t *testing.T) {
	s := listen(t)
	c := dialled(t, s)
	hello := helloFrame(s.key, wantsToJoin, "x")
	hello[headerSize+len(magic)]++
	c.Write(hello)
	kind, body, err := readFrame(c, mostOfHubs)
	if err != nil || kind != tellsRefused || body[0] != refusedVersion {
		t.Fatal(kind, body, err)
	}
}

func dialled(t *testing.T, s *Server) connection {
	t.Helper()
	ctx, cancel := context.WithTimeout(context.Background(), 10*time.Second)
	defer cancel()
	c, err := dial(ctx, addressOf(s), s.certified.Load().hash)
	if err != nil {
		t.Fatal(err)
	}
	t.Cleanup(c.Close)
	return c
}

// raw is a player that says what it likes.
func raw(t *testing.T, s *Server) connection {
	t.Helper()
	c := dialled(t, s)
	c.Write(helloFrame(s.key, wantsToJoin, "raw"))
	for {
		kind, _, err := readFrame(c, mostOfHubs)
		if err != nil {
			t.Fatal(err)
		}
		if kind == tellsWelcome {
			return c
		}
	}
}

func TestGarbage(t *testing.T) {
	s, a := hosted(t)
	b := joined(t, s.Invite(), "b")
	a.expect(text(Came, 2, 0, "b"))
	b.expect(text(Came, 1, 0, "host"))
	random := rand.New(rand.NewPCG(2510, 0))
	noise := func(most int) []byte {
		bytes := make([]byte, 1+random.IntN(most))
		for i := range bytes {
			bytes[i] = byte(random.Uint32())
		}
		return bytes
	}
	// packets that aren't QUIC, or begin like it
	socket, err := net.Dial("udp", addressOf(s))
	if err != nil {
		t.Fatal(err)
	}
	defer socket.Close()
	for i := range 5000 {
		packet := noise(1400)
		if i%2 == 0 {
			packet[0] |= 0xc0
		}
		socket.Write(packet)
	}
	// instead of a hello
	for range 6 {
		c := dialled(t, s)
		c.Write(noise(3000))
		select {
		case <-c.Context().Done():
		case <-time.After(helloTimeMost + 2*time.Second):
			t.Fatal("garbage for a hello, and still connected")
		}
	}
	// frames a player may not send: each ends its connection
	number := func(n int) []byte { return appendNumber(nil, n) }
	bad := map[string][]byte{
		"an unknown kind":      sealed(newFrame(99, 0)),
		"kind 0":               sealed(newFrame(0, 0)),
		"a second hello":       helloFrame(s.key, wantsToJoin, "again"),
		"4 GB":                 {saysMessage, 0xff, 0xff, 0xff, 0xff},
		"a byte too many":      {saysMessage, 10, 0, 4, 0},
		"no message":           sealed(append(append(append(newFrame(saysMessage, 9), number(1)...), number(1)...), 1)),
		"message number 0":     sealed(append(append(append(newFrame(saysMessage, 9), number(0)...), number(1)...), 1, 1)),
		"message number -1":    sealed(append(append(append(newFrame(saysMessage, 9), number(-1)...), number(1)...), 1, 1)),
		"surer than sure":      sealed(append(append(append(newFrame(saysMessage, 9), number(1)...), number(1)...), 2, 1)),
		"chat that's no text":  sealed(append(append(newFrame(saysChat, 9), number(All)...), 0xff, 0xfe)),
		"chat with a 0":        sealed(append(append(newFrame(saysChat, 9), number(All)...), 'x', 0)),
		"chat without text":    sealed(append(newFrame(saysChat, 9), number(All)...)),
		"a long chat":          {saysChat, 0, 5, 0, 0},
		"much data":            {saysData, 1, 1, 0, 0},
		"a large description":  {saysDescription, 5, 0x10, 0, 0},
		"half a put-out":       sealed(append(newFrame(saysPutOut, 4), 1, 2)),
		"a farewell with more": sealed(append(newFrame(saysBye, 4), 1, 2)),
	}
	came := 3
	for what, frame := range bad {
		c := raw(t, s)
		c.Write(frame)
		for _, p := range []*tested{a, b} {
			p.expect(text(Came, came, 0, "raw"), text(Gone, came, GoneLost, ""))
		}
		select {
		case <-c.Context().Done():
		case <-time.After(3 * time.Second):
			t.Fatal(what, "and still connected")
		}
		came++
	}
	// what only makes no sense in the session has no effect
	c := raw(t, s)
	for _, frame := range [][]byte{
		sealed(append(newFrame(saysPutOut, 4), number(1)...)), // it isn't the host
		sealed(append(newFrame(saysPutOut, 4), number(-7)...)),
		sealed(append(newFrame(saysDescription, 8), "\x01\x00\x00\x00mine"...)),
		sealed(append(append(append(newFrame(saysMessage, 9), number(5)...), number(came)...), 1, 1)), // to itself
		sealed(append(append(append(newFrame(saysMessage, 9), number(6)...), number(12345)...), 1, 1)),
		sealed(append(append(append(newFrame(saysMessage, 9), number(7)...), number(-2)...), 0, 1)),
	} {
		c.Write(frame)
	}
	for range 2000 {
		c.SendDatagram(noise(900))
	}
	time.Sleep(100 * time.Millisecond)
	a.expect(text(Came, came, 0, "raw"))
	b.expect(text(Came, came, 0, "raw"))
	if a.Description() != nil || s.Players() != 3 {
		t.Fatal("it had an effect")
	}
	c.Close()
	// (after so many datagrams the farewell, one packet, may be lost: then it's the silence that tells)
	a.expectWithin(silenceMost+5*time.Second, text(Gone, came, GoneLost, ""))
	// random frames of good kinds and sizes
	for range 30 {
		came++
		c := raw(t, s)
		for range 50 {
			c.Write(sealed(append(newFrame(byte(1+random.IntN(8)), 0), noise(60)...)))
		}
		c.Close()
	}
	// and the others are as they were
	for e, good := a.next(300 * time.Millisecond); good; e, good = a.next(300 * time.Millisecond) {
		if e.Kind == Lost {
			t.Fatal("the host's client is lost")
		}
	}
	for _, good := b.next(300 * time.Millisecond); good; _, good = b.next(300 * time.Millisecond) {
	}
	a.send(2, "still there")
	b.expect(text(Message, 1, 1, "still there"))
}

// A hub that isn't one: whatever it says, the client gives good events or Lost.
func TestGarbageFromTheHub(t *testing.T) {
	lost := 0
	for n := range 300 {
		random := rand.New(rand.NewPCG(9, uint64(n)))
		mine, theirs := newLocalConnections()
		go func() {
			readFrame(theirs, mostOfHello)
			theirs.Write(sealed(appendNumber(appendNumber(newFrame(tellsWelcome, 8), 1), 1)))
			theirs.Write(sealed(append(appendNumber(newFrame(tellsCame, 8), 2), "x"...)))
			go func() {
				for range 50 {
					theirs.SendDatagram(make([]byte, rand.IntN(2)+4))
				}
			}()
			for range 20 {
				body := appendNumber(nil, random.IntN(4))
				for range random.IntN(12) {
					body = append(body, byte(random.IntN(6)))
				}
				if _, err := theirs.Write(sealed(append(newFrame(byte(random.IntN(12)), 20), body...))); err != nil {
					return
				}
			}
			theirs.Close()
		}()
		c, err := join(t.Context(), mine, [keySize]byte{}, "x")
		if err != nil {
			t.Fatal(err)
		}
		p := &tested{c, t, "x"}
		present := map[int]bool{}
		for {
			e, good := p.next(5 * time.Second)
			if !good {
				t.Fatal("neither events nor Lost")
			}
			if e.Kind == Lost {
				lost++
				break
			}
			switch e.Kind {
			case Came:
				present[e.Player] = true
			case Gone:
				delete(present, e.Player)
			case Message, Data, Chat:
				if !present[e.Player] {
					t.Fatal("something of nobody's", e)
				}
			}
		}
		c.Close()
	}
	t.Log("lost", lost)
}

// One floods the others, one doesn't read: the rest play on, and the hub's memory
// stays small.
func TestFlood(t *testing.T) {
	s, a := hosted(t)
	b := joined(t, s.Invite(), "b")
	a.expect(text(Came, 2, 0, "b"))
	raw(t, s) // number 3 never reads again
	flooder := raw(t, s)
	stop := make(chan struct{})
	defer close(stop)
	flood := func(do func() error) {
		for {
			select {
			case <-stop:
				return
			default:
				if do() != nil {
					return
				}
			}
		}
	}
	large := sealed(append(append(append(newFrame(saysMessage, 0), 1, 0, 0, 0), 3, 0, 0, 0, 1), make([]byte, 200000)...))
	go flood(func() error { _, err := flooder.Write(large); return err })
	go flood(func() error { return flooder.SendDatagram(append(appendNumber(nil, All), make([]byte, 1000)...)) })
	// b's own replies measure how much the flood holds others up
	var worst time.Duration
	from := time.Now()
	for i := 0; time.Since(from) < 4*time.Second; i++ {
		at := time.Now()
		message := fmt.Sprint("ping ", i)
		if _, err := a.Send(2, []byte(message), true); err != nil {
			t.Fatal(err)
		}
		for {
			e, good := b.next(5 * time.Second)
			if !good {
				t.Fatal("held up by the flood")
			}
			if e.Kind == Message && string(e.Bytes) == message {
				break
			}
		}
		worst = max(worst, time.Since(at))
		for _, good := a.Next(all); good; _, good = a.Next(all) {
		}
		time.Sleep(10 * time.Millisecond)
	}
	var memory runtime.MemStats
	runtime.GC()
	runtime.ReadMemStats(&memory)
	t.Logf("the worst message took %v, %d MB in use", worst.Round(time.Millisecond), memory.HeapAlloc>>20)
	if memory.HeapAlloc > 100<<20 {
		t.Error("too much memory")
	}
	if worst > time.Second {
		t.Error("too slow")
	}
}

// Those who only connect don't keep others out.
func TestStrangers(t *testing.T) {
	t.Parallel()
	s, _ := hosted(t)
	refused := 0
	for range strangersOfAddressMost + 4 {
		ctx, cancel := context.WithTimeout(context.Background(), 3*time.Second)
		if c, err := dial(ctx, addressOf(s), s.certified.Load().hash); err != nil {
			refused++
		} else {
			defer c.Close()
		}
		cancel()
	}
	if refused == 0 {
		t.Fatal("no limit")
	}
	at := time.Now()
	for {
		if c, err := Join(s.Invite(), "b"); err == nil {
			c.Close()
			break
		} else if time.Since(at) > strangerTimeMost+5*time.Second {
			t.Fatal(err)
		}
		time.Sleep(100 * time.Millisecond)
	}
	t.Logf("%d refused; joined after %v", refused, time.Since(at).Round(100*time.Millisecond))
}

func TestCancelAndWaiting(t *testing.T) {
	t.Parallel()
	s, a := hosted(t)
	n := newBadNetwork(t, addressOf(s), 3, 0, 0, 0)
	b := joined(t, through(s, n), "b")
	b.expect(text(Came, 1, 0, "host"))
	n.set(true) // nothing leaves b now
	block := make([]byte, MessageMost)
	var numbers []int
	for {
		number, err := b.Send(1, block, true)
		if err != nil {
			t.Log(len(numbers), "messages wait:", err)
			break
		}
		numbers = append(numbers, number)
	}
	if len(numbers) < WaitingMost/MessageMost-1 || len(numbers) > WaitingMost/MessageMost+8 {
		t.Fatal("the limit isn't where it should be")
	}
	last := numbers[len(numbers)-1]
	if !b.Cancel(last) || b.Cancel(last) || b.Cancel(12345) {
		t.Fatal("cancel")
	}
	b.expect(text(Sent, 0, -last, ""))
	if waiting := b.Waiting(); waiting < WaitingMost/MessageMost-2 {
		t.Fatal("waiting:", waiting)
	}
	n.set(false)
	done := map[int]bool{}
	for len(done) < len(numbers)-1 {
		e, good := b.next(20 * time.Second)
		if !good {
			t.Fatal("not all sent", len(done))
		}
		if e.Kind != Sent || e.Value < 1 || done[e.Value] || e.Value == last {
			t.Fatal(e)
		}
		done[e.Value] = true
	}
	got := 0
	for e, good := a.next(time.Second); good; e, good = a.next(200 * time.Millisecond) {
		if e.Kind == Message {
			got++
		}
	}
	if got != len(numbers)-1 {
		t.Fatal(got, "of", len(numbers)-1)
	}
	if b.Waiting() != 0 {
		t.Fatal("still waiting")
	}
}

func TestLimits(t *testing.T) {
	_, a := hosted(t)
	if _, err := a.Send(All, make([]byte, MessageMost+1), true); err != errSize {
		t.Fatal(err)
	}
	if _, err := a.Send(All, nil, true); err != errSize {
		t.Fatal(err)
	}
	if _, err := a.Send(1, []byte("x"), true); err != errNobody {
		t.Fatal(err)
	}
	if a.SetData(make([]byte, DataMost+1)) != errSize || a.Describe(make([]byte, DescriptionMost+1)) != errSize ||
		a.Say(All, make([]byte, ChatMost+1)) != errSize || a.Say(All, []byte{0xff}) != errText {
		t.Fatal("a limit isn't kept")
	}
	if a.SetData(make([]byte, DataMost)) != nil || a.Describe(make([]byte, DescriptionMost)) != nil ||
		a.Say(All, bytes.Repeat([]byte("x"), ChatMost)) != nil {
		t.Fatal("a limit is too low")
	}
}
