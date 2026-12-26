package hub

import (
	"context"
	"crypto/sha256"
	"crypto/tls"
	"encoding/hex"
	"errors"
	"fmt"
	"net"
	"runtime"
	"sync"
	"testing"
	"time"

	"github.com/quic-go/quic-go"
	"github.com/quic-go/quic-go/http3"
)

// What a review of the hub found that a stranger or a guest can do. Each of these fails
// until the hub has an answer to it; the last ones hold already.

// takes says whether p gets `count` sure messages within a time, and how many it got.
func takes(p *tested, count int, within time.Duration) (int, bool) {
	got := 0
	for until := time.Now().Add(within); got < count; {
		e, good := p.next(time.Until(until))
		if !good {
			return got, false
		}
		if e.Kind == Message && e.Value == 1 {
			got++
		}
	}
	return got, true
}

// A guest that stops reading must not stop the host: neither what the host says to the
// others, nor its putting that guest out.
func TestGuestThatDoesNotReadHoldsNobodyUp(t *testing.T) {
	s, a := hosted(t)
	b := joined(t, s.Invite(), "b")
	const count, size = 3000, 1000
	say := func() {
		for range count {
			if _, err := a.Send(All, make([]byte, size), true); err != nil {
				t.Fatal(err)
			}
		}
	}
	say()
	at := time.Now()
	if got, good := takes(b, count, 10*time.Second); !good {
		t.Fatalf("without the guest: %d of %d messages", got, count)
	}
	t.Logf("without the guest: %d messages in %v", count, time.Since(at).Round(time.Millisecond))

	c := raw(t, s) // number 3, which reads nothing from here on
	say()
	if got, good := takes(b, count, 10*time.Second); !good {
		t.Errorf("another guest got %d of the host's %d messages in 10 seconds", got, count)
	}
	for _, good := a.Next(all); good; _, good = a.Next(all) { // (that number 3 came, among others)
	}
	if err := a.PutOut(3); err != nil {
		t.Fatal(err)
	}
	select {
	case <-c.Context().Done():
	case <-time.After(10 * time.Second):
		t.Error("put out by the host, and still there 10 seconds later")
	}
}

// Who's put out stays out.
func TestPutOutStaysOut(t *testing.T) {
	s, a := hosted(t)
	invite := s.Invite()
	b := joined(t, invite, "b")
	b.expect(text(Came, 1, 0, "host"))
	a.expect(text(Came, 2, 0, "b"))
	if err := a.PutOut(2); err != nil {
		t.Fatal(err)
	}
	b.expect(text(Lost, 0, LostPutOut, ""))
	if again, err := Join(invite, "b"); err == nil {
		again.Close()
		t.Error("back by the same invite")
	}
}

// hashOf asks a hub for its certificate, as anybody can.
func hashOf(t *testing.T, address string) (hash certificateHash) {
	t.Helper()
	ctx, cancel := context.WithTimeout(t.Context(), 5*time.Second)
	defer cancel()
	conn, err := quic.DialAddr(ctx, address, &tls.Config{InsecureSkipVerify: true, NextProtos: []string{http3.NextProtoH3}}, quicConfig())
	if err != nil {
		t.Fatal(err)
	}
	defer conn.CloseWithError(0, "")
	return sha256.Sum256(conn.ConnectionState().TLS.PeerCertificates[0].Raw)
}

// An invite from before a renewal is no good to one who doesn't mind the certificate
// either (docs/NETPLAY.md, server/main.go: "no good after it").
func TestOldInviteAfterRenewal(t *testing.T) {
	s := listen(t)
	before := s.Invite()
	<-joined(t, before, "a guest of the first session").Close()
	if err := s.Renew(); err != nil {
		t.Fatal(err)
	}
	i, err := parseInvite(before)
	if err != nil {
		t.Fatal(err)
	}
	i.hash = hashOf(t, addressOf(s))
	c, err := Join(i.String(), "x")
	if err != nil {
		return
	}
	defer c.Close()
	t.Errorf("in the next session by the old invite's key, as player %d, the host being %d", c.Own(), c.Host())
}

// A recorder is a socket that keeps what QUIC clients say first, and answers nothing.
type recorder struct {
	mu      sync.Mutex
	flights map[string][][]byte // by the connection's id
	closed  chan struct{}
}

func (r *recorder) ReadFrom([]byte) (int, net.Addr, error) {
	<-r.closed
	return 0, nil, net.ErrClosed
}

func (r *recorder) WriteTo(packet []byte, _ net.Addr) (int, error) {
	if len(packet) > 6 && packet[0]&0xf0 == 0xc0 { // an Initial packet
		id := hex.EncodeToString(packet[6 : 6+int(packet[5])])
		r.mu.Lock()
		if len(r.flights[id]) < 2 {
			r.flights[id] = append(r.flights[id], append([]byte(nil), packet...))
		}
		r.mu.Unlock()
	}
	return len(packet), nil
}

func (r *recorder) Close() error                     { close(r.closed); return nil }
func (r *recorder) LocalAddr() net.Addr              { return &net.UDPAddr{IP: net.IPv4(127, 0, 0, 1), Port: 1} }
func (r *recorder) SetDeadline(time.Time) error      { return nil }
func (r *recorder) SetReadDeadline(time.Time) error  { return nil }
func (r *recorder) SetWriteDeadline(time.Time) error { return nil }

// firstFlights are the first two packets of so many clients: together a whole ClientHello.
func firstFlights(t *testing.T, count int) (all [][][]byte) {
	t.Helper()
	r := &recorder{flights: map[string][][]byte{}, closed: make(chan struct{})}
	transport := &quic.Transport{Conn: r}
	for done := 0; done < count; done += 200 {
		ctx, cancel := context.WithTimeout(t.Context(), 150*time.Millisecond)
		var some sync.WaitGroup
		for range min(200, count-done) {
			some.Go(func() {
				transport.Dial(ctx, &net.UDPAddr{IP: net.IPv4(127, 0, 0, 1), Port: 2}, hashChecked(certificateHash{}), quicConfig())
			})
		}
		some.Wait()
		cancel()
	}
	r.Close()
	transport.Close()
	r.mu.Lock()
	defer r.mu.Unlock()
	for _, flight := range r.flights {
		if len(flight) == 2 {
			all = append(all, flight)
		}
	}
	return all
}

func heap() uint64 {
	runtime.GC()
	var memory runtime.MemStats
	runtime.ReadMemStats(&memory)
	return memory.HeapAlloc + memory.StackInuse
}

// Half a ClientHello, from an address that needn't be the sender's, must not cost the hub a
// connection each: nothing counts these.
func TestHalfHandshakes(t *testing.T) {
	flights := firstFlights(t, 4000)
	s, _ := hosted(t)
	socket, err := net.Dial("udp", addressOf(s))
	if err != nil {
		t.Fatal(err)
	}
	defer socket.Close()
	before, goroutines := heap(), runtime.NumGoroutine()
	for n, flight := range flights {
		socket.Write(flight[0])
		if n%20 == 0 {
			time.Sleep(time.Millisecond) // (loopback's own buffer is small)
		}
	}
	time.Sleep(200 * time.Millisecond)
	more, kept := runtime.NumGoroutine()-goroutines, int64(heap()-before)
	s.mu.Lock()
	counted := len(s.strangers)
	s.mu.Unlock()
	t.Logf("%d packets: %d goroutines more, %d KB kept, %d strangers counted", len(flights), more, kept>>10, counted)
	if more > 10*strangersMost {
		t.Errorf("%d packets of strangers have %d goroutines and %d KB, at a limit of %d connections",
			len(flights), more, kept>>10, strangersMost)
	}
}

// Packets with somebody's address as their sender, which that one never sent, must not keep it
// from joining: the hub has to ask the address before it counts it.
func TestForgedAddress(t *testing.T) {
	flights := firstFlights(t, strangersOfAddressMost)
	s, _ := hosted(t)
	// This socket stands for a forger's packets: they have the address of the one that's to join, and
	// what the hub answers is heard by nobody
	socket, err := net.Dial("udp", addressOf(s))
	if err != nil {
		t.Fatal(err)
	}
	defer socket.Close()
	for _, flight := range flights {
		for _, packet := range flight {
			socket.Write(packet)
		}
	}
	time.Sleep(200 * time.Millisecond)
	if c, err := Join(s.Invite(), "b"); err != nil {
		t.Errorf("after %d forged packets: %v", 2*len(flights), err)
	} else {
		c.Close()
	}
}

// A movedNetwork passes a client's packets on, and from a moment on from another address, as
// a router may that has forgotten a connection.
type movedNetwork struct {
	inside *net.UDPConn
	mu     sync.Mutex
	out    *net.UDPConn
	client *net.UDPAddr
}

func (n *movedNetwork) from(address net.IP, hub *net.UDPAddr) error {
	out, err := net.DialUDP("udp", &net.UDPAddr{IP: address}, hub)
	if err != nil {
		return err
	}
	n.mu.Lock()
	n.out = out
	n.mu.Unlock()
	go func() {
		room := make([]byte, 65536)
		for {
			size, err := out.Read(room)
			if err != nil {
				return
			}
			n.mu.Lock()
			client := n.client
			n.mu.Unlock()
			n.inside.WriteToUDP(room[:size], client)
		}
	}()
	return nil
}

func (n *movedNetwork) run() {
	room := make([]byte, 65536)
	for {
		size, from, err := n.inside.ReadFromUDP(room)
		if err != nil {
			return
		}
		n.mu.Lock()
		n.client = from
		n.out.Write(room[:size])
		n.mu.Unlock()
	}
}

// Connections that change their address while they're strangers are taken out of the count they
// were put in: else that address is kept out for as long as the hub runs.
func TestStrangersThatMove(t *testing.T) {
	t.Parallel()
	s, _ := hosted(t)
	hub := s.socket.LocalAddr().(*net.UDPAddr)
	for range strangersOfAddressMost {
		inside, err := net.ListenUDP("udp", &net.UDPAddr{IP: net.IPv4(127, 0, 0, 1)})
		if err != nil {
			t.Fatal(err)
		}
		defer inside.Close()
		n := &movedNetwork{inside: inside}
		if err := n.from(net.IPv4(127, 0, 0, 1), hub); err != nil {
			t.Fatal(err)
		}
		go n.run()
		ctx, cancel := context.WithTimeout(t.Context(), 5*time.Second)
		c, err := dial(ctx, inside.LocalAddr().String(), s.certified.Load().hash)
		cancel()
		if err != nil {
			t.Fatal(err)
		}
		if err := n.from(net.IPv4(127, 0, 0, 2), hub); err != nil {
			t.Fatal(err)
		}
		for range 10 { // enough for the hub to follow it there
			c.SendDatagram([]byte("here now"))
			time.Sleep(20 * time.Millisecond)
		}
		c.Close()
	}
	strangers, left := 1, ""
	for until := time.Now().Add(strangerTimeMost + 2*time.Second); strangers > 0 && time.Now().Before(until); {
		time.Sleep(50 * time.Millisecond)
		s.mu.Lock()
		strangers, left = len(s.strangers), fmt.Sprint(s.perHost)
		s.mu.Unlock()
	}
	if strangers != 0 {
		t.Fatal("strangers are still there:", strangers)
	}
	if left != "map[]" {
		t.Error("nobody is there, and the hub counts", left)
	}
	if c, err := Join(s.Invite(), "b"); err != nil {
		t.Errorf("an address that nobody uses any more can't join: %v", err)
	} else {
		c.Close()
	}
}

// What one guest can have the hub send. A home's line often takes 5 MB a second and less.
func TestWhatAFloodCostsTheHubsLine(t *testing.T) {
	s, _ := hosted(t)
	var others []*tested
	for n := range PlayersMost - 2 {
		others = append(others, joined(t, s.Invite(), fmt.Sprint(n)))
	}
	flooder := raw(t, s)
	stop := time.Now().Add(6 * time.Second)
	message := sealed(append(append(newFrame(saysMessage, 0), 1, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 1), make([]byte, 50000)...))
	go func() {
		for time.Now().Before(stop) && flooder.SendDatagram(append(appendNumber(nil, All), make([]byte, 1000)...)) == nil {
		}
	}()
	go func() {
		for time.Now().Before(stop) {
			if _, err := flooder.Write(message); err != nil {
				return
			}
		}
	}()
	go func() { // (it reads, so that the hub's answers don't hold it up)
		for {
			if _, _, err := readFrame(flooder, mostOfHubs); err != nil {
				return
			}
		}
	}()
	time.Sleep(3 * time.Second) // what it may send at once is over
	total := 0
	for _, p := range others {
		for _, good := p.Next(all); good; _, good = p.Next(all) {
		}
	}
	for at := time.Now(); time.Since(at) < 2*time.Second; time.Sleep(time.Millisecond) {
		for _, p := range others {
			for e, good := p.Next(all); good; e, good = p.Next(all) {
				total += len(e.Bytes)
			}
		}
	}
	perSecond := total / 2
	t.Logf("one guest has the hub send %d MB a second", perSecond>>20)
	if perSecond > 10<<20 {
		t.Errorf("one guest's flood is %d MB a second on the hub's line", perSecond>>20)
	}
}

// --- what holds -------------------------------------------------------------------------

// The invite's certificate is the only one: not beside another, nor without its key.
func TestOnlyTheInvitesCertificate(t *testing.T) {
	s := listen(t)
	good := s.certificate.Load()
	other, _, err := newCertificate(time.Now())
	if err != nil {
		t.Fatal(err)
	}
	for what, shown := range map[string]*tls.Certificate{
		"another before it": {Certificate: [][]byte{other.Certificate[0], good.Certificate[0]}, PrivateKey: other.PrivateKey},
		"another's key":     {Certificate: good.Certificate, PrivateKey: other.PrivateKey},
	} {
		s.certificate.Store(shown)
		if c, err := Join(s.Invite(), "x"); err == nil {
			c.Close()
			t.Error("taken:", what)
		} else {
			t.Log(what+":", err)
		}
	}
	if n := s.Players(); n != 0 {
		t.Error("players:", n)
	}
}

// Clocks that are wrong, and a certificate that's over, don't matter to the native game.
func TestCertificatesTimeDoesNotMatter(t *testing.T) {
	for _, off := range []time.Duration{-40 * 24 * time.Hour, 40 * 24 * time.Hour} {
		s := listen(t)
		made, hash, err := newCertificate(time.Now().Add(off))
		if err != nil {
			t.Fatal(err)
		}
		s.certificate.Store(made)
		s.certified.Store(&certifiedAs{hash: hash, since: time.Now()})
		if c, err := Join(s.Invite(), "x"); errors.Is(err, errOtherCertificate) || err != nil {
			t.Error(off, err)
		} else {
			c.Close()
		}
	}
}
